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

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <fstream>
#include <mutex>
#include <shared_mutex>
#include <unordered_set>

#include "filter_checker/filter_checker_provider.hh"
#include "manager/pkginfo_manager.h"
#include "pkgmgrinfo_storage_status.h"
#include "shm_pkg_reader.hh"
#include "utils/logging.hh"

#undef LOG_TAG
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

}  // namespace

namespace pkgmgr_common {
namespace shared_memory {

static const std::string APP_SHM_PREFIX = ".pkgmgr_info_app_";

inline bool CheckPrivilegeFilters(
    const PkgInfoHandleView& p_handle,
    const std::unordered_set<std::string_view>& privilege_filters) {
  for (const auto priv : p_handle.GetPrivileges()) {
    if (priv.Value() != nullptr && privilege_filters.count(priv.Value()))
      return true;
  }

  return false;
}

inline bool CheckMetadataFilter(
    const AppInfoHandleView* info,
    const std::unordered_map<std::string_view, std::string_view>&
        metadata_map) {
  for (const auto& node : info->GetMetadata()) {
    if (node.Key() != nullptr) {
      auto metadata = metadata_map.find(node.Key());
      if (metadata == metadata_map.end()) continue;

      if (metadata->second.empty() ||
          std::string_view(node.Value() ? node.Value() : "") ==
              metadata->second)
        return true;
    }
  }
  return false;
}

int ShmAppReader::GetHandles(pkgmgrinfo_filter_x* filter,
                             AppInfoHandleContainer& container) {
  FilterChecker filter_checker(uid_);
  if (!filter_checker.Init(filter)) {
    LOG(ERROR) << "Failted to initialize filter checker";
    return PMINFO_R_ERROR;
  }

  if (filter_checker.AppIdFilterValue()) {
    for (auto& reader : readers_) {
      ShmError result;
      auto handle =
          reader->GetHandle(filter_checker.AppIdFilterValue(), &result);
      if (!handle) {
        if (result == ShmError::NO_DATA)
          continue;
        else if (result != ShmError::NONE)
          return PMINFO_R_ERROR;
      } else {
        if (filter_checker.Check(*handle)) {
          size_t data_size;
          uint8_t* data = handle->Detach(&data_size);
          if (!container.FromRaw(data, data_size)) {
            LOGE("Failed to initailze container");
            free(data);
            return PMINFO_R_ERROR;
          }

          return PMINFO_R_OK;
        }
        break;
      }
    }
  } else {
    if (!filter_checker.HasPrivilegeFilter()) {
      for (auto& reader : readers_) {
        ShmError result;
        auto app_lock = reader->GetLock();
        if (!app_lock) {
          LOGW("Failed to get lock");
          return PMINFO_R_ERROR;
        }

        auto handles = reader->GetHandlesWithoutLock(&result);
        if (!handles && result != ShmError::NONE) return PMINFO_R_ERROR;

        if (!handles) continue;

        size_t total_handle_size = 0;
        std::vector<const AppInfoHandleView*> valid_handles;
        for (const auto& handle : handles->GetHandles()) {
          if (filter_checker.Check(handle)) {
            valid_handles.push_back(&handle);
            total_handle_size += handle.GetDataSize();
          }
        }

        container.ResizePool(container.PoolSize() + total_handle_size);
        for (const auto* handle : valid_handles) {
          if (!container.AddHandle(*handle)) {
            LOGE("Failed to add handle to container");
            return PMINFO_R_ERROR;
          }
        }
      }
    } else {
      std::vector<ShmReader<PkgInfoHandleView>*> pkg_readers;
      pkg_readers.emplace_back(
          ShmPkgReader::ShmPkgReaderProvider::GetReader(uid_));
      if (uid_ > REGULAR_USER)
        pkg_readers.emplace_back(
            ShmPkgReader::ShmPkgReaderProvider::GetReader(GLOBAL_USER));

      auto app_it = readers_.begin();
      auto pkg_it = pkg_readers.begin();

      while (app_it != readers_.end() && pkg_it != pkg_readers.end()) {
        auto pkg_lock = (*pkg_it)->GetLock();
        auto app_lock = (*app_it)->GetLock();

        if (!pkg_lock || !app_lock) {
          LOGW("Failed to get lock");
          return PMINFO_R_ERROR;
        }

        ShmError result;
        auto app_handles = (*app_it)->GetHandlesWithoutLock(&result);
        if (!app_handles && result != ShmError::NONE) return PMINFO_R_ERROR;

        if (!app_handles) {
          app_it++;
          pkg_it++;
          continue;
        }

        size_t total_handle_size = 0;
        std::vector<const AppInfoHandleView*> valid_handles;
        for (const auto& a_handle : app_handles->GetHandles()) {
          auto pkg_mapping_data = a_handle.GetPkgMappingData();
          if (!pkg_mapping_data) continue;

          if (filter_checker.Check(a_handle)) {
            ShmError result;
            auto p_handle = (*pkg_it)->GetHandleWithoutLock(
                pkg_mapping_data->index, pkg_mapping_data->len, &result);
            if (!p_handle) continue;

            if (filter_checker.CheckPrivilege(*p_handle)) {
              valid_handles.push_back(&a_handle);
              total_handle_size += a_handle.GetDataSize();
            }
          }
        }

        container.ResizePool(container.PoolSize() + total_handle_size);
        for (const auto* handle : valid_handles) {
          if (!container.AddHandle(*handle)) {
            LOGE("Failed to add handle to container");
            return PMINFO_R_ERROR;
          }
        }

        pkg_lock->Unlock();
        app_lock->Unlock();

        app_it++;
        pkg_it++;
      }
    }
  }

  return PMINFO_R_OK;
}

ShmAppReader::ShmAppReader(uid_t uid) : uid_(uid) {
  readers_.emplace_back(ShmAppReader::ShmAppReaderProvider::GetReader(uid));
  if (uid > REGULAR_USER)
    readers_.emplace_back(
        ShmAppReader::ShmAppReaderProvider::GetReader(GLOBAL_USER));
}

ShmAppReader::FilterChecker::FilterChecker(uid_t uid)
    : uid_(uid), appid_filter_(nullptr) {}

bool ShmAppReader::FilterChecker::Init(pkgmgrinfo_filter_x* filter) {
  for (auto* it = filter->list_metadata; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_metadata_node_x*>(it->data);
    if (node->key == nullptr) continue;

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
    if (pkgmgrinfo_appinfo_filter_add_bool(
            filter, PMINFO_APPINFO_PROP_APP_CHECK_STORAGE, true) !=
        PMINFO_R_OK) {
      LOG(ERROR) << "Fail to add check storage value to filter";
      return false;
    }
  }

  for (auto* it = filter->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    if (node->prop == E_PMINFO_APPINFO_PROP_PRIVILEGE) continue;

    filter_checker_.emplace_back(std::make_pair(
        FilterCheckerProvider::GetInst().GetAppFilterChecker(node->prop),
        node->value));
  }

  return true;
}

bool ShmAppReader::FilterChecker::Check(const AppInfoHandleView& handle) {
  if (!metadata_map_.empty() && !CheckMetadataFilter(&handle, metadata_map_))
    return false;

  for (auto [checker, value] : filter_checker_)
    if (!checker->CheckFilter(value, &handle)) return false;

  return true;
}

bool ShmAppReader::FilterChecker::CheckPrivilege(
    const PkgInfoHandleView& p_handle) {
  if (!CheckPrivilegeFilters(p_handle, privilege_filters_)) return false;

  return true;
}

const char* ShmAppReader::FilterChecker::AppIdFilterValue() {
  return appid_filter_;
}

bool ShmAppReader::FilterChecker::HasPrivilegeFilter() {
  return !privilege_filters_.empty();
}

ShmReader<AppInfoHandleView>* ShmAppReader::ShmAppReaderProvider::GetReader(
    uid_t uid) {
  static std::shared_mutex lock_;
  std::shared_lock<std::shared_mutex> s(lock_);

  uid = ConvertUID(uid);
  auto it = readers_map_.find(uid);
  if (it != readers_map_.end()) return it->second;

  s.unlock();
  std::unique_lock<std::shared_mutex> u(lock_);
  auto* prov = readers_map_[uid];
  if (prov == nullptr)
    readers_map_[uid] =
        new ShmReader<AppInfoHandleView>(APP_SHM_PREFIX + std::to_string(uid));

  return readers_map_[uid];
}

}  // namespace shared_memory
}  // namespace pkgmgr_common
