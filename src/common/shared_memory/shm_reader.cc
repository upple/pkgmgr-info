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

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <fstream>

#include "filter_checker/filter_checker_provider.hh"
#include "manager/pkginfo_manager.h"
#include "pkgmgrinfo_storage_status.h"
#include "utils/logging.hh"

#undef LOG_TAG
#define LOG_TAG "PKGMGR_INFO"

namespace pkgmgr_common {
namespace shared_memory {

template <typename T>
std::optional<ShmLockGuard> ShmReader<T>::Load(
    ShmError* result, std::shared_lock<std::shared_mutex>& s) {
  *result = config_handler_.Load();
  if (*result != ShmError::NONE) return std::nullopt;

  ShmStatus shm_status = config_handler_.GetShmStatus();
  if (shm_status == ShmStatus::WRITING) {
    *result = ShmError::READ_LOCK;
    return std::nullopt;
  }

  if (shm_status == ShmStatus::INVALID) {
    do {
      LOGW("config is not valid, reload");
      s.unlock();
      std::unique_lock<std::shared_mutex> u(lock_);
      shm_status = config_handler_.GetShmStatus();
      if (shm_status == ShmStatus::WRITING) {
        *result = ShmError::READ_LOCK;
        return std::nullopt;
      }

      if (shm_status == ShmStatus::VALID) {
        u.unlock();
        s.lock();
        break;
      }

      ShmError ret = ShmError::NONE;
      ret = config_handler_.Unload();
      if (ret != ShmError::NONE) LOGE("config_handler_.Unload() fail");

      ret = handle_mapper_.Unload();
      if (ret != ShmError::NONE) LOGE("handle_mapper_.Unload() fail");

      ret = index_mapper_.Unload();
      if (ret != ShmError::NONE) LOGE("index_mapper_.Unload() fail");

      ret = key_mapper_.Unload();
      if (ret != ShmError::NONE) LOGE("key_mapper_.Unload() fail");

      if (ret != ShmError::NONE) {
        *result = ret;
        return std::nullopt;
      }

      ret = config_handler_.Load();
      if (ret != ShmError::NONE) {
        *result = ret;
        return std::nullopt;
      }

      u.unlock();
      s.lock();

      if (config_handler_.GetShmStatus() != ShmStatus::VALID) {
        LOGW("config is not valid, need to reload");
        *result = ShmError::SYSTEM;
        return std::nullopt;
      }
    } while (0);
  }

  auto read_lock = config_handler_.GetReadLock();
  if (!read_lock) {
    LOGE("Fail to get read lock");
    *result = ShmError::READ_LOCK;
    return std::nullopt;
  }

  *result = handle_mapper_.LoadAll();
  if (*result != ShmError::NONE) {
    LOGE("Failed to load handle");
    return std::nullopt;
  }

  *result = index_mapper_.LoadAll();
  if (*result != ShmError::NONE) {
    LOGE("Failed to load index");
    return std::nullopt;
  }

  *result = key_mapper_.LoadAll();
  if (*result != ShmError::NONE) {
    LOGE("Failed to load key");
    return std::nullopt;
  }

  has_mapping_ = true;

  return read_lock;
}

template <typename T>
std::optional<ShmLockGuard> ShmReader<T>::LoadWithoutHandleMapping(
    ShmError* result, std::shared_lock<std::shared_mutex>& s) {
  *result = config_handler_.Load();
  if (*result != ShmError::NONE) return std::nullopt;

  ShmStatus shm_status = config_handler_.GetShmStatus();
  if (shm_status == ShmStatus::WRITING) {
    *result = ShmError::READ_LOCK;
    return std::nullopt;
  }

  if (shm_status == ShmStatus::INVALID) {
    do {
      LOGW("config is not valid, reload");
      s.unlock();
      std::unique_lock<std::shared_mutex> u(lock_);
      shm_status = config_handler_.GetShmStatus();
      if (shm_status == ShmStatus::WRITING) {
        *result = ShmError::READ_LOCK;
        return std::nullopt;
      }

      if (shm_status == ShmStatus::VALID) {
        u.unlock();
        s.lock();
        break;
      }

      ShmError ret = ShmError::NONE;
      ret = config_handler_.Unload();
      if (ret != ShmError::NONE) LOGE("config_handler_.Unload() fail");

      ret = key_mapper_.Unload();
      if (ret != ShmError::NONE) LOGE("key_mapper_.Unload() fail");

      ret = index_mapper_.Unload();
      if (ret != ShmError::NONE) LOGE("index_mapper_.Unload() fail");

      if (ret != ShmError::NONE) {
        *result = ret;
        return std::nullopt;
      }

      ret = config_handler_.Load();
      if (ret != ShmError::NONE) {
        *result = ret;
        return std::nullopt;
      }

      u.unlock();
      s.lock();

      if (config_handler_.GetShmStatus() != ShmStatus::VALID) {
        LOGW("config is not valid, need to reload");
        *result = ShmError::SYSTEM;
        return std::nullopt;
      }
    } while (0);
  }

  auto read_lock = config_handler_.GetReadLock();
  if (!read_lock) {
    LOGE("Fail to get read lock");
    *result = ShmError::READ_LOCK;
    return std::nullopt;
  }

  *result = index_mapper_.LoadAll();
  if (*result != ShmError::NONE) {
    LOGE("Failed to load index");
    return std::nullopt;
  }

  *result = key_mapper_.LoadAll();
  if (*result != ShmError::NONE) {
    LOGE("Failed to load key");
    return std::nullopt;
  }

  return read_lock;
}

template <typename T>
std::optional<typename ShmReader<T>::HandleCollection> ShmReader<T>::GetHandles(
    ShmError* result) {
  std::shared_lock<std::shared_mutex> s(lock_);
  auto lock = Load(result, s);
  if (!lock) return std::nullopt;

  return ReadHandles(result);
}

template <typename T>
std::optional<typename ShmReader<T>::HandleCollection>
ShmReader<T>::GetHandlesWithoutLock(ShmError* result) {
  std::shared_lock<std::shared_mutex> s(lock_);
  return ReadHandles(result);
}

template <typename T>
std::optional<typename T::OwnType> ShmReader<T>::GetHandle(const char* key,
                                                           ShmError* result) {
  std::shared_lock<std::shared_mutex> s(lock_);
  if (has_mapping_) {
    auto lock = Load(result, s);
    if (!lock) return std::nullopt;

    HandleMappingData* index_ptr = FindIndex(key, result);
    if (!index_ptr) {
      LOGD("Can't get index by key[%s]", key);
      return std::nullopt;
    }

    auto handle = ReadHandle(index_ptr->index, index_ptr->len);
    if (!handle) {
      LOGE("Failed to read app");
      *result = ShmError::SYSTEM;
      return std::nullopt;
    }

    *result = ShmError::NONE;
    return T::OwnType::FromView(*handle);
  } else {
    auto lock = LoadWithoutHandleMapping(result, s);
    if (!lock) return std::nullopt;

    HandleMappingData* index_ptr = FindIndex(key, result);
    if (!index_ptr) {
      LOGD("Can't get index by key[%s]", key);
      return std::nullopt;
    }

    ShmReadMapper handle_mapper(base_name_ + "_handle");
    *result = handle_mapper.InitWithoutMapping();
    if (*result != ShmError::NONE) {
      LOGE("Failed to init handle");
      return std::nullopt;
    }

    uint8_t* ptr = handle_mapper.CopyPartial(index_ptr->index, index_ptr->len);
    if (ptr == nullptr) {
      *result = ShmError::SYSTEM;
      return std::nullopt;
    }

    return typename T::OwnType(ptr, index_ptr->len);
  }
}

template <typename T>
std::optional<T> ShmReader<T>::GetHandleWithoutLock(const char* key,
                                                    ShmError* result) {
  std::shared_lock<std::shared_mutex> s(lock_);
  HandleMappingData* index_ptr = FindIndex(key, result);
  if (!index_ptr) {
    LOGD("Can't get index by key[%s]", key);
    return std::nullopt;
  }

  auto handle = ReadHandle(index_ptr->index, index_ptr->len);
  if (!handle) {
    LOGE("Failed to read app");
    *result = ShmError::SYSTEM;
    return std::nullopt;
  }

  *result = ShmError::NONE;
  return handle;
}

template <typename T>
std::optional<T> ShmReader<T>::GetHandleWithoutLock(uint32_t index,
                                                    uint32_t len,
                                                    ShmError* result) {
  std::shared_lock<std::shared_mutex> s(lock_);

  auto handle = ReadHandle(index, len);
  if (!handle) {
    LOGE("Failed to read app");
    *result = ShmError::SYSTEM;
    return std::nullopt;
  }

  *result = ShmError::NONE;
  return handle;
}

template <typename T>
std::optional<ShmLockGuard> ShmReader<T>::GetLock() {
  std::shared_lock<std::shared_mutex> s(lock_);
  ShmError result;
  auto lock = Load(&result, s);
  if (!lock) return std::nullopt;

  return lock;
}

template <typename T>
std::optional<typename ShmReader<T>::HandleCollection>
ShmReader<T>::ReadHandles(ShmError* result) {
  if (!result) {
    LOGE("Invalid parameter");
    return std::nullopt;
  }

  *result = ShmError::NONE;

  if (index_mapper_.GetMemSize() == 0) {
    LOGD("Empty Shm Data");
    return ShmReader<T>::HandleCollection({});
  }

  std::vector<T> handles;
  uint8_t* ptr = handle_mapper_.GetPtr();
  auto index_ptr = (HandleMappingData*)index_mapper_.GetPtr();
  auto end_ptr =
      (HandleMappingData*)(index_mapper_.GetPtr() + index_mapper_.GetMemSize());
  for (; index_ptr != end_ptr; index_ptr++) {
    T handle(ptr + index_ptr->index, index_ptr->len);
    handles.emplace_back(std::move(handle));
  }

  return ShmReader<T>::HandleCollection(std::move(handles));
}

template <typename T>
std::optional<T> ShmReader<T>::ReadHandle(uint32_t index, uint32_t len) {
  return T(handle_mapper_.GetPtr() + index, len);
}

template <typename T>
HandleMappingData* ShmReader<T>::FindIndex(const char* key, ShmError* result) {
  const char* key_ptr = reinterpret_cast<const char*>(key_mapper_.GetPtr());
  auto index_ptr = reinterpret_cast<HandleMappingData*>(index_mapper_.GetPtr());

  int l = 0;
  int r = index_mapper_.GetMemSize() / sizeof(HandleMappingData);
  HandleMappingData* result_ptr = nullptr;
  while (l < r) {
    int mid = (l + r) / 2;
    int cmp_result = strcmp(key, key_ptr + (index_ptr[mid].key_index));
    if (cmp_result == 0) {
      result_ptr = index_ptr + mid;
      break;
    } else if (cmp_result < 0) {
      r = mid;
    } else {
      l = mid + 1;
    }
  }

  *result = ShmError::NONE;
  if (result_ptr == nullptr) {
    *result = ShmError::NO_DATA;
  }
  return result_ptr;
}

template class ShmReader<PkgInfoHandleView>;
template class ShmReader<AppInfoHandleView>;

}  // namespace shared_memory
}  // namespace pkgmgr_common
