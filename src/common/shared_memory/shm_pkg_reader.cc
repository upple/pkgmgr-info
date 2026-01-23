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

#include "shm_pkg_reader.hh"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <fstream>
#include <mutex>
#include <shared_mutex>

#include "filter_checker/filter_checker_provider.hh"
#include "manager/pkginfo_manager.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_storage_status.h"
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

static const std::string PKG_SHM_PREFIX = ".pkgmgr_info_pkg_";

inline bool CheckMetadataFilter(
    const PkgInfoHandleView* info,
    const std::unordered_map<std::string_view, std::string_view>&
        metadata_map) {
  for (auto node : info->GetMetadata()) {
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

inline bool CheckPkgFilters(
    pkgmgrinfo_filter_x* filter, const PkgInfoHandleView* info,
    const std::unordered_map<std::string_view, std::string_view>&
        metadata_map) {
  for (auto* it = filter->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    auto* checker =
        FilterCheckerProvider::GetInst().GetPkgFilterChecker(node->prop);
    if (!checker->CheckFilter(node->value, info)) return false;
  }

  bool pass = true;
  if (!metadata_map.empty()) pass = CheckMetadataFilter(info, metadata_map);

  return pass;
}

int ShmPkgReader::GetHandles(pkgmgrinfo_filter_x* filter,
                             PkgInfoHandleContainer& container) {
  FilterChecker filter_checker;
  if (!filter_checker.Init(filter)) {
    LOG(ERROR) << "Failed to initialize filter checker";
    return PMINFO_R_ERROR;
  }

  if (filter_checker.PkgIdFilterValue()) {
    for (auto reader : readers_) {
      ShmError result;
      auto handle =
          reader->GetHandle(filter_checker.PkgIdFilterValue(), &result);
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
            LOGE("Failed to initialze container");
            free(data);
            return PMINFO_R_ERROR;
          }

          return PMINFO_R_OK;
        }
        break;
      }
    }
  } else {
    for (auto reader : readers_) {
      auto lock = reader->GetLock();
      if (!lock) {
        LOGW("Failed to get lock");
        return PMINFO_R_ERROR;
      }

      ShmError result;
      auto handles = reader->GetHandlesWithoutLock(&result);
      if (!handles && result != ShmError::NONE) return PMINFO_R_ERROR;
      if (!handles) continue;

      size_t total_handle_size = 0;
      std::vector<const PkgInfoHandleView*> valid_handles;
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
  }

  return PMINFO_R_OK;
}

ShmPkgReader::ShmPkgReader(uid_t uid) {
  readers_.emplace_back(ShmPkgReader::ShmPkgReaderProvider::GetReader(uid));
  if (uid > REGULAR_USER)
    readers_.emplace_back(
        ShmPkgReader::ShmPkgReaderProvider::GetReader(GLOBAL_USER));
}

bool ShmPkgReader::FilterChecker::Init(pkgmgrinfo_filter_x* filter) {
  for (auto* it = filter->list_pkg_metadata; it != nullptr;
       it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_metadata_node_x*>(it->data);
    if (node->key == nullptr) continue;

    metadata_map_[node->key] = (node->value ? node->value : "");
  }

  for (auto* it = filter->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    if (node->prop == E_PMINFO_PKGINFO_PROP_PACKAGE_ID && node->value) {
      LOG(DEBUG) << "E_PMINFO_PKGINFO_PROP_PACKAGE_ID filter : " << node->value;
      pkgid_filter_ = node->value;
      break;
    }
  }

  if (CheckPackageStorageStatus(filter)) {
    if (pkgmgrinfo_pkginfo_filter_add_bool(
            filter, PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE, true) !=
        PMINFO_R_OK) {
      LOG(ERROR) << "Fail to add check storage value to filter";
      return false;
    }
  }

  for (auto* it = filter->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    filter_checker_.emplace_back(std::make_pair(
        FilterCheckerProvider::GetInst().GetPkgFilterChecker(node->prop),
        node->value));
  }

  return true;
}

bool ShmPkgReader::FilterChecker::Check(const PkgInfoHandleView& handle) {
  if (!metadata_map_.empty() && !CheckMetadataFilter(&handle, metadata_map_))
    return false;

  for (auto [checker, value] : filter_checker_)
    if (!checker->CheckFilter(value, &handle)) return false;

  return true;
}

const char* ShmPkgReader::FilterChecker::PkgIdFilterValue() {
  return pkgid_filter_;
}

ShmReader<PkgInfoHandleView>* ShmPkgReader::ShmPkgReaderProvider::GetReader(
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
        new ShmReader<PkgInfoHandleView>(PKG_SHM_PREFIX + std::to_string(uid));

  return readers_map_[uid];
}

}  // namespace shared_memory
}  // namespace pkgmgr_common
