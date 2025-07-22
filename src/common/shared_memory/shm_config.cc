/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "shm_config.hh"

#include <sys/types.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <tzplatform_config.h>

#include "utils/logging.hh"

#include "pkgmgrinfo_storage_status.h"

#include <fstream>

#undef LOG_TAG
#define LOG_TAG "PKGMGR_INFO"

namespace pkgmgr_common {
namespace shared_memory {

ShmMapper::ShmMapper(std::string shm_name)
    : shm_name_(std::move(shm_name)), fd_(-1), mapping_ptr_(nullptr) {}

ShmMapper::~ShmMapper() {
  if (mapping_ptr_) {
    size_t target_size = GetPowerOfTwoSizeWithData(mapping_ptr_->mem_size);
    LOGD("try to munmap (%p, %zu)", mapping_ptr_, target_size);
    if (munmap(mapping_ptr_, target_size) != 0)
      LOGE("Failed to munmap %s", shm_name_.c_str());
  }

  if (fd_ != -1) {
    LOGW("close fd(%d)", fd_);
    close(fd_);
  }
}

uint8_t* ShmMapper::GetPtr() const {
  if (!mapping_ptr_)
    return nullptr;

  if (mapping_ptr_->mem_size == 0)
    return nullptr;

  return (uint8_t*)(mapping_ptr_ + 1);
}

size_t ShmMapper::GetMemSize() const {
  if (!mapping_ptr_)
    return 0;

  return mapping_ptr_->mem_size;
}

size_t ShmMapper::GetMemSizeWithData(size_t mem_size) {
  return mem_size + sizeof(ShmData);
}

size_t ShmMapper::GetPowerOfTwoSizeWithData(size_t mem_size) {
  mem_size += sizeof(ShmData);
  size_t result = 1;
  for (size_t i = 0; i < sizeof(mem_size) * 8 - 1; ++i) {
    if (result >= mem_size)
      break;

    result <<= 1;
  }

  return result;
}

ShmWriteMapper::ShmWriteMapper(std::string shm_name) :
    ShmMapper(std::move(shm_name)), version_(1) {}

ShmWriteMapper::~ShmWriteMapper() {}

ShmError ShmWriteMapper::Init(size_t mem_size) {
  LOGD("shm_unlink (%s)", shm_name_.c_str());
  if (shm_unlink(shm_name_.c_str()) != 0)
    LOGD("failed to unlink(%s) %d", shm_name_.c_str(), errno);

  int fd = shm_open(shm_name_.c_str(), O_CREAT|O_RDWR, 0664);
  if (fd == -1) {
    LOGE("failed to open(%s). errno(%d)", shm_name_.c_str(), errno);
    return ShmError::SYSTEM;
  }
  LOGD("shm_open success fd(%d)", fd);

  size_t target_size = GetPowerOfTwoSizeWithData(mem_size);
  if (ftruncate(fd, target_size) != 0) {
    LOGE("failed to ftruncate (%zu), close fd(%d)", target_size, fd);
    close(fd);
    return ShmError::SYSTEM;
  }
  LOGD("ftruncate success fd(%d), size(%zu), name(%s)",
      fd, target_size, shm_name_.c_str());

  uint8_t* mem_ptr =
      (uint8_t*)mmap(NULL, target_size, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
  if(mem_ptr == MAP_FAILED) {
    LOGE("failed to mmap(%s), size(%zu). errno(%d)", shm_name_.c_str(), target_size, errno);
    if(ftruncate(fd, 0) != 0)
      LOGE("failed to truncate (%d:0)", fd);

    LOGD("shm_unlink (%s)", shm_name_.c_str());
    shm_unlink(shm_name_.c_str());
    LOGW("close fd(%d)", fd);
    close(fd);
    return ShmError::SYSTEM;
  }
  LOGD("mmap success (%p, %zu)", mem_ptr, target_size);

  fd_ = fd;
  mapping_ptr_ = (ShmData*)mem_ptr;
  mapping_ptr_->mem_size = mem_size;
  mapping_ptr_->version = version_++;

  LOGD("[%s], memsize : %zu, version : %zu", shm_name_.c_str(), mapping_ptr_->mem_size, mapping_ptr_->version);

  return ShmError::NONE;
}

ShmError ShmWriteMapper::Resize(size_t mem_size) {
  if (!mapping_ptr_) {
    LOGE("Invalid operation");
    return ShmError::SYSTEM;
  }

  size_t origin_size = GetPowerOfTwoSizeWithData(mapping_ptr_->mem_size);
  size_t new_size = GetPowerOfTwoSizeWithData(mem_size);

  if (origin_size == new_size) {
    mapping_ptr_->mem_size = mem_size;
    return ShmError::NONE;
  }

  LOGD("try resize %zu(%zu) to %zu(%zu)",
      mapping_ptr_->mem_size, origin_size,
      mem_size, new_size);

  LOGD("try to munmap (%p, %zu)", mapping_ptr_, origin_size);
  if (munmap(mapping_ptr_, origin_size) != 0) {
    LOGE("Failed to munmap %s", shm_name_.c_str());
    return ShmError::SYSTEM;
  }

  if (ftruncate(fd_, new_size) != 0) {
    LOGE("failed to truncate (%d:%zu), %s", fd_, new_size, shm_name_.c_str());
    return ShmError::SYSTEM;
  }
  LOGD("ftruncate success fd(%d), size(%zu), name(%s)",
      fd_, new_size, shm_name_.c_str());

  uint8_t* mem_ptr = (uint8_t*)mmap(NULL, new_size, PROT_READ|PROT_WRITE, MAP_SHARED, fd_, 0);
  if(mem_ptr == MAP_FAILED) {
    LOGE("failed to mmap(%s). errno(%d)", shm_name_.c_str(), errno);
    if(ftruncate(fd_, 0) != 0)
      LOGE("failed to truncate (%d:0)", fd_);

    LOGD("shm_unlink (%s)", shm_name_.c_str());
    shm_unlink(shm_name_.c_str());
    LOGW("close fd(%d)", fd_);
    close(fd_);
    fd_ = -1;
    mapping_ptr_ = nullptr;
    version_ = 0;
    return ShmError::SYSTEM;
  }
  LOGD("mmap success (%p, %zu)", mem_ptr, new_size);

  mapping_ptr_ = (ShmData*)mem_ptr;
  mapping_ptr_->mem_size = mem_size;
  mapping_ptr_->version = version_++;

  return ShmError::NONE;
}

ShmError ShmWriteMapper::Clear() {
  version_ = 1;

  if (fd_ != -1) {
    LOGW("close shm(%s), fd(%d)", shm_name_.c_str(), fd_);
    close(fd_);
    fd_ = -1;
  }

  if (mapping_ptr_) {
    size_t target_size = GetPowerOfTwoSizeWithData(mapping_ptr_->mem_size);
    LOGD("try to munmap (%p, %zu)", mapping_ptr_, target_size);
    if (munmap(mapping_ptr_, target_size) != 0) {
      LOGE("Failed to munmap %s", shm_name_.c_str());
      return ShmError::SYSTEM;
    }

    mapping_ptr_ = nullptr;
  }

  return ShmError::NONE;
}

ShmError ShmWriteMapper::Regenerate() {
  LOGD("shm_unlink (%s)", shm_name_.c_str());
  if (shm_unlink(shm_name_.c_str()) != 0) {
    LOGD("failed to unlink(%s) %d", shm_name_.c_str(), errno);
    return ShmError::SYSTEM;
  }

  size_t new_size = GetMemSize();
  size_t new_capacity = GetPowerOfTwoSizeWithData(new_size);
  int new_fd = shm_open(shm_name_.c_str(), O_CREAT | O_RDWR, 0664);

  if (new_fd == -1) {
    LOGE("failed to open(%s). errno(%d)", shm_name_.c_str(), errno);
    return ShmError::SYSTEM;
  }
  LOGD("shm_open success fd(%d)", new_fd);

  if (ftruncate(new_fd, new_capacity) != 0) {
    LOGE("failed to ftruncate (%zu), close fd(%d)", new_capacity, new_fd);
    close(new_fd);
    return ShmError::SYSTEM;
  }
  LOGD("ftruncate success fd(%d), size(%zu), name(%s)",
      new_fd, new_capacity, shm_name_.c_str());

  uint8_t* new_mem_ptr = (uint8_t*)mmap(NULL, new_capacity,
      PROT_READ | PROT_WRITE, MAP_SHARED, new_fd, 0);
  if (new_mem_ptr == MAP_FAILED) {
    LOGE("failed to mmap(%s), size(%zu). errno(%d)",
        shm_name_.c_str(), new_capacity, errno);

    if (ftruncate(new_fd, 0) != 0)
      LOGE("failed to truncate (%d:0)", new_fd);

    LOGD("shm_unlink (%s)", shm_name_.c_str());
    shm_unlink(shm_name_.c_str());

    LOGW("close fd(%d)", new_fd);
    close(new_fd);
    return ShmError::SYSTEM;
  }
  LOGD("mmap success fd(%d), size(%zu), name(%s)",
      new_fd, new_capacity, shm_name_.c_str());

  if (fd_)
    close(fd_);
  fd_ = new_fd;

  if (mapping_ptr_) {
    LOGD("copy data for new %s. size(%zu)", shm_name_.c_str(), new_size);
    memcpy(new_mem_ptr, mapping_ptr_, new_size);

    LOGD("try to munmap (%p, %zu)", mapping_ptr_, new_capacity);
    if (munmap(mapping_ptr_, new_capacity) != 0) {
      LOGE("Failed to munmap %s", shm_name_.c_str());
      return ShmError::SYSTEM;
    }
  }
  mapping_ptr_ = (ShmData*)new_mem_ptr;

  mapping_ptr_->mem_size = new_size;
  mapping_ptr_->version = (mapping_ptr_->version) + 1;
  return ShmError::NONE;
}

size_t ShmWriteMapper::GetVersion() const {
  return version_;
}

ShmReadMapper::ShmReadMapper(std::string shm_name) :
    ShmMapper(std::move(shm_name)), last_version_(0), last_mem_size_(0) {}

ShmReadMapper::~ShmReadMapper() {}

ShmError ShmReadMapper::Init() {
  if(fd_ > 0) return ShmError::NONE;

  fd_ = shm_open(shm_name_.c_str(), O_RDONLY, 0664);
  if (fd_ == -1) {
    LOGE("failed to open(%s). errno(%d)", shm_name_.c_str(), errno);
    fd_ = -1;
    return (errno == ENOENT) ? ShmError::SHM_NOT_EXIST : ShmError::SYSTEM;
  }
  LOGD("shm_open success fd(%d)", fd_);

  ShmData data;
  ssize_t bytes_read = read(fd_, &data, sizeof(data));
  if (bytes_read == -1) {
    LOGE("failed to read shm data, error(%d)", errno);
    return ShmError::SYSTEM;
  }

  if (MappingShm(data.mem_size, data.version) != ShmError::NONE) {
    LOGE("failed to load shared memroy, close fd(%d)", fd_);
    close(fd_);
    fd_ = -1;
    return ShmError::SYSTEM;
  }

  return ShmError::NONE;
}

ShmError ShmReadMapper::MappingShm(size_t mem_size, size_t version) {
  if (mapping_ptr_) {
    size_t mapping_size = GetPowerOfTwoSizeWithData(last_mem_size_);
    LOGD("try to munmap (%p, %zu)", mapping_ptr_, mapping_size);
    if (munmap(mapping_ptr_, mapping_size) != 0) {
      LOGE("Failed to munmap %s", shm_name_.c_str());
      mapping_ptr_ = nullptr;
      return ShmError::SYSTEM;
    }
  }

  size_t target_size = GetPowerOfTwoSizeWithData(mem_size);
  uint8_t* shm = (uint8_t*)mmap(NULL, target_size, PROT_READ, MAP_SHARED, fd_, 0);
  if (shm == MAP_FAILED) {
    LOGE("failed to mmap(%s). fd(%d), errno(%d)", shm_name_.c_str(), fd_, errno);
    mapping_ptr_ = nullptr;
    return ShmError::SYSTEM;
  }
  LOGD("mmap (%p, %zu) success", shm, target_size);

  mapping_ptr_ = (ShmData*)shm;
  last_version_ = mapping_ptr_->version;
  last_mem_size_ = mapping_ptr_->mem_size;

  return ShmError::NONE;
}

ShmError ShmReadMapper::LoadAll() {
  std::shared_lock<std::shared_mutex> s(lock_);
  if (fd_ == -1) {
    s.unlock();
    std::unique_lock<std::shared_mutex> u(lock_);

    if (fd_ != -1)
      return ShmError::NONE;

    return Init();
  }

  if (mapping_ptr_) {
    if (last_version_ == mapping_ptr_->version)
      return ShmError::NONE;

    LOGD("last_version_ : %zu, new_version : %zu",
        last_version_, mapping_ptr_->version);
    s.unlock();
    std::unique_lock<std::shared_mutex> u(lock_);
    if (last_version_ == mapping_ptr_->version)
      return ShmError::NONE;

    return MappingShm(mapping_ptr_->mem_size, mapping_ptr_->version);
  } else {
    s.unlock();
    std::unique_lock<std::shared_mutex> u(lock_);
    if (mapping_ptr_)
      return ShmError::NONE;

    return Init();
  }
}

ShmError ShmReadMapper::Reload() {
  std::unique_lock<std::shared_mutex> u(lock_);
  size_t mapping_size = GetPowerOfTwoSizeWithData(last_mem_size_);

  if (mapping_ptr_) {
    LOGD("try to munmap (%p, %zu)", mapping_ptr_, mapping_size);
    if (munmap(mapping_ptr_, mapping_size) != 0)
      LOGE("Failed to munmap %s", shm_name_.c_str());
  }
  mapping_ptr_ = nullptr;
  fd_ = -1;

  return Init();
}

ShmError ShmReadMapper::Unload() {
  std::unique_lock<std::shared_mutex> u(lock_);
  if (!mapping_ptr_ && fd_ == -1)
    return ShmError::NONE;

  ShmError result = ShmError::NONE;
  if (mapping_ptr_) {
    size_t mapping_size = GetPowerOfTwoSizeWithData(last_mem_size_);
    LOGD("try to munmap (%p, %zu)", mapping_ptr_, mapping_size);
    if (munmap(mapping_ptr_, mapping_size) != 0) {
      LOGE("Failed to munmap %s", shm_name_.c_str());
      result = ShmError::SYSTEM;
    }

    mapping_ptr_ = nullptr;
  }

  if (fd_) {
    LOGW("close fd(%d)", fd_);
    close(fd_);
    fd_ = -1;
  }

  return result;
}

ShmLockGuard::ShmLockGuard(pthread_rwlock_t* lock) : lock_(lock) {}

ShmLockGuard::~ShmLockGuard() {
  if (!lock_)
    return;

  Unlock();
}

ShmLockGuard::ShmLockGuard(ShmLockGuard&& guard) noexcept {
  lock_ = guard.lock_;
  guard.lock_ = nullptr;
}

ShmLockGuard& ShmLockGuard::operator=(ShmLockGuard&& guard) noexcept {
  if (this != &guard) {
    lock_ = guard.lock_;
    guard.lock_ = nullptr;
  }
  return *this;
}

void ShmLockGuard::Unlock() {
  if (!lock_)
    return;

  int ret = pthread_rwlock_unlock(lock_);
  if (ret != 0) {
    LOGE("Failed to unlock, %d (%p)", ret, lock_);
    return;
  }

  lock_ = nullptr;
}

ShmConfigHandler::~ShmConfigHandler() {
  if (config_data_) {
    LOGD("try to munmap (%p, %zu)", config_data_, sizeof(ConfigData));
    if (munmap(config_data_, sizeof(ConfigData)) != 0) {
      LOGE("Failed to munmap %s", shm_name_.c_str());
      return;
    }
  }
}

ShmError ShmConfigHandler::Create() {
  std::unique_lock<std::shared_mutex> u(lock_);
  LOGD("shm_unlink (%s)", shm_name_.c_str());
  if (shm_unlink(shm_name_.c_str()) != 0)
    LOGD("failed to unlink(%s) %d", shm_name_.c_str(), errno);

  int fd = shm_open(shm_name_.c_str(), O_CREAT|O_RDWR, 0664);
  if(fd == -1) {
    LOGE("failed to open(%s). errno(%d)", shm_name_.c_str(), errno);
    return ShmError::SYSTEM;
  }
  LOGD("shm_open success fd(%d)", fd);

  if (fchmod(fd, 0666) != 0) {
    LOGE("Failed to change permission to 0666, %d", errno);
    return ShmError::SYSTEM;
  }

  size_t len = sizeof(ConfigData);
  if(ftruncate(fd, len) != 0) {
    LOGE("failed to truncate (%d:%zu), close fd(%d)", fd, len, fd);
    close(fd);
    return ShmError::SYSTEM;
  }
  LOGD("ftruncate success fd(%d), size(%zu), name(%s)",
      fd, len, shm_name_.c_str());

  config_data_ = (ConfigData*)mmap(NULL, len, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
  if(config_data_ == MAP_FAILED) {
    LOGE("failed to mmap(%s). errno(%d)", shm_name_.c_str(), errno);
    if(ftruncate(fd, 0) != 0)
      LOGE("failed to truncate (%d:0)", fd);

    LOGD("shm_unlink (%s)", shm_name_.c_str());
    shm_unlink(shm_name_.c_str());
    LOGW("close fd(%d)", fd);
    close(fd);
    return ShmError::SYSTEM;
  }
  LOGD("mmap success (%p, %zu)", config_data_, len);
  LOGW("close fd(%d)", fd);
  close(fd);

  pthread_rwlockattr_t attr;
  if (pthread_rwlockattr_init(&attr)) {
    LOGE("pthread_mutexattr_init fail");
    return ShmError::SYSTEM;
  }

  if (pthread_rwlockattr_setpshared(&attr, PTHREAD_PROCESS_SHARED)) {
    LOGE("pthread_mutexattr_setpshared fail");
    pthread_rwlockattr_destroy(&attr);
    return ShmError::SYSTEM;
  }

  if (pthread_rwlock_init(&config_data_->lock, &attr)) {
    LOGE("pthread_mutex_init fail");
    pthread_rwlockattr_destroy(&attr);
    return ShmError::SYSTEM;
  }

  if (pthread_rwlockattr_destroy(&attr)) {
    LOGE("pthread_rwlockattr_destroy fail");
    return ShmError::SYSTEM;
  }

  return ShmError::NONE;
}

ShmError ShmConfigHandler::Load() {
  {
    std::shared_lock<std::shared_mutex> s(lock_);
    if (config_data_ != nullptr)
      return ShmError::NONE;
  }

  std::unique_lock<std::shared_mutex> u(lock_);
  if (config_data_ != nullptr)
    return ShmError::NONE;

  int fd = shm_open(shm_name_.c_str(), O_RDWR, 0664);
  if (fd == -1) {
    LOGE("failed to open(%s). errno(%d)", shm_name_.c_str(), errno);
    return (errno == ENOENT) ? ShmError::SHM_NOT_EXIST : ShmError::SYSTEM;
  }

  struct stat shm_info;
  if (fstat(fd, &shm_info) < 0) {
    LOGE("failed to fstat(%s). errno(%d)", shm_name_.c_str(), errno);
    close(fd);
    return ShmError::SYSTEM;
  }

  if (shm_info.st_size == 0) {
    LOGE("Not yet initalized(%s)", shm_name_.c_str());
    close(fd);
    return ShmError::SHM_NOT_EXIST;
  }

  LOGD("shm_open success fd(%d)", fd);

  ConfigData* map_ptr = (ConfigData*)mmap(NULL, sizeof(ConfigData), PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
  if (map_ptr == MAP_FAILED) {
    LOGE("failed to mmap(%s). errno(%d), close fd(%d)", shm_name_.c_str(), errno, fd);
    close(fd);
    return ShmError::SYSTEM;
  }
  LOGD("mmap success (%p, %zu)", map_ptr, sizeof(ConfigData));
  LOGW("close fd(%d)", fd);
  close(fd);

  config_data_ = map_ptr;

  return ShmError::NONE;
}

ShmError ShmConfigHandler::Clear() {
  std::unique_lock<std::shared_mutex> u(lock_);

  if (!config_data_)
    return ShmError::NONE;

  LOGD("try to munmap (%p, %zu)", config_data_, sizeof(ConfigData));
  if (munmap(config_data_, sizeof(ConfigData)) != 0) {
    LOGE("Failed to munmap %s", shm_name_.c_str());
    return ShmError::SYSTEM;
  }

  LOGD("shm_unlink (%s)", shm_name_.c_str());
  if (shm_unlink(shm_name_.c_str()) != 0) {
    LOGE("Failed to unlink(%s) %d", shm_name_.c_str(), errno);
    return ShmError::SYSTEM;
  }

  config_data_ = nullptr;

  return ShmError::NONE;
}

ShmError ShmConfigHandler::Reload() {
  std::unique_lock<std::shared_mutex> u(lock_);

  if (config_data_) {
    LOGD("try to munmap (%p, %zu)", config_data_, sizeof(ConfigData));
    if (munmap(config_data_, sizeof(ConfigData)) != 0)
      LOGE("Failed to munmap %s", shm_name_.c_str());
  }

  config_data_ = nullptr;

  int fd = shm_open(shm_name_.c_str(), O_RDWR, 0664);
  if(fd == -1) {
    LOGE("failed to open(%s). errno(%d)", shm_name_.c_str(), errno);
    return (errno == ENOENT) ? ShmError::SHM_NOT_EXIST : ShmError::SYSTEM;
  }
  LOGD("shm_open success fd(%d)", fd);

  ConfigData* map_ptr = (ConfigData*)mmap(NULL, sizeof(ConfigData), PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
  if(map_ptr == MAP_FAILED) {
    LOGE("failed to mmap(%s). errno(%d), close fd(%d)", shm_name_.c_str(), errno, fd);
    close(fd);
    return ShmError::SYSTEM;
  }
  LOGD("mmap success (%p, %zu)", map_ptr, sizeof(ConfigData));
  LOGW("close fd(%d)", fd);
  close(fd);

  config_data_ = map_ptr;

  return ShmError::NONE;
}

ShmError ShmConfigHandler::Unload() {
  std::unique_lock<std::shared_mutex> u(lock_);
  if (!config_data_)
    return ShmError::NONE;

  LOGD("try to munmap (%p, %zu)", config_data_, sizeof(ConfigData));
  if (munmap(config_data_, sizeof(ConfigData)) != 0)
    LOGE("Failed to munmap %s", shm_name_.c_str());

  config_data_ = nullptr;

  return ShmError::NONE;
}

std::optional<ShmLockGuard> ShmConfigHandler::GetWriteLock() {
  std::shared_lock<std::shared_mutex> s(lock_);
  if (!config_data_) {
    LOGE("config_data_ is null");
    return std::nullopt;
  }

  timespec timeout;
  clock_gettime(CLOCK_REALTIME, &timeout);
  timeout.tv_sec += 5;

  int ret = pthread_rwlock_timedwrlock(&config_data_->lock, &timeout);
  if (ret != 0) {
    LOGE("Failed to get write lock, %d (%p)", ret, &config_data_->lock);
    return std::nullopt;
  }
  LOGD("sucess to get write lock of (%s), (%p)",
      shm_name_.c_str(), &config_data_->lock);

  return ShmLockGuard(&config_data_->lock);
}

std::optional<ShmLockGuard> ShmConfigHandler::GetReadLock() {
  std::shared_lock<std::shared_mutex> s(lock_);
  if (!config_data_) {
    LOGE("config_data_ is null");
    return std::nullopt;
  }

  int ret = pthread_rwlock_tryrdlock(&config_data_->lock);
  if (ret != 0) {
    LOGW("Failed to get read lock, %d (%p)", ret, &config_data_->lock);
    return std::nullopt;
  }

  return ShmLockGuard(&config_data_->lock);
}

ShmStatus ShmConfigHandler::GetShmStatus() {
  std::shared_lock<std::shared_mutex> s(lock_);
  if (config_data_ == nullptr)
    return ShmStatus::INVALID;

  return config_data_->shm_status;;
}

ShmError ShmConfigHandler::SetShmStatus(ShmStatus shm_status) {
  std::unique_lock<std::shared_mutex> u(lock_);

  if (!config_data_)
    return ShmError::SYSTEM;

  config_data_->shm_status = shm_status;

  return ShmError::NONE;
}


}  // namespace shared_memory
}  // namespace pkgmgr_common
