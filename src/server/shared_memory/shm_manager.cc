/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "shm_manager.hh"

#include <fcntl.h>
#include <glib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <tzplatform_config.h>

#include <algorithm>
#include <string>
#include <vector>

#include "cache_flag.hh"
#include "db_change_observer.hh"
#include "pkgmgr-info.h"
#include "pkgmgr_info_handle.hh"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_private.h"
#include "utils/logging.hh"

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

namespace {

uid_t GetGlobalUID() {
  const static uid_t globaluser_uid = tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
  return globaluser_uid;
}

uid_t ConvertUID(uid_t uid) {
  if (uid < REGULAR_USER)
    return GetGlobalUID();
  else
    return uid;
}

}  // namespace

namespace pkgmgr_server {
namespace shared_memory {

static const std::string PKG_SHM_PREFIX = ".pkgmgr_info_pkg_";
static const std::string APP_SHM_PREFIX = ".pkgmgr_info_app_";

std::unordered_map<uid_t, std::unique_ptr<ShmManager>>
    ShmManager::shm_manager_map_;
std::unordered_set<pid_t> ShmManager::writer_pid_list_;
std::shared_mutex ShmManager::pid_list_lock_;

ShmManager::ShmManager(uid_t uid)
    : uid_(uid),
      pkg_writer_(PKG_SHM_PREFIX + std::to_string((uid))),
      app_writer_(APP_SHM_PREFIX + std::to_string((uid))) {}

ShmManager& ShmManager::GetInst(uid_t uid) {
  static std::shared_mutex singleton_lock_;
  std::shared_lock<std::shared_mutex> s(singleton_lock_);

  uid_t conv_uid = ConvertUID(uid);
  auto it = shm_manager_map_.find(conv_uid);
  if (it != shm_manager_map_.end()) return *(it->second);

  s.unlock();
  std::unique_lock<std::shared_mutex> u(singleton_lock_);
  auto& prov = shm_manager_map_[conv_uid];
  if (prov == nullptr) prov.reset(new ShmManager(conv_uid));

  return *prov;
}

std::unordered_set<pid_t> ShmManager::CrashedWriteRequestPIDs() {
  std::unique_lock<std::shared_mutex> u(pid_list_lock_);

  if (writer_pid_list_.empty()) return {};

  LOG(DEBUG) << "Check process count : " << writer_pid_list_.size();
  std::unordered_set<pid_t> remove_pids;
  for (pid_t pid : writer_pid_list_) {
    std::string status_path = "/proc/" + std::to_string(pid) + "/status";

    int fd = open(status_path.c_str(), O_RDONLY);
    if (fd < 0) {
      LOG(ERROR) << "Process is crashed : " << pid;
      remove_pids.emplace(pid);
    } else {
      LOGW("close fd(%d)", fd);
      close(fd);
    }
  }

  return remove_pids;
}

bool ShmManager::IsWriter(pid_t pid) {
  std::unique_lock<std::shared_mutex> s(pid_list_lock_);
  return writer_pid_list_.find(pid) != writer_pid_list_.end();
}

int ShmManager::CreateSharedMemory(const tizen_base::Database& db, uid_t uid,
                                   const std::string& locale) {
  pkgmgrinfo_filter_x tmp_filter = {
      0,
  };
  tmp_filter.cache_flag = true;

  pkgmgr_common::PkgInfoHandleContainer pkg_container;
  int ret = internal::GetPkgInfo(db, &tmp_filter, uid_, locale, pkg_container);
  if (ret != PMINFO_R_OK) {
    LOG(ERROR) << "Failed to get pkg info, " << ret;
    return ret;
  }
  pkg_container.Sort();
  const auto& pkgs = pkg_container.GetHandles();

  if (!pkg_writer_.Init()) {
    LOG(ERROR) << "pkg_writer init fail";
    return PMINFO_R_ERROR;
  }

  if (!app_writer_.Init()) {
    LOG(ERROR) << "pkg_writer init fail";
    return PMINFO_R_ERROR;
  }

  auto p_lock = pkg_writer_.GetLock();
  auto a_lock = app_writer_.GetLock();

  if (!p_lock.has_value() || !a_lock.has_value()) {
    LOGE("GetWriteLock fail");
    pkg_writer_.SetStatus(ps::ShmStatus::INVALID);
    app_writer_.SetStatus(ps::ShmStatus::INVALID);
    return PMINFO_R_ERROR;
  }

  auto pkg_indexs = pkg_writer_.CreateSharedMemory(pkgs);
  if (!pkg_indexs) {
    LOG(ERROR) << "Failed to create pkg shared memory";
    return PMINFO_R_ERROR;
  }

  pkg_mappings_.clear();
  for (size_t i = 0; i < pkgs.size(); ++i)
    pkg_mappings_.emplace(pkgs[i].GetPackage(), (*pkg_indexs)[i]);
  pkg_container.Clear();

  pkgmgr_common::AppInfoHandleContainer app_container;
  ret = internal::GetAppInfo(db, &tmp_filter, uid_, uid, locale, app_container,
                             &pkg_mappings_);
  if (ret != PMINFO_R_OK) {
    LOG(ERROR) << "Failed to get app info, " << ret;
    a_lock->Unlock();
    p_lock->Unlock();
    ReleaseCache();
    return ret;
  }
  app_container.Sort();
  const auto& apps = app_container.GetHandles();

  if (!app_writer_.CreateSharedMemory(apps)) {
    LOG(ERROR) << "Failed to create app shared memory";
    a_lock->Unlock();
    p_lock->Unlock();
    ReleaseCache();
    return PMINFO_R_ERROR;
  }
  pkg_app_map_.clear();
  for (const auto& pkg : pkgs) pkg_app_map_[pkg.GetPackage()];

  for (const auto& app : apps)
    pkg_app_map_[app.GetPackage()].emplace(app.GetAppId());

  if (pkgmgr_common::DbChangeObserver::GetInst().IsChanged()) {
    LOG(WARNING) << "DB changed during shared memory creation";
    a_lock->Unlock();
    p_lock->Unlock();
    ReleaseCache();
    return PMINFO_R_ERROR;
  }

  if ((pkg_writer_.SetStatus(ps::ShmStatus::VALID) != ps::ShmError::NONE) ||
      (app_writer_.SetStatus(ps::ShmStatus::VALID) != ps::ShmError::NONE)) {
    LOG(ERROR) << "SetShmStatus fail";
    a_lock->Unlock();
    p_lock->Unlock();
    ReleaseCache();
    return PMINFO_R_ERROR;
  }

  released_ = false;
  return PMINFO_R_OK;
}

void ShmManager::InsertWriterPID(pid_t pid) {
  std::unique_lock<std::shared_mutex> u(pid_list_lock_);
  LOGD("InsertWriterPID %d", pid);

  writer_pid_list_.insert(pid);
}

bool ShmManager::EraseWriterPID(pid_t pid) {
  std::unique_lock<std::shared_mutex> u(pid_list_lock_);
  LOGD("EraseWriterPID %d", pid);

  return writer_pid_list_.erase(pid) == 1;
}

void ShmManager::RegisterPendingPackageInfo(
    const tizen_base::Database& db, package_x* info, pid_t pid, uid_t uid,
    const std::string& locale, pkgmgr_common::PkgWriteType write_type) {
  if (!info || !info->package) {
    LOGW("register pending package info(%p), info->package(%p)", info,
         info == nullptr ? nullptr : info->package);
    return;
  }

  LOGD("register pending package info : %s", info->package);
  InsertWriterPID(pid);
  pending_pkg_[info->package] = pid;
}

bool ShmManager::AddPkg(const pkgmgr_common::PkgInfoHandleView& handle) {
  auto data = pkg_writer_.Insert(handle);
  if (!data) return false;

  pkg_app_map_[handle.GetPackage()];
  pkg_mappings_.emplace(handle.GetPackage(), *data);

  return true;
}

bool ShmManager::AddApp(const pkgmgr_common::AppInfoHandleView& handle) {
  pkg_app_map_[handle.GetPackage()].emplace(handle.GetAppId());
  return app_writer_.Insert(handle).has_value();
}

bool ShmManager::ErasePkg(const std::string& pkgid) {
  auto it = pkg_app_map_.find(pkgid);
  if (it != pkg_app_map_.end()) {
    for (const auto& app : it->second)
      if (!app_writer_.Erase(app)) {
        LOGE("Erase app fail (%s)", app.c_str());
        return false;
      }
    pkg_app_map_.erase(it);
  }

  if (!pkg_writer_.Erase(pkgid)) {
    LOGE("Erase pkg fail (%s)", pkgid.c_str());
    return false;
  }

  pkg_mappings_.erase(pkgid);

  return true;
}

bool ShmManager::UpdatePendingPackageInfo(
    const tizen_base::Database& db, uid_t uid, const std::string& locale,
    const std::vector<std::string>& pkgids) {
  pkgmgrinfo_filter_x tmp_filter = {
      0,
  };
  pkgmgrinfo_node_x node = {
      0,
  };
  tmp_filter.cache_flag = true;
  tmp_filter.list = g_slist_append(tmp_filter.list, (gpointer)&node);
  std::unique_ptr<GSList, decltype(g_slist_free)*> auto_ptr(tmp_filter.list,
                                                            g_slist_free);

  if (pkg_writer_.SetStatus(ps::ShmStatus::WRITING) != ps::ShmError::NONE ||
      app_writer_.SetStatus(ps::ShmStatus::WRITING) != ps::ShmError::NONE) {
    LOGE("SetStatus fail");
    pkg_writer_.SetStatus(ps::ShmStatus::INVALID);
    app_writer_.SetStatus(ps::ShmStatus::INVALID);
    return false;
  }
  auto p_lock = pkg_writer_.GetLock();
  auto a_lock = app_writer_.GetLock();

  if (!p_lock.has_value() || !a_lock.has_value()) {
    LOGE("GetWriteLock fail");
    pkg_writer_.SetStatus(ps::ShmStatus::INVALID);
    app_writer_.SetStatus(ps::ShmStatus::INVALID);
    return false;
  }

  for (const auto& pkgid : pkgids) {
    LOG(WARNING) << "try to find pending package : " << pkgid;
    auto pkg_it = pending_pkg_.find(pkgid);
    if (pkg_it == pending_pkg_.end()) continue;

    LOG(WARNING) << "Update package : " << pkgid;

    if (!ErasePkg(pkgid)) {
      LOGE("ErasePkg fail (%s)", pkgid.c_str());
      pkg_writer_.SetStatus(ps::ShmStatus::INVALID);
      app_writer_.SetStatus(ps::ShmStatus::INVALID);
      return false;
    }
    pkgmgr_common::PkgInfoHandleContainer pkg_container;

    node.prop = E_PMINFO_PKGINFO_PROP_PACKAGE_ID;
    node.value = const_cast<char*>(pkgid.c_str());
    internal::GetPkgInfo(db, &tmp_filter, uid_, locale, pkg_container);
    node.prop = E_PMINFO_APPINFO_PROP_APP_PACKAGE;
    for (const auto& pkg : pkg_container.GetHandles()) {
      if (!AddPkg(pkg)) {
        LOGE("AddPkg (%s) fail", pkg.GetPackage());
        pkg_writer_.SetStatus(ps::ShmStatus::INVALID);
        app_writer_.SetStatus(ps::ShmStatus::INVALID);
        return false;
      }

      pkgmgr_common::AppInfoHandleContainer app_container;
      internal::GetAppInfo(db, &tmp_filter, uid_, uid, locale, app_container,
                           &pkg_mappings_);

      for (const auto& app : app_container.GetHandles()) {
        if (!AddApp(app)) {
          LOGE("AddApp (%s) fail", app.GetAppId());
          pkg_writer_.SetStatus(ps::ShmStatus::INVALID);
          app_writer_.SetStatus(ps::ShmStatus::INVALID);
          return false;
        }
      }
    }

    EraseWriterPID(pkg_it->second);
    pending_pkg_.erase(pkg_it);
  }

  if (pkg_writer_.SetStatus(ps::ShmStatus::VALID) != ps::ShmError::NONE ||
      app_writer_.SetStatus(ps::ShmStatus::VALID) != ps::ShmError::NONE) {
    LOGE("SetStatus fail");
    pkg_writer_.SetStatus(ps::ShmStatus::INVALID);
    app_writer_.SetStatus(ps::ShmStatus::INVALID);
    return false;
  }

  return true;
}

void ShmManager::TrimCache() {
  LOGD("TrimCache");
  if (!released_) ReleaseCache();
}

void ShmManager::ReleaseCache() {
  LOGD("ReleaseCache");
  pending_pkg_.clear();
  pkg_app_map_.clear();
  pkg_mappings_.clear();
  pkg_writer_.ClearSharedMemory();
  app_writer_.ClearSharedMemory();

  released_ = true;
}

bool ShmManager::UpdateCrashedWriterPackageInfo(
    const tizen_base::Database& db, uid_t uid, const std::string& locale,
    const std::unordered_set<pid_t>& pids) {
  LOGD("UpdateCrashedWriterPackageInfo");
  std::vector<std::string> pkgids;
  for (const auto& [pkgid, pid] : pending_pkg_) {
    if (pids.find(pid) == pids.end()) continue;

    EraseWriterPID(pid);
    pkgids.emplace_back(pkgid);
  }

  if (pkgids.empty()) return true;

  return UpdatePendingPackageInfo(db, uid, locale, pkgids);
}

bool ShmManager::UpdatePkg(const tizen_base::Database& db, uid_t uid,
                           const std::string& pkgid,
                           const std::string& locale) {
  pkgmgrinfo_filter_x tmp_filter = {
      0,
  };
  pkgmgrinfo_node_x node = {.prop = E_PMINFO_PKGINFO_PROP_PACKAGE_ID,
                            .value = const_cast<char*>(pkgid.c_str())};
  tmp_filter.cache_flag = true;
  tmp_filter.list = g_slist_append(tmp_filter.list, (gpointer)&node);
  std::unique_ptr<GSList, decltype(g_slist_free)*> auto_ptr(tmp_filter.list,
                                                            g_slist_free);

  pkgmgr_common::PkgInfoHandleContainer pkg_container;
  internal::GetPkgInfo(db, &tmp_filter, uid_, locale, pkg_container);
  auto p_lock = pkg_writer_.GetLock();
  auto a_lock = app_writer_.GetLock();

  if (!p_lock.has_value() || !a_lock.has_value()) {
    LOGE("GetWriteLock fail");
    pkg_writer_.SetStatus(ps::ShmStatus::INVALID);
    app_writer_.SetStatus(ps::ShmStatus::INVALID);
    return false;
  }

  for (const auto& pkg : pkg_container.GetHandles()) {
    if (!ErasePkg(pkg.GetPackage())) return false;

    if (!AddPkg(pkg)) return false;

    pkgmgr_common::AppInfoHandleContainer app_container;
    node.prop = E_PMINFO_APPINFO_PROP_APP_PACKAGE;
    node.value = const_cast<char*>(pkgid.c_str());
    internal::GetAppInfo(db, &tmp_filter, uid_, uid, locale, app_container,
                         &pkg_mappings_);
    for (const auto& app : app_container.GetHandles()) {
      if (!AddApp(app)) return false;
    }
  }

  return true;
}

bool ShmManager::UpdateApp(const tizen_base::Database& db, uid_t uid,
                           const std::string& appid,
                           const std::string& locale) {
  pkgmgrinfo_filter_x tmp_filter = {
      0,
  };
  pkgmgrinfo_node_x node = {.prop = E_PMINFO_APPINFO_PROP_APP_ID,
                            .value = const_cast<char*>(appid.c_str())};
  tmp_filter.cache_flag = true;
  tmp_filter.list = g_slist_append(tmp_filter.list, (gpointer)&node);
  std::unique_ptr<GSList, decltype(g_slist_free)*> auto_ptr(tmp_filter.list,
                                                            g_slist_free);

  pkgmgr_common::AppInfoHandleContainer app_container;
  internal::GetAppInfo(db, &tmp_filter, uid_, uid, locale, app_container,
                       &pkg_mappings_);

  auto a_lock = app_writer_.GetLock();
  if (!a_lock.has_value()) {
    LOGE("GetWriteLock fail");
    app_writer_.SetStatus(ps::ShmStatus::INVALID);
    return false;
  }

  if (!app_writer_.Erase(appid)) return false;

  for (const auto& app : app_container.GetHandles())
    if (!AddApp(app)) return false;

  return true;
}

bool ShmManager::UpdateAppByPkgid(const tizen_base::Database& db, uid_t uid,
                                  const std::string& pkgid,
                                  const std::string& locale) {
  pkgmgrinfo_filter_x tmp_filter = {
      0,
  };
  pkgmgrinfo_node_x node = {.prop = E_PMINFO_APPINFO_PROP_APP_PACKAGE,
                            .value = const_cast<char*>(pkgid.c_str())};

  tmp_filter.cache_flag = true;
  tmp_filter.list = g_slist_append(tmp_filter.list, (gpointer)&node);
  std::unique_ptr<GSList, decltype(g_slist_free)*> auto_ptr(tmp_filter.list,
                                                            g_slist_free);

  pkgmgr_common::AppInfoHandleContainer app_container;
  internal::GetAppInfo(db, &tmp_filter, uid_, uid, locale, app_container,
                       &pkg_mappings_);

  auto a_lock = app_writer_.GetLock();
  if (!a_lock.has_value()) {
    LOGE("GetWriteLock fail");
    app_writer_.SetStatus(ps::ShmStatus::INVALID);
    return false;
  }

  for (const auto& appid : pkg_app_map_[pkgid])
    if (!app_writer_.Erase(appid)) return false;
  pkg_app_map_.erase(pkgid);

  for (const auto& app : app_container.GetHandles())
    if (!AddApp(app)) return false;

  return true;
}

}  // namespace shared_memory
}  // namespace pkgmgr_server
