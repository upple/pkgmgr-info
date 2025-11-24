/*
 * Copyright (c) 2024 Samsung Electronics Co., Ltd All Rights Reserved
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

#ifndef SHM_WRITER_HH_
#define SHM_WRITER_HH_

#include <sys/types.h>

#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "abstract_db_handler.hh"
#include "db_type.hh"
#include "pkgmgr_info_handle.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"
#include "shm_config.hh"

namespace pkgmgr_server {
namespace shared_memory {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

namespace pc = pkgmgr_common;
namespace ps = pkgmgr_common::shared_memory;

template <typename T>
class ShmWriter {
 public:
  ShmWriter(std::string base_name)
      : base_name_(std::move(base_name)),
        config_handler_(base_name_ + "_config"),
        handle_mapper_(base_name_ + "_handle"),
        index_mapper_(base_name_ + "_indexs"),
        key_mapper_(base_name_ + "_keys"),
        handle_version_(0),
        index_version_(0),
        key_version_(0) {}
  bool Init();
  std::optional<std::vector<ps::HandleMappingData>> CreateSharedMemory(
      const std::vector<T>& handles);
  bool Erase(const std::string& key);
  std::optional<ps::HandleMappingData> Insert(const T& handle);
  bool ClearSharedMemory();
  bool RegenerateSharedMemory();
  ps::ShmError SetStatus(ps::ShmStatus status);
  std::optional<ps::ShmLockGuard> GetLock();

 private:
  std::optional<std::vector<ps::HandleMappingData>> WriteHandles(
      const std::vector<T>& handles);
  bool WriteIndexs(const std::vector<ps::HandleMappingData>& indexs);
  bool RemoveIndex(size_t index, size_t key_size);
  bool RemoveKey(int index);
  std::optional<ps::HandleMappingData> InsertHandle(const T& pkg, int index,
                                                    int key_index);
  bool InsertIndex(const ps::HandleMappingData& data, size_t index,
                   size_t key_size);
  bool InsertKey(const char* key, int index);
  void WriteKey(const char* key, size_t size, int index);
  void WriteHandle(const T& pkg, int index);
  int PrepareHandleSpace(size_t size);
  std::pair<int, int> GetHandleIndex(const char* pkgid) const;
  std::pair<int, int> GetHandleInsertIndex(const char* pkgid) const;
  size_t GetHandleSize() const;

  std::string base_name_;
  ps::ShmConfigHandler config_handler_;
  ps::ShmWriteMapper handle_mapper_;
  ps::ShmWriteMapper index_mapper_;
  ps::ShmWriteMapper key_mapper_;

  size_t handle_version_;
  size_t index_version_;
  size_t key_version_;

  std::set<std::pair<size_t, size_t>> free_space_;
};

extern template class ShmWriter<pc::PkgInfoHandle>;
extern template class ShmWriter<pc::AppInfoHandle>;

}  // namespace shared_memory
}  // namespace pkgmgr_server

#endif  // SHM_WRITER_HH_
