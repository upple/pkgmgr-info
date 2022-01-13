/*
 * Copyright (c) 2022 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "cache.hh"

#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

#include <glib.h>
#include <sys/types.h>
#include <sqlite3.h>
#include <tzplatform_config.h>

#include "filter_checker_provider.hh"
#include "utils/logging.hh"

#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_internal.hh"

namespace pkgmgr_server {
namespace database {

std::unordered_map<uid_t, std::unique_ptr<Cache>> Cache::cache_map_;

Cache::Cache(uid_t uid) : uid_(uid), status_(Status::UNPREPARED) {}

Cache& Cache::GetInst(uid_t uid) {
  static std::mutex singleton_lock_;
  std::unique_lock<std::mutex> u(singleton_lock_);

  auto& prov = cache_map_[uid];
  if (prov == nullptr)
    prov.reset(new Cache(uid));

  return *prov;
}

void Cache::ReleaseAll() {
  static std::mutex singleton_lock_;
  std::unique_lock<std::mutex> u(singleton_lock_);

  for (auto& i : cache_map_)
    i.second->ReleaseCache();
}

bool Cache::IsCachePreparationNecessary() {
  bool result = false;
  std::unique_lock<std::mutex> u(status_lock_);
  if (status_ == Status::UNPREPARED) {
    status_ = Status::PREPARING;
    result = true;
  }

  return result;
}

void Cache::SetPrepared() {
  std::unique_lock<std::mutex> u(status_lock_);
  status_ = Status::PREPARED;
}

void Cache::SetUnprepared() {
  std::unique_lock<std::mutex> u(status_lock_);
  status_ = Status::UNPREPARED;
}

void Cache::SetPreparing() {
  std::unique_lock<std::mutex> u(status_lock_);
  status_ = Status::PREPARING;
}

bool Cache::IsPrepared() {
  std::unique_lock<std::mutex> u(status_lock_);
  return (status_ == Status::PREPARED);
}

void Cache::ReleaseCache() {
  auto lock = GetWriterLock();
  SetStatus(Status::PREPARING);

  pkg_map_.clear();
  app_map_.clear();

  SetStatus(Status::UNPREPARED);
}

void Cache::SetStatus(Status status) {
  std::unique_lock<std::mutex> u(status_lock_);
  status_ = status;
}

std::unique_lock<std::shared_timed_mutex> Cache::GetWriterLock() {
  return std::unique_lock<std::shared_timed_mutex>(lock_);
}

void Cache::WriterUnLock() {
  lock_.unlock();
}

std::shared_lock<std::shared_timed_mutex> Cache::GetReaderLock() {
  return std::shared_lock<std::shared_timed_mutex>(lock_, std::defer_lock);
}

void Cache::ReaderUnLock() {
  lock_.unlock();
}

void Cache::AddPackage(std::string package, package_x* info) {
  auto ptr = std::shared_ptr<package_x>(info, pkgmgrinfo_basic_free_package);
  pkg_map_[package].push_back(ptr);
  pkg_map_[""].push_back(std::move(ptr));
}

void Cache::AddApplication(
    std::string app, std::shared_ptr<application_x> info) {
  app_map_[app].push_back(info);
  app_map_[""].push_back(std::move(info));
}

int Cache::UpdateCache(sqlite3* db, pid_t pid, uid_t uid, bool write,
    const std::string& locale) {
  // CacheProvider should lock first and try lock before executing this func
  pkg_map_.clear();
  app_map_.clear();

  GHashTable* list = g_hash_table_new(g_str_hash, g_str_equal);
  if (list == nullptr) {
    LOG(ERROR) << "Out of memory";
    return PMINFO_R_ERROR;
  }

  auto tmp_filter = reinterpret_cast<pkgmgrinfo_filter_x*>(
      calloc(1, sizeof(pkgmgrinfo_filter_x)));
  if (tmp_filter == nullptr) {
    LOG(ERROR) << "Out of memory";
    g_hash_table_destroy(list);
    return PMINFO_R_ERROR;
  }

  int ret = pkginfo_internal_filter_get_list(db, tmp_filter, uid_,
                                             locale.c_str(), list);
  if (ret != PMINFO_R_OK) {
    g_hash_table_destroy(list);
    free(tmp_filter);
    return ret;
  }

  GHashTableIter iter;
  gpointer value;
  g_hash_table_iter_init(&iter, list);
  while (g_hash_table_iter_next(&iter, nullptr, &value)) {
    auto* pkg = reinterpret_cast<package_x*>(value);
    AddPackage(pkg->package, pkg);
  }
  g_hash_table_destroy(list);

  std::vector<std::shared_ptr<application_x>> app_list;
  ret = pkgmgr_server::internal::appinfo_internal_filter_get_list(db,
      tmp_filter, uid_, uid, locale.c_str(), app_list);
  free(tmp_filter);
  if (ret == PMINFO_R_OK) {
    for (auto& app : app_list) {
      app->privileges = pkg_map_[app->package].front()->privileges;
      std::string appid = app->appid;
      AddApplication(std::move(appid), std::move(app));
    }
  }

  return 0;
}

std::vector<std::shared_ptr<package_x>> Cache::GetPackages(
    pid_t pid, bool write, pkgmgrinfo_filter_x* filter,
    const std::string& package) {
  std::vector<std::shared_ptr<package_x>> ret;

  for (auto& info : pkg_map_[package]) {
    bool pass = true;
    for (auto* it = filter->list; it != nullptr; it = g_slist_next(it)) {
      auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
      auto* checker = FilterCheckerProvider::GetInst().
          GetPkgFilterChecker(node->prop);
      if (!checker->CheckFilter(node, info.get())) {
        pass = false;
        break;
      }
    }
    if (pass)
      ret.push_back(info);
  }

  return ret;
}


std::vector<std::shared_ptr<application_x>> Cache::GetApplications(
    pid_t pid, bool write, pkgmgrinfo_filter_x* filter,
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
  for (auto& info : app_map_[app]) {
    bool pass = true;
    for (auto* it = filter->list; it != nullptr; it = g_slist_next(it)) {
      auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
      auto* checker = FilterCheckerProvider::GetInst().
          GetAppFilterChecker(node->prop);
      if (!checker->CheckFilter(node, info.get())) {
        pass = false;
        break;
      }
    }
    if (!pass)
      continue;

    if (!metadata_map.empty()) {
      pass = false;
      for (auto* it = info->metadata; it != nullptr; it = g_list_next(it)) {
        auto* node = reinterpret_cast<metadata_x*>(it->data);
        if (node->key != nullptr) {
          auto metadata = metadata_map.find(node->key);
          if (metadata != metadata_map.end() &&
              strstr(node->value ? node->value : "",
                  metadata->second.c_str()) != nullptr) {
            pass = true;
            break;
          }
        }
      }
    }

    if (pass)
      ret.push_back(info);
  }

  return ret;
}

}  // namespace database
}  // namespace pkgmgr_server
