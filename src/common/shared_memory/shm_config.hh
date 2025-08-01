/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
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

#ifndef COMMON_SHM_CONFIG_HH_
#define COMMON_SHM_CONFIG_HH_

#include <pthread.h>
#include <stdint.h>
#include <sys/types.h>

#include <map>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>

namespace pkgmgr_common {
namespace shared_memory {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

enum class EXPORT_API ShmError {
  READ_LOCK,
  SHM_NOT_EXIST,
  SYSTEM,
  PERMISSION,
  NO_DATA,
  INVALID_FLAG,
  NONE,
};

enum class EXPORT_API ShmStatus {
  WRITING = 0,
  VALID = 1,
  INVALID = 2,
};

class EXPORT_API ShmMapper {
 public:
  ShmMapper(std::string shm_name);
  virtual ~ShmMapper();
  uint8_t* GetPtr() const;
  size_t GetMemSize() const;

 protected:
  struct ShmData {
    size_t mem_size;
    size_t version;
  };

  size_t GetMemSizeWithData(size_t mem_size);
  size_t GetPowerOfTwoSizeWithData(size_t mem_size);

  std::string shm_name_;
  int fd_;
  ShmData* mapping_ptr_;
};

class EXPORT_API ShmWriteMapper : public ShmMapper {
 public:
  ShmWriteMapper(std::string shm_name);
  ~ShmWriteMapper();

  ShmError Init(size_t mem_size);
  ShmError Resize(size_t mem_size);
  ShmError Clear();
  ShmError Regenerate();
  size_t GetVersion() const;

 private:
  size_t version_;
};

class EXPORT_API ShmReadMapper : public ShmMapper {
 public:
  ShmReadMapper(std::string shm_name);
  ~ShmReadMapper();

  ShmError LoadAll();
  ShmError Unload();
  ShmError InitWithoutMapping();
  uint8_t* CopyPartial(size_t offset, size_t size);

 private:
  ShmError Init();
  ShmError MappingShm(size_t mem_size, size_t version);

  size_t last_version_;
  size_t last_mem_size_;
  std::shared_mutex lock_;
};

class EXPORT_API ShmLockGuard {
 public:
  ShmLockGuard(pthread_rwlock_t* lock);
  ~ShmLockGuard();
  ShmLockGuard(const ShmLockGuard&) = delete;
  ShmLockGuard(ShmLockGuard&& guard) noexcept;
  ShmLockGuard& operator=(ShmLockGuard&& p) noexcept;

  void Unlock();

 private:
  pthread_rwlock_t* lock_;
};

class EXPORT_API ShmConfigHandler {
 public:
  ShmConfigHandler(std::string shm_name) :
      config_data_(nullptr), shm_name_(std::move(shm_name)) {}
  ~ShmConfigHandler();

  ShmError Create();
  ShmError Load();
  ShmError Clear();
  ShmError Unload();
  std::optional<ShmLockGuard> GetWriteLock();
  std::optional<ShmLockGuard> GetReadLock();
  ShmStatus GetShmStatus();
  ShmError SetShmStatus(ShmStatus shm_status);

 private:
  struct ConfigData {
    ShmStatus shm_status;
    pthread_rwlock_t lock;
  };

  ConfigData* config_data_;
  std::string shm_name_;
  std::shared_mutex lock_;
};

struct HandleMappingData {
  uint32_t key_index;
  uint32_t index;
  uint32_t len;
};

}  // namespace shared_memory
}  // namespace pkgmgr_common

#endif  // COMMON_SHM_CONFIG_HH_
