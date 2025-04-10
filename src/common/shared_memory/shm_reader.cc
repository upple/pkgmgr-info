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

#include "shm_reader.hh"

#include <sys/types.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include "utils/logging.hh"

#include "pkgmgrinfo_storage_status.h"
#include "filter_checker/filter_checker_provider.hh"
#include "manager/pkginfo_manager.h"

#include <fstream>

#undef LOG_TAG
#define LOG_TAG "PKGMGR_INFO"

namespace pkgmgr_common {
namespace shared_memory {

template<typename T>
bool ShmReader<T>::Init() {
  if (!config_handler_.Load()) {
    LOGE("Failed to load config handler");
    return false;
  }

  int ret = config_handler_.GetReadLock();
  if (ret != 0) {
    LOGE("Fail to get read lock, %d", ret);
    return false;
  }

  auto indexs = ReadIndexs();
  if (!indexs) {
    LOGE("Failed to get pkg indexs");
    return false;
  }

  mapping_data_ = std::move(*indexs);

  return true;
}

template<typename T>
std::optional<std::vector<T>> ShmReader<T>::GetHandles(int* result) {
  return ReadHandles(result);
}

template<typename T>
std::optional<T> ShmReader<T>::GetHandle(const char* key, int* result) {
  int index = FindIndex(key, result);
  if (index < 0)
    return std::nullopt;

  auto handle = ReadHandle(mapping_data_[index].index, mapping_data_[index].len);
  if (!handle) {
    LOGE("Failed to read app");
    *result = TIZEN_ERROR_IO_ERROR;
    return std::nullopt;
  }

  *result = TIZEN_ERROR_NONE;
  return std::move(*handle);
}

template<typename T>
std::optional<std::vector<T>> ShmReader<T>::ReadHandles(int* result) {
  if (!result)
    return std::nullopt;
  *result = TIZEN_ERROR_NONE;

  auto indexs = ReadIndexs();
  if (!indexs) {
    LOGE("Failed to get app indexs");
    *result = TIZEN_ERROR_IO_ERROR;
    return std::nullopt;
  }

  if (indexs->empty()) {
    LOGD("The app doesn't exist");
    return std::vector<T>{};
  }

  if(!handle_mapper_.Init()) {
    *result = TIZEN_ERROR_IO_ERROR;
    return std::nullopt;
  }

  size_t mapping_len = GetMemSize();
  if(!handle_mapper_.LoadAll(mapping_len)) {
    *result = TIZEN_ERROR_IO_ERROR;
    return std::nullopt;
  }

  std::vector<T> handles;
  uint8_t* ptr = handle_mapper_.GetPtr();
  for (const auto& mapping : *indexs)
    handles.emplace_back(std::make_unique<tizen_base::Parcel>(ptr + mapping.index, mapping.len, true));

  return handles;
}

template<typename T>
std::optional<T> ShmReader<T>::ReadHandle(
    uint32_t index, uint32_t len) {
  if (mapping_data_.empty()) {
    LOGD("The handle doesn't exist");
    return std::nullopt;
  }

  if(!handle_mapper_.Init()) {
    return std::nullopt;
  }

  uint8_t* ptr = handle_mapper_.CopyPartial(index, len);
  if (ptr == nullptr) {
    return std::nullopt;
  }

  return T(std::make_unique<tizen_base::Parcel>(ptr, len, false));
}

template<typename T>
std::optional<std::vector<HandleMappingData>> ShmReader<T>::ReadIndexs() {
  size_t indexs_len = GetIndexMemSize();
  if (indexs_len == 0) {
    LOGD("Empty index");
    return std::vector<HandleMappingData>{};
  }

  if (indexs_len % sizeof(HandleMappingData) != 0) {
    LOGE("Invalid app indexs size : %zu", indexs_len);
    return std::nullopt;
  }
  int index_count = indexs_len / sizeof(HandleMappingData);

  if(!index_mapper_.Init()) {
    return std::nullopt;
  }

  if(!index_mapper_.LoadAll(indexs_len)) {
    return std::nullopt;
  }

  std::vector<HandleMappingData> result;
  auto ptr = (HandleMappingData*)index_mapper_.GetPtr();
  while(index_count--) {
    result.emplace_back(HandleMappingData {
      .key_index = ptr->key_index,
      .index = ptr->index,
      .len = ptr->len
    });
    ptr++;
  }

  return result;
}

template<typename T>
int ShmReader<T>::FindIndex(const char* key, int* result) {
  if (mapping_data_.empty()) {
    LOGD("The pkg doesn't exist");
    *result = TIZEN_ERROR_NO_DATA;
    return -1;
  }

  if(!key_mapper_.Init()) {
    *result = TIZEN_ERROR_IO_ERROR;
    return -1;
  }

  size_t mapping_len = GetKeyMemSize();
  if(!key_mapper_.LoadAll(mapping_len)) {
    *result = TIZEN_ERROR_IO_ERROR;
    return -1;
  }

  std::vector<const char*> keys;
  const char* ptr = reinterpret_cast<const char*>(key_mapper_.GetPtr());
  for (const auto& mapping : mapping_data_)
    keys.emplace_back(ptr + mapping.key_index);

  int l = 0;
  int r = keys.size();
  int index = -1;

  while (l < r) {
    int mid = (l + r) / 2;
    int result = strcmp(key, keys[mid]);
    if (result == 0) {
      index = mid;
      break;
    } else if (result < 0) {
      r = mid;
    } else {
      l = mid+1;
    }
  }

  *result = TIZEN_ERROR_NONE;
  return index;
}

template<typename T>
size_t ShmReader<T>::GetMemSize() const {
  return config_handler_.GetMemSize();
}

template<typename T>
size_t ShmReader<T>::GetIndexMemSize() const {
  return config_handler_.GetIndexMemSize();
}

template<typename T>
size_t ShmReader<T>::GetKeyMemSize() const {
  return config_handler_.GetKeyMemSize();
}

}  // namespace shared_memory
}  // namespace pkgmgr_common
