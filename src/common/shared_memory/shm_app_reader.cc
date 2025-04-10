/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the License);
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "shm_app_reader.hh"

#include <sys/types.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include <unordered_set>

#include "utils/logging.hh"

#include "pkgmgrinfo_storage_status.h"
#include "filter_checker/filter_checker_provider.hh"
#include "manager/pkginfo_manager.h"
#include "shm_pkg_reader.hh"

#include <fstream>

#undef LOG_TAG
#define LOG_TAG "PKGMGR_INFO"

namespace pkgmgr_common {
namespace shared_memory {

inline bool CheckPrivilegeFilters(const char* pkgid, uid_t uid,
    const std::unordered_set<std::string>& privilege_filters) {
  ShmPkgReader pkg_reader(uid);

  auto pkg_info = pkg_reader.GetHandle(pkgid);
  if (!pkg_info)
    return false;

  for (const auto priv : pkg_info->GetPrivileges()) {
    if (priv.Value() != nullptr && privilege_filters.count(priv.Value()))
      return true;
  }

  return false;
}

inline bool CheckMetadataFilter(const AppInfoHandle* info,
    const std::unordered_map<std::string, std::string>& metadata_map) {
  for (const auto& node : info->GetMetadata()) {
    if (node.Key() != nullptr) {
      auto metadata = metadata_map.find(node.Key());
      if (metadata == metadata_map.end())
        continue;

      if (metadata->second.empty() ||
          strcmp(node.Value() ? node.Value() : "", metadata->second.c_str()) == 0)
        return true;
    }
  }
  return false;
}

int ShmAppReader::GetHandles(pkgmgrinfo_filter_x* filter,
    std::map<std::string, AppInfoHandle>& list) {
  FilterChecker filter_checker(uid_);
  if (!filter_checker.Init(filter)) {
    LOG(ERROR) << "Failted to initialize filter checker";
    return PMINFO_R_ERROR;
  }

  if (filter_checker.AppIdFilterValue()) {
    for (auto& reader : readers_) {
      int result;
      auto handle = reader.GetHandle(filter_checker.AppIdFilterValue(), &result);
      if (!handle) {
        if (result == TIZEN_ERROR_NO_DATA)
          continue;
        else if (result != TIZEN_ERROR_NONE)
          return PMINFO_R_ERROR;
      } else {
        if (filter_checker.Check(*handle))
          list.emplace(handle->GetAppId(), std::move(*handle));
        break;
      }
    }
  } else {
    for (auto& reader : readers_) {
      int result;
      auto handles = reader.GetHandles(&result);
      if (!handles && result != TIZEN_ERROR_NONE)
        return PMINFO_R_ERROR;

      if (!handles)
        continue;

      for (auto& handle : *handles)
        if (filter_checker.Check(handle))
          list.emplace(handle.GetAppId(), std::move(handle));
    }
  }

  return PMINFO_R_OK;
}

ShmAppReader::ShmAppReader(uid_t uid) : uid_(uid) {
  readers_.emplace_back(
      ShmNameProvider::AppConfig(uid),
      ShmNameProvider::AppHandle(uid),
      ShmNameProvider::AppIndexs(uid),
      ShmNameProvider::AppKeys(uid));
  if (uid > REGULAR_USER)
    readers_.emplace_back(
        ShmNameProvider::AppConfig(GLOBAL_USER),
        ShmNameProvider::AppHandle(GLOBAL_USER),
        ShmNameProvider::AppIndexs(GLOBAL_USER),
        ShmNameProvider::AppKeys(GLOBAL_USER));
}

bool ShmAppReader::Init() {
  if (_is_writer()) {
    LOGD("process(%d) is writer", getpid());
    return false;
  }

  for (auto& reader : readers_) {
    if (!reader.Init()) {
      LOGE("Init reader fail");
      return false;
    }
  }

  return true;
}

ShmAppReader::FilterChecker::FilterChecker(uid_t uid)
    : uid_(uid), appid_filter_(nullptr) {}

bool ShmAppReader::FilterChecker::Init(pkgmgrinfo_filter_x* filter) {
  for (auto* it = filter->list_metadata; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_metadata_node_x*>(it->data);
    if (node->key == nullptr)
      continue;

    metadata_map_[node->key] = (node->value ? node->value : "");
  }

  for (auto* it = filter->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);

    if (node->prop == E_PMINFO_APPINFO_PROP_APP_ID && node->value) {
      LOG(DEBUG) << "E_PMINFO_APPINFO_PROP_APP_ID filter : " << node->value;
      appid_filter_ = node->value;
    }

    if (node->prop == E_PMINFO_APPINFO_PROP_PRIVILEGE && node->value)
      privilege_filters_.emplace(node->value);
  }

  if (CheckAppStorageStatus(filter)) {
    if (pkgmgrinfo_appinfo_filter_add_bool(filter,
        PMINFO_APPINFO_PROP_APP_CHECK_STORAGE, true) != PMINFO_R_OK) {
      LOG(ERROR) << "Fail to add check storage value to filter";
      return false;
    }
  }

  for (auto* it = filter->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    filter_checker_.emplace_back(std::make_pair(FilterCheckerProvider::GetInst().
        GetAppFilterChecker(node->prop), node->value));
  }

  return true;
}

bool ShmAppReader::FilterChecker::Check(const AppInfoHandle& handle) {
  if (!metadata_map_.empty() && !CheckMetadataFilter(&handle, metadata_map_))
    return false;

  if (!privilege_filters_.empty() &&
      !CheckPrivilegeFilters(handle.GetPackage(), uid_, privilege_filters_))
    return false;

  for (auto [checker, value] : filter_checker_)
    if (!checker->CheckFilter(value, &handle))
      return false;

  return true;
}

const char* ShmAppReader::FilterChecker::AppIdFilterValue() {
  return appid_filter_;
}

}  // namespace shared_memory
}  // namespace pkgmgr_common
