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

#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <sys/types.h>

#include "abstract_db_handler.hh"
#include "db_type.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgr_info_handle.hh"
#include "shm_config.hh"

namespace pkgmgr_server {
namespace shared_memory {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

namespace pc = pkgmgr_common;
namespace ps = pkgmgr_common::shared_memory;

class LockGuard {
 public:
  LockGuard(ps::ShmConfigHandler& config_handler) : config_handler_(config_handler) {
    config_handler_.GetWriteLock();
  }

  ~LockGuard() {
    config_handler_.Unlock();
  }

 private:
  ps::ShmConfigHandler& config_handler_;
};

template <typename T>
class ShmWriter {
 public:
  ShmWriter(const char* config_shm_name,
      const char* handle_shm_name, const char* index_shm_name,
      const char* key_shm_name) :
          config_handler_(config_shm_name),
          handle_mapper_(handle_shm_name),
          index_mapper_(index_shm_name),
          key_mapper_(key_shm_name) {}
  bool Init();
  bool CreateSharedMemory(const std::vector<T>& handles);
  bool Erase(const std::string& key);
  bool Insert(const T& handle);
  LockGuard GetLock();

 private:
  bool WriteHandles(const std::vector<T>& handles);
  bool WriteIndexs(
      const std::vector<ps::HandleMappingData>& indexs);
  bool RemoveIndex(size_t index, size_t key_size);
  bool RemoveKey(int index);
  bool InsertHandle(const T& pkg, int index, int key_index);
  bool InsertIndex(const ps::HandleMappingData& data, size_t index, size_t key_size);
  bool InsertKey(const char* key, int index);
  void WriteKey(const char* key, size_t size, int index);
  void WriteHandle(const T& pkg, int index);
  int PrepareHandleSpace(size_t size);
  std::pair<int, int> GetHandleIndex(const char* pkgid) const;
  std::pair<int, int> GetHandleInsertIndex(const char* pkgid) const;
  size_t GetHandleSize() const;

  ps::ShmConfigHandler config_handler_;
  ps::ShmWriteMapper handle_mapper_;
  ps::ShmWriteMapper index_mapper_;
  ps::ShmWriteMapper key_mapper_;

  std::set<std::pair<size_t, size_t>> free_space_;
};

template class ShmWriter<pc::PkgInfoHandle>;
template class ShmWriter<pc::AppInfoHandle>;

}  // namespace shared_memory
}  // namespace pkgmgr_server

#endif  // SHM_WRITER_HH_

