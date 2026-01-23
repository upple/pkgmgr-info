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

#include "shm_writer.hh"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include <algorithm>
#include <vector>

#include "db_handle_provider.hh"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"

#ifndef OWNER_ROOT
#define OWNER_ROOT 0
#endif
#ifndef GLOBAL_USER
#define GLOBAL_USER tzplatform_getuid(TZ_SYS_GLOBALAPP_USER)
#endif

#include <fstream>

namespace pkgmgr_server {
namespace shared_memory {

namespace pc = pkgmgr_common;
namespace ps = pkgmgr_common::shared_memory;

template <typename T>
bool ShmWriter<T>::Init() {
  if (config_handler_.Create() != ps::ShmError::NONE) {
    LOGE("Failed to create config handler");
    return false;
  }

  return true;
}

template <typename T>
std::optional<std::vector<ps::HandleMappingData>>
ShmWriter<T>::CreateSharedMemory(const std::vector<T>& handles) {
  auto indexs = WriteHandles(handles);
  if (!indexs) {
    LOGE("WriteHandles fail");
    config_handler_.SetShmStatus(ps::ShmStatus::INVALID);
    return std::nullopt;
  }

  LOGW("handle(%zu) index(%zu) key(%zu)", handle_mapper_.GetMemSize(),
       index_mapper_.GetMemSize(), key_mapper_.GetMemSize());

  return indexs;
}

template <typename T>
bool ShmWriter<T>::RegenerateSharedMemory() {
  auto ret = config_handler_.SetShmStatus(ps::ShmStatus::INVALID);
  if (ret != ps::ShmError::NONE) {
    LOGE("Cannot Change Shm Status");
    return false;
  }

  if (handle_mapper_.Regenerate() != ps::ShmError::NONE) {
    LOGE("Cannot Regenerate SharedMemory Handle");
    return false;
  }

  if (index_mapper_.Regenerate() != ps::ShmError::NONE) {
    LOGE("Cannot Regenerate SharedMemory Handle");
    return false;
  }

  if (key_mapper_.Regenerate() != ps::ShmError::NONE) {
    LOGE("Cannot Regenerate SharedMemory Handle");
    return false;
  }

  if (config_handler_.Clear() != ps::ShmError::NONE) {
    LOGE("Cannot Clear Config Handle");
    return false;
  }

  if (config_handler_.Create() != ps::ShmError::NONE) {
    LOGE("Cannot Create Config Handle");
    return false;
  }

  ret = config_handler_.SetShmStatus(ps::ShmStatus::WRITING);
  if (ret != ps::ShmError::NONE) {
    LOGE("SetShmStatus fail");
    return false;
  }

  LOGD("RegenerateSharedMemory Done");
  return true;
}

template <typename T>
std::optional<std::vector<ps::HandleMappingData>> ShmWriter<T>::WriteHandles(
    const std::vector<T>& handles) {
  size_t handle_mem_size = 0;
  size_t key_mem_size = 0;
  std::vector<size_t> key_sizes;
  for (const auto& it : handles) {
    size_t key_size = strlen(it.GetKey()) + 1;
    handle_mem_size += it.GetDataSize();
    key_mem_size += key_size;
    key_sizes.emplace_back(key_size);
  }
  LOGD("handle_mem_size : %zu", handle_mem_size);

  if (handle_mapper_.Init(handle_mem_size) != ps::ShmError::NONE) {
    LOGE("handle_mapper_ init fail");
    return std::nullopt;
  }

  if (key_mapper_.Init(key_mem_size) != ps::ShmError::NONE) {
    LOGE("key_mapper_ init fail");
    return std::nullopt;
  }

  int index = 0;
  int key_index = 0;
  std::vector<ps::HandleMappingData> indexs;
  for (size_t i = 0; i < handles.size(); ++i) {
    WriteKey(handles[i].GetKey(), key_sizes[i], key_index);
    WriteHandle(handles[i], index);
    LOGD("inserted handle (%d, %d, %u, %s, %s)", key_index, index,
         handles[i].GetDataSize(), handles[i].GetKey(), base_name_.c_str());

    indexs.emplace_back(
        ps::HandleMappingData{.key_index = static_cast<uint32_t>(key_index),
                              .index = static_cast<uint32_t>(index),
                              .len = handles[i].GetDataSize()});
    key_index += key_sizes[i];
    index += handles[i].GetDataSize();
  }

  if (!WriteIndexs(indexs)) {
    LOGE("WriteIndexs fail");
    return std::nullopt;
  }

  LOGW("Success to write handles size : %zu", handles.size());

  return indexs;
}

template <typename T>
bool ShmWriter<T>::Erase(const std::string& key) {
  auto [index, key_index] = GetHandleIndex(key.c_str());
  if (index == -1 || key_index == -1) {
    LOGD("key : %s doesn't already exist", key.c_str());
    return true;
  }

  LOGD("Erase key %s, handle_index : %d, key_index : %d", key.c_str(), index,
       key_index);

  if (!RemoveKey(key_index)) {
    LOGE("Failed to remove key");
    return false;
  }

  if (!RemoveIndex(index, key.length() + 1)) {
    LOGE("Failed to remove index");
    return false;
  }

  return true;
}

template <typename T>
std::optional<ps::HandleMappingData> ShmWriter<T>::Insert(const T& handle) {
  auto [index, key_index] = GetHandleInsertIndex(handle.GetKey());
  if (index == -1) {
    LOGE("GetHandleInsertIndex fail");
    return std::nullopt;
  }

  return InsertHandle(handle, index, key_index);
}

template <typename T>
bool ShmWriter<T>::ClearSharedMemory() {
  bool ret = true;

  handle_version_ = 0;
  index_version_ = 0;
  key_version_ = 0;

  config_handler_.SetShmStatus(ps::ShmStatus::INVALID);
  if (config_handler_.Clear() != ps::ShmError::NONE) ret = false;
  if (handle_mapper_.Clear() != ps::ShmError::NONE) ret = false;
  if (index_mapper_.Clear() != ps::ShmError::NONE) ret = false;
  if (key_mapper_.Clear() != ps::ShmError::NONE) ret = false;

  free_space_.clear();

  return ret;
}

template <typename T>
ps::ShmError ShmWriter<T>::SetStatus(ps::ShmStatus status) {
  return config_handler_.SetShmStatus(status);
}

template <typename T>
bool ShmWriter<T>::WriteIndexs(
    const std::vector<ps::HandleMappingData>& indexs) {
  size_t mem_size = sizeof(ps::HandleMappingData) * indexs.size();
  if (index_mapper_.Init(mem_size) != ps::ShmError::NONE) {
    LOGE("index_mapper_ init fail");
    return false;
  }

  auto* ptr = (ps::HandleMappingData*)index_mapper_.GetPtr();
  for (const auto& it : indexs) {
    memcpy(ptr, &it, sizeof(it));
    ptr++;
  }

  return true;
}

template <typename T>
std::pair<int, int> ShmWriter<T>::GetHandleIndex(const char* key) const {
  int l = 0;
  int r = GetHandleSize();
  auto* ptr = (ps::HandleMappingData*)index_mapper_.GetPtr();

  while (l < r) {
    int mid = (l + r) / 2;
    const char* key_ptr = reinterpret_cast<const char*>(key_mapper_.GetPtr() +
                                                        ptr[mid].key_index);
    int result = strcmp(key, key_ptr);
    if (result == 0)
      return std::make_pair(mid, ptr[mid].key_index);
    else if (result < 0)
      r = mid;
    else
      l = mid + 1;
  }

  return std::make_pair(-1, -1);
}

template <typename T>
std::pair<int, int> ShmWriter<T>::GetHandleInsertIndex(const char* key) const {
  int l = 0;
  int r = GetHandleSize();
  auto* ptr = (ps::HandleMappingData*)index_mapper_.GetPtr();

  while (l < r) {
    int mid = (l + r) / 2;
    const char* key_ptr = reinterpret_cast<const char*>(key_mapper_.GetPtr() +
                                                        ptr[mid].key_index);
    int result = strcmp(key, key_ptr);
    if (result == 0) {
      LOGE("The package[%s] to insert already exists", key);
      return std::make_pair(-1, -1);
    } else if (result < 0) {
      r = mid;
    } else {
      l = mid + 1;
    }
  }

  if (l == static_cast<int>(GetHandleSize()))
    return std::make_pair(l, key_mapper_.GetMemSize());
  return std::make_pair(l, ptr[l].key_index);
}

template <typename T>
bool ShmWriter<T>::RemoveIndex(size_t index, size_t key_size) {
  auto* ptr = reinterpret_cast<ps::HandleMappingData*>(index_mapper_.GetPtr());
  size_t handle_size = GetHandleSize();

  free_space_.emplace(ptr[index].len, ptr[index].index);

  int moved_num = handle_size - index - 1;
  if (moved_num > 0)
    memmove((void*)&ptr[index], (void*)&ptr[index + 1],
            moved_num * sizeof(ps::HandleMappingData));

  index_mapper_.Resize(index_mapper_.GetMemSize() -
                       sizeof(ps::HandleMappingData));

  // Resize may change real ptr
  ptr = reinterpret_cast<ps::HandleMappingData*>(index_mapper_.GetPtr());
  for (size_t i = index; i < GetHandleSize(); ++i) ptr[i].key_index -= key_size;

  return true;
}

template <typename T>
bool ShmWriter<T>::RemoveKey(int index) {
  if (index < 0) {
    LOGE("invalid index : %d", index);
    return false;
  }

  const char* ptr = reinterpret_cast<const char*>(key_mapper_.GetPtr());
  size_t handle_size = key_mapper_.GetMemSize();

  size_t key_size = strlen(ptr + index) + 1;
  size_t moved_num = handle_size - index - key_size;
  if (moved_num > 0)
    memmove((void*)(ptr + index), (void*)(ptr + index + key_size), moved_num);

  LOGE("key_mapper size from : %zu", key_mapper_.GetMemSize());
  key_mapper_.Resize(key_mapper_.GetMemSize() - key_size);
  LOGE("key_mapper size to : %zu", key_mapper_.GetMemSize());

  return true;
}

template <typename T>
std::optional<ps::HandleMappingData> ShmWriter<T>::InsertHandle(const T& handle,
                                                                int index,
                                                                int key_index) {
  if (!InsertKey(handle.GetKey(), key_index)) {
    LOGE("Failed to insert key");
    return std::nullopt;
  }

  int handle_insert_index = PrepareHandleSpace(handle.GetDataSize());
  if (handle_insert_index < 0) {
    LOGE("Failed to prepare handle space");
    return std::nullopt;
  }

  ps::HandleMappingData data{
      .key_index = static_cast<uint32_t>(key_index),
      .index = static_cast<uint32_t>(handle_insert_index),
      .len = handle.GetDataSize(),
  };
  if (!InsertIndex(data, index, strlen(handle.GetKey()) + 1)) {
    LOGE("Failed to insert index");
    return std::nullopt;
  }

  WriteHandle(handle, handle_insert_index);

  LOGD("inserted handle (%d, %d, %u, %s, %s)", key_index, index,
       handle.GetDataSize(), handle.GetKey(), base_name_.c_str());

  return data;
}

template <typename T>
bool ShmWriter<T>::InsertIndex(const ps::HandleMappingData& data, size_t index,
                               size_t key_size) {
  int moved_num = GetHandleSize() - index;
  if (index_mapper_.Resize(index_mapper_.GetMemSize() +
                           sizeof(ps::HandleMappingData)) !=
      ps::ShmError::NONE) {
    LOGE("Failed to resize index mapper");
    return false;
  }

  auto* ptr = (ps::HandleMappingData*)index_mapper_.GetPtr();
  if (moved_num > 0)
    memmove((void*)&ptr[index + 1], (void*)&ptr[index],
            moved_num * sizeof(ps::HandleMappingData));

  for (size_t i = index + 1; i < GetHandleSize(); ++i)
    ptr[i].key_index += key_size;
  ptr[index] = data;

  return true;
}

template <typename T>
bool ShmWriter<T>::InsertKey(const char* key, int index) {
  char* ptr = reinterpret_cast<char*>(key_mapper_.GetPtr());
  size_t key_size = strlen(key) + 1;
  int moved_num = key_mapper_.GetMemSize() - index;
  if (key_mapper_.Resize(key_mapper_.GetMemSize() + key_size) !=
      ps::ShmError::NONE) {
    LOGE("Failed to resize index mapper");
    return false;
  }

  // Resize may change real ptr
  ptr = reinterpret_cast<char*>(key_mapper_.GetPtr());
  if (moved_num > 0)
    memmove((void*)(ptr + index + key_size), (void*)(ptr + index), moved_num);
  memcpy(ptr + index, key, key_size);

  return true;
}

template <typename T>
void ShmWriter<T>::WriteKey(const char* key, size_t size, int index) {
  uint8_t* ptr = key_mapper_.GetPtr();
  memcpy(ptr + index, key, size);
}

template <typename T>
void ShmWriter<T>::WriteHandle(const T& handle, int index) {
  uint8_t* ptr = handle_mapper_.GetPtr();
  memcpy(ptr + index, handle.GetData(), handle.GetDataSize());
}

template <typename T>
int ShmWriter<T>::PrepareHandleSpace(size_t size) {
  LOGD("Try to prepare handle space, size(%zu)", size);
  auto it = free_space_.begin();
  while (it != free_space_.end()) {
    if (it->first >= size) {
      LOGD("Find free mem space (%zu, %zu)", it->first, it->second);
      break;
    }
    it++;
  }

  if (it != free_space_.end()) {
    LOGD("there is free space");
    size_t new_len = it->first - size;
    size_t index = it->second + size;
    int result = it->second;
    free_space_.erase(it);

    if (new_len > 0) {
      LOGD("new len : %zu", new_len);
      free_space_.emplace(new_len, index);
    }

    return result;
  }

  int result = handle_mapper_.GetMemSize();
  if (handle_mapper_.Resize(handle_mapper_.GetMemSize() + size) !=
      ps::ShmError::NONE) {
    LOGE("Failed to resize handle mapper");
    return -1;
  }
  LOGD("handle size from[%d] to [%zu]", result, handle_mapper_.GetMemSize());

  return result;
}

template <typename T>
size_t ShmWriter<T>::GetHandleSize() const {
  return index_mapper_.GetMemSize() / sizeof(ps::HandleMappingData);
}

template <typename T>
std::optional<ps::ShmLockGuard> ShmWriter<T>::GetLock() {
  auto lock = config_handler_.GetWriteLock();
  if (lock) {
    return lock;
  }

  LOGE("Writer lock fail! (timeout:5)");
  if (!RegenerateSharedMemory()) {
    LOGE("Writer regenerate fail");
    return std::nullopt;
  }
  LOGI("Writer regenerate shm done");

  lock = config_handler_.GetWriteLock();
  if (!lock) {
    LOGE("Writer lock fail twice");
    return std::nullopt;
  }

  auto result = config_handler_.SetShmStatus(ps::ShmStatus::VALID);
  if (result != ps::ShmError::NONE) {
    LOGE("Writer cannot set status");
    return std::nullopt;
  }

  return lock;
}

template class ShmWriter<pc::PkgInfoHandleView>;
template class ShmWriter<pc::AppInfoHandleView>;

}  // namespace shared_memory
}  // namespace pkgmgr_server
