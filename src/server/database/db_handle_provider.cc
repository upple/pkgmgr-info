/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "db_handle_provider.hh"

#include <fcntl.h>
#include <glib.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <tzplatform_config.h>

#include <algorithm>
#include <string>
#include <vector>

#include "cache_flag.hh"
#include "utils/logging.hh"

#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_private.h"

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

namespace {

uid_t globaluser_uid = -1;

uid_t GetGlobalUID() {
  if (globaluser_uid == (uid_t)-1)
    globaluser_uid = tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);

  return globaluser_uid;
}

uid_t ConvertUID(uid_t uid) {
  if (uid < REGULAR_USER)
    return GetGlobalUID();
  else
    return uid;
}

bool GetModifiedTime(const char* dbpath, timespec* t) {
  if (dbpath == nullptr || t == nullptr) {
    LOG(ERROR) << "Invalid argument";
    return false;
  }

  struct stat attr;
  if (stat(dbpath, &attr)) {
    LOG(ERROR) << "Fail to get status from file "
        << dbpath << " errno : " << errno;
    return false;
  }

  *t = attr.st_mtim;

  return true;
}

}  // namespace

namespace pkgmgr_server {
namespace database {

std::unordered_map<uid_t, std::unique_ptr<DBHandleProvider>>
    DBHandleProvider::provider_map_;
std::string DBHandleProvider::global_parser_filedb_path_;
std::string DBHandleProvider::cert_filedb_path_;
std::unordered_set<pid_t> DBHandleProvider::writer_pid_list_;
std::shared_mutex DBHandleProvider::pid_list_lock_;

DBHandleProvider::DBHandleProvider(uid_t uid) : uid_(uid) {
  char* tmp_path;

  if (global_parser_filedb_path_.empty()) {
    tmp_path = getUserPkgParserDBPathUID(GetGlobalUID());
    global_parser_filedb_path_ = tmp_path;
    free(tmp_path);
  }

  if (cert_filedb_path_.empty()) {
    tmp_path = getUserPkgCertDBPath();
    cert_filedb_path_ = tmp_path;
    free(tmp_path);
  }

  tmp_path = getUserPkgParserDBPathUID(uid_);
  user_parser_filedb_path_ = tmp_path;
  free(tmp_path);
}

DBHandleProvider& DBHandleProvider::GetInst(uid_t uid) {
  static std::shared_mutex singleton_lock_;
  std::shared_lock<std::shared_mutex> s(singleton_lock_);

  uid = ConvertUID(uid);
  auto it = provider_map_.find(uid);
  if (it != provider_map_.end())
    return *(it->second);

  s.unlock();
  std::unique_lock<std::shared_mutex> u(singleton_lock_);
  auto& prov = provider_map_[uid];
  if (prov == nullptr)
    prov.reset(new DBHandleProvider(uid));

  return *prov;
}

std::unordered_set<pid_t> DBHandleProvider::CrashedWriteRequestPIDs() {
  std::unique_lock<std::shared_mutex> u(pid_list_lock_);

  if (writer_pid_list_.empty())
    return {};

  LOG(DEBUG) << "Check process count : " << writer_pid_list_.size();
  std::unordered_set<pid_t> remove_pids;
  for (pid_t pid : writer_pid_list_) {
    std::string status_path = "/proc/" + std::to_string(pid) + "/status";

    int fd = open(status_path.c_str(), O_RDONLY);
    if (fd < 0) {
      LOG(ERROR) << "Process is crashed : " << pid;
      remove_pids.emplace(pid);
    } else {
      close(fd);
    }
  }

  return remove_pids;
}

std::vector<std::pair<std::string, uid_t>> DBHandleProvider::GetParserDBPath() {
  std::vector<std::pair<std::string, uid_t>> db_path_list;

  if (uid_ > REGULAR_USER)
    db_path_list.emplace_back(std::make_pair(user_parser_filedb_path_, uid_));

  db_path_list.emplace_back(
      std::make_pair(global_parser_filedb_path_, GetGlobalUID()));

  if (db_path_list.size() == 1) {
    LOG(DEBUG) << "global db path : " << db_path_list[0].first;
  } else {
    LOG(DEBUG) << "local db path : " << db_path_list[0].first;
    LOG(DEBUG) << "global db path : " << db_path_list[1].first;
  }

  return db_path_list;
}

std::string DBHandleProvider::GetCertDBPath() {
  return cert_filedb_path_;
}

void DBHandleProvider::TrimCache() {
  if (!released_)
    ReleaseCache();
}

void DBHandleProvider::ReleaseCache() {
  auto lock = CacheFlag::GetWriterLock();
  CacheFlag::SetStatus(CacheFlag::Status::PREPARING);

  app_map_.clear();
  pkg_map_.clear();
  pending_pkg_.clear();
  pkg_app_map_.clear();
  CacheFlag::SetStatus(CacheFlag::Status::UNPREPARED);

  released_ = true;
}

bool DBHandleProvider::IsWriter(pid_t pid) {
  std::unique_lock<std::shared_mutex> s(pid_list_lock_);
  return writer_pid_list_.find(pid) != writer_pid_list_.end();
}

int DBHandleProvider::UpdateCache(const tizen_base::Database& db, pid_t pid,
    uid_t uid, bool write, const std::string& locale) {
  pkg_map_.clear();
  app_map_.clear();
  pending_pkg_.clear();
  pkg_app_map_.clear();

  const char* dbpath = sqlite3_db_filename(db.GetRaw(), "main");

  timespec start_time = { 0, };
  timespec end_time = { 0, };
  if (!GetModifiedTime(dbpath, &start_time))
    return PMINFO_R_ERROR;

  pkgmgrinfo_filter_x tmp_filter = { 0, };
  tmp_filter.cache_flag = true;
  std::map<std::string, std::shared_ptr<package_x>> pkgs;
  int ret = internal::GetPkgInfo(db, &tmp_filter, uid_, locale, pkgs);
  if (ret == PMINFO_R_OK) {
    for (auto& [key, val] : pkgs)
      AddPackage(std::move(val));
  }

  if (!GetModifiedTime(dbpath, &end_time))
    return PMINFO_R_ERROR;

  if (start_time.tv_sec != end_time.tv_sec ||
      start_time.tv_nsec != end_time.tv_nsec) {
    LOG(ERROR) << "Database(" << dbpath << ") modification was detected";
    return PMINFO_R_ERROR;
  }

  std::vector<std::shared_ptr<application_x>> app_list;
  ret = internal::GetAppInfo(db, &tmp_filter, uid_, uid, locale, app_list);

  if (!GetModifiedTime(dbpath, &end_time))
    return PMINFO_R_ERROR;

  if (start_time.tv_sec != end_time.tv_sec ||
      start_time.tv_nsec != end_time.tv_nsec) {
    LOG(ERROR) << "Database(" << dbpath << ") modification was detected";
    return PMINFO_R_ERROR;
  }

  if (ret == PMINFO_R_OK) {
    for (auto& app : app_list) {
      auto it = pkg_map_.find(app->package);
      if (it == pkg_map_.end()) {
        LOG(ERROR) << "Can not find package from pkg_map";
        return PMINFO_R_ERROR;
      }

      app->privileges = it->second->privileges;
      AddApplication(std::move(app));
    }
  }

  released_ = false;

  return ret;
}

inline bool CheckMetadataFilter(GList* metadata_list,
    const std::unordered_map<std::string, std::string>& metadata_map) {
  for (auto* it = metadata_list; it != nullptr; it = g_list_next(it)) {
    auto* node = reinterpret_cast<metadata_x*>(it->data);
    if (node->key != nullptr) {
      auto metadata = metadata_map.find(node->key);
      if (metadata == metadata_map.end())
        continue;

      if (metadata->second.empty() ||
          strcmp(node->value ? node->value : "", metadata->second.c_str()) == 0)
        return true;
    }
  }
  return false;
}

inline bool CheckPkgFilters(pkgmgrinfo_filter_x* filter,
    const std::shared_ptr<package_x>& info,
    const std::unordered_map<std::string, std::string>& metadata_map) {
  for (auto* it = filter->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    auto* checker = FilterCheckerProvider::GetInst().
        GetPkgFilterChecker(node->prop);
    if (!checker->CheckFilter(node, info.get()))
      return false;
  }

  bool pass = true;
  if (!metadata_map.empty())
    pass = CheckMetadataFilter(info->metadata, metadata_map);

  return pass;
}

std::vector<std::shared_ptr<package_x>> DBHandleProvider::GetPackages(
    pid_t pid, pkgmgrinfo_filter_x* filter,
    const std::string& package) {
  std::vector<std::shared_ptr<package_x>> ret;

  /* make metadata filter map */
  std::unordered_map<std::string, std::string> metadata_map;
  for (auto* it = filter->list_pkg_metadata; it != nullptr;
      it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_metadata_node_x*>(it->data);
    if (node->key == nullptr)
      continue;
    LOG(ERROR) << "add metadata filter";
    metadata_map[node->key] = (node->value ? node->value : "");
  }

  if (internal::CheckPackageStorageStatus(filter)) {
    if (pkgmgrinfo_pkginfo_filter_add_bool(filter,
        PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE, true) != PMINFO_R_OK) {
      LOG(ERROR) << "Fail to add check storage value to filter";
      return {};
    }
  }
  if (package.empty()) {
    for (auto& info : pkg_map_) {
      if (CheckPkgFilters(filter, info.second, metadata_map))
        ret.push_back(info.second);
    }
  } else {
    auto map_it = pkg_map_.find(package);
    if (map_it != pkg_map_.end() && CheckPkgFilters(filter, map_it->second,
        metadata_map))
      ret.push_back(map_it->second);
  }

  return ret;
}

void DBHandleProvider::AddPackage(std::shared_ptr<package_x> info) {
  pkg_map_[info->package] = std::move(info);
}

void DBHandleProvider::AddApplication(std::shared_ptr<application_x> info) {
  std::string appid = info->appid;
  std::string pkgid = info->package;
  app_map_[appid] = std::move(info);
  pkg_app_map_[pkgid].emplace(std::move(appid));
}

void DBHandleProvider::ErasePackage(const std::string& pkgid) {
  auto it = pkg_app_map_.find(pkgid);
  if (it != pkg_app_map_.end()) {
    for (const auto& app : it->second)
      app_map_.erase(app);
    pkg_app_map_.erase(it);
  }

  pkg_map_.erase(pkgid);
}

inline bool CheckAppFilters(pkgmgrinfo_filter_x* filter,
  const std::shared_ptr<application_x>& app_info,
  const std::shared_ptr<package_x>& pkg_info,
  const std::unordered_map<std::string, std::string>& metadata_map) {
  for (auto* it = filter->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    auto* checker = FilterCheckerProvider::GetInst().
        GetAppFilterChecker(node->prop);
    if (!checker->CheckFilter(node, app_info.get(), pkg_info.get()))
      return false;
  }

  bool pass = true;
  if (!metadata_map.empty())
    pass = CheckMetadataFilter(app_info->metadata, metadata_map);
  return pass;
}

std::shared_ptr<package_x> DBHandleProvider::GetPackageByApp(
    const char* appid) {
  auto it = pkg_map_.find(appid);
  if (it == pkg_map_.end())
    return nullptr;

  return it->second;
}

std::vector<std::shared_ptr<application_x>> DBHandleProvider::GetApplications(
    pid_t pid, pkgmgrinfo_filter_x* filter,
    const std::string& app) {
  /* make metadata filter map */
  std::unordered_map<std::string, std::string> metadata_map;
  for (auto* it = filter->list_metadata; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_metadata_node_x*>(it->data);
    if (node->key == nullptr)
      continue;

    metadata_map[node->key] = (node->value ? node->value : "");
  }

  std::vector<std::shared_ptr<application_x>> ret;
  if (internal::CheckAppStorageStatus(filter)) {
    if (pkgmgrinfo_appinfo_filter_add_bool(filter,
        PMINFO_APPINFO_PROP_APP_CHECK_STORAGE, true) != PMINFO_R_OK) {
      LOG(ERROR) << "Fail to add check storage value to filter";
      return {};
    }
  }

  if (app.empty()) {
    for (auto& info : app_map_) {
      if (CheckAppFilters(filter, info.second,
          GetPackageByApp(info.second->package), metadata_map))
        ret.push_back(info.second);
    }
  } else {
    auto map_it = app_map_.find(app);
    if (map_it != app_map_.end() &&
        CheckAppFilters(filter, map_it->second,
            GetPackageByApp(map_it->second->package), metadata_map))
      ret.push_back(map_it->second);
  }

  return ret;
}

void DBHandleProvider::InsertWriterPID(pid_t pid) {
  std::unique_lock<std::shared_mutex> u(pid_list_lock_);

  writer_pid_list_.insert(pid);
}

bool DBHandleProvider::EraseWriterPID(pid_t pid) {
  std::unique_lock<std::shared_mutex> u(pid_list_lock_);

  return writer_pid_list_.erase(pid) == 1;
}

void DBHandleProvider::RegisterPendingPackageInfo(
    const tizen_base::Database& db, package_x* info, pid_t pid, uid_t uid,
    const std::string& locale, pkgmgr_common::PkgWriteType write_type) {
  if (!info || !info->package)
    return;

  InsertWriterPID(pid);

  if (write_type != pkgmgr_common::PkgWriteType::Delete) {
    pkgmgrinfo_filter_x tmp_filter = { 0, };
    pkgmgrinfo_node_x node = {
      .prop = E_PMINFO_PKGINFO_PROP_PACKAGE_ID
    };
    tmp_filter.cache_flag = true;
    tmp_filter.list = g_slist_append(tmp_filter.list, (gpointer)&node);
    std::map<std::string, std::shared_ptr<package_x>> pkgs;

    node.value = const_cast<char*>(info->package);
    internal::GetPkgInfo(db, &tmp_filter, uid_, locale, pkgs);
    node.prop = E_PMINFO_APPINFO_PROP_APP_PACKAGE;
    for (auto& [pkgid, pkg_handle] : pkgs) {
      node.value = const_cast<char*>(pkgid.c_str());
      std::vector<std::shared_ptr<application_x>> app_list;
      internal::GetAppInfo(db, &tmp_filter, uid_, uid, locale, app_list);

      for (auto& app : app_list) {
        app->privileges = pkg_handle->privileges;
        pending_app_[pkgid].emplace_back(std::move(app));
      }

      pending_pkg_[pkgid] = std::make_pair(pid, std::move(pkg_handle));
    }

    g_slist_free(tmp_filter.list);
  } else {
    pending_pkg_[info->package] = std::make_pair(pid, nullptr);
    pending_app_.erase(info->package);
  }
}

void DBHandleProvider::UpdatePendingPackageInfo(
    const std::vector<std::string>& pkgids) {
  for (const auto& pkgid : pkgids) {
    auto pkg_it = pending_pkg_.find(pkgid);
    if (pkg_it == pending_pkg_.end())
      continue;

    ErasePackage(pkgid);
    auto app_it = pending_app_.find(pkgid);
    if (app_it != pending_app_.end()) {
      for (auto& app : app_it->second)
        AddApplication(std::move(app));
      pending_app_.erase(app_it);
    }

    if (pkg_it->second.second)
      AddPackage(std::move(pkg_it->second.second));

    EraseWriterPID(pkg_it->second.first);
    pending_pkg_.erase(pkg_it);
  }
}

void DBHandleProvider::UpdateCrashedWriterPackageInfo(
    const std::unordered_set<pid_t>& pids) {
  for (auto it = pending_pkg_.begin(); it != pending_pkg_.end();) {
    pid_t pid = it->second.first;
    if (pids.find(pid) == pids.end()) {
      it++;
      continue;
    }

    const auto& pkgid = it->first;
    auto old_app_it = pkg_app_map_.find(pkgid);
    if (old_app_it != pkg_app_map_.end()) {
      for (const auto& app : old_app_it->second)
        app_map_.erase(app);

      pkg_app_map_.erase(old_app_it);
    }

    auto app_it = pending_app_.find(pkgid);
    if (app_it != pending_app_.end()) {
      for (auto& app : app_it->second)
        AddApplication(std::move(app));
      pending_app_.erase(app_it);
    }

    if (it->second.second)
      AddPackage(std::move(it->second.second));

    EraseWriterPID(it->second.first);
    it = pending_pkg_.erase(it);
  }
}

bool DBHandleProvider::UpdateCachePkg(const tizen_base::Database& db, uid_t uid,
    const std::string& pkgid, const std::string& locale) {
  pkgmgrinfo_filter_x tmp_filter = { 0, };
  pkgmgrinfo_node_x node = {
    .prop = E_PMINFO_PKGINFO_PROP_PACKAGE_ID,
    .value = const_cast<char*>(pkgid.c_str())
  };
  tmp_filter.cache_flag = true;
  tmp_filter.list = g_slist_append(tmp_filter.list, (gpointer)&node);
  std::map<std::string, std::shared_ptr<package_x>> pkgs;
  internal::GetPkgInfo(db, &tmp_filter, uid_, locale, pkgs);
  for (auto& [key, val] : pkgs) {
    AddPackage(val);
    for (auto& appid : pkg_app_map_[key])
      app_map_.erase(appid);

    pkg_app_map_.erase(key);
    std::vector<std::shared_ptr<application_x>> app_list;
    node.prop = E_PMINFO_APPINFO_PROP_APP_PACKAGE;
    node.value = const_cast<char*>(key.c_str());
    internal::GetAppInfo(db, &tmp_filter, uid_, uid, locale, app_list);
    for (auto& app : app_list) {
      app->privileges = val->privileges;
      AddApplication(std::move(app));
    }
  }

  return true;
}

bool DBHandleProvider::UpdateCacheApp(const tizen_base::Database& db, uid_t uid,
    const std::string& appid, const std::string& locale) {
  pkgmgrinfo_filter_x tmp_filter = { 0, };
  pkgmgrinfo_node_x node = {
    .prop = E_PMINFO_APPINFO_PROP_APP_ID,
    .value = const_cast<char*>(appid.c_str())
  };
  tmp_filter.cache_flag = true;
  tmp_filter.list = g_slist_append(tmp_filter.list, (gpointer)&node);

  std::vector<std::shared_ptr<application_x>> app_list;
  app_map_.erase(appid);
  internal::GetAppInfo(db, &tmp_filter, uid_, uid, locale, app_list);
  g_slist_free(tmp_filter.list);

  for (auto& app : app_list) {
    auto it = pkg_map_.find(app->package);
    if (it == pkg_map_.end()) {
      LOG(ERROR) << "Can not find package from pkg_map";
      return false;
    }

    pkg_app_map_[app->package].erase(app->appid);
    app->privileges = it->second->privileges;
    AddApplication(std::move(app));
  }

  return true;
}

bool DBHandleProvider::UpdateCacheAppByPkgid(const tizen_base::Database& db,
    uid_t uid, const std::string& pkgid, const std::string& locale) {
  auto it = pkg_map_.find(pkgid);
  if (it == pkg_map_.end()) {
    LOG(ERROR) << "Can not find package from pkg_map";
    return false;
  }

  auto& pkg = it->second;
  pkgmgrinfo_filter_x tmp_filter = { 0, };
  pkgmgrinfo_node_x node = {
    .prop = E_PMINFO_APPINFO_PROP_APP_PACKAGE,
    .value = pkg->package
  };

  tmp_filter.cache_flag = true;
  tmp_filter.list = g_slist_append(tmp_filter.list, (gpointer)&node);

  std::vector<std::shared_ptr<application_x>> app_list;
  internal::GetAppInfo(db, &tmp_filter, uid_, uid, locale, app_list);

  for (auto& appid : pkg_app_map_[pkgid]) {
    app_map_.erase(appid);
  }
  pkg_app_map_.erase(pkgid);

  for (auto& app : app_list) {
    app->privileges = pkg->privileges;
    AddApplication(std::move(app));
  }

  g_slist_free(tmp_filter.list);
  return true;
}

}  // namespace database
}  // namespace pkgmgr_server
