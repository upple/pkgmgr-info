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

static constexpr const char PKG_CONFIG[] = ".pkgmgr_pkg_config";
static constexpr const char PKG_HANDLE_SHM_NAME[] = ".pkgmgr_info_pkg_handle";
static constexpr const char PKG_INDEXS_SHM_NAME[] = ".pkgmgr_info_pkg_indexs";
static constexpr const char PKG_KEYS_SHM_NAME[] = ".pkgmgr_info_pkg_keys";
static constexpr const char APP_CONFIG[] = ".pkgmgr_app_config";
static constexpr const char APP_HANDLE_SHM_NAME[] = ".pkgmgr_info_app_handle";
static constexpr const char APP_INDEXS_SHM_NAME[] = ".pkgmgr_info_app_indexs";
static constexpr const char APP_KEYS_SHM_NAME[] = ".pkgmgr_info_app_keys";

static std::string GetName(const char* prefix, uid_t uid) {
  return std::string(prefix) + "_" + std::to_string(uid);
}

const char* ShmNameProvider::PkgConfig(uid_t uid) {
  uid = ConvertUID(uid);
  auto it = pkg_config_names_.find(uid);
  if (it != pkg_config_names_.end())
    return it->second.c_str();

  return pkg_config_names_.emplace(uid, GetName(PKG_CONFIG, uid))
      .first->second.c_str();
}

const char* ShmNameProvider::PkgHandle(uid_t uid) {
  uid = ConvertUID(uid);
  auto it = pkg_handle_names_.find(uid);
  if (it != pkg_handle_names_.end())
    return it->second.c_str();

  return pkg_handle_names_.emplace(uid, GetName(PKG_HANDLE_SHM_NAME, uid))
      .first->second.c_str();
}

const char* ShmNameProvider::PkgIndexs(uid_t uid) {
  uid = ConvertUID(uid);
  auto it = pkg_indexs_names_.find(uid);
  if (it != pkg_indexs_names_.end())
    return it->second.c_str();

  return pkg_indexs_names_.emplace(uid, GetName(PKG_INDEXS_SHM_NAME, uid))
      .first->second.c_str();
}

const char* ShmNameProvider::PkgKeys(uid_t uid) {
  uid = ConvertUID(uid);
  auto it = pkg_keys_names_.find(uid);
  if (it != pkg_keys_names_.end())
    return it->second.c_str();

  return pkg_keys_names_.emplace(uid, GetName(PKG_KEYS_SHM_NAME, uid))
      .first->second.c_str();
}

const char* ShmNameProvider::AppConfig(uid_t uid) {
  uid = ConvertUID(uid);
  auto it = app_config_names_.find(uid);
  if (it != app_config_names_.end())
    return it->second.c_str();

  return app_config_names_.emplace(uid, GetName(APP_CONFIG, uid))
      .first->second.c_str();
}

const char* ShmNameProvider::AppHandle(uid_t uid) {
  uid = ConvertUID(uid);
  auto it = app_handle_names_.find(uid);
  if (it != app_handle_names_.end())
    return it->second.c_str();

  return app_handle_names_.emplace(uid, GetName(APP_HANDLE_SHM_NAME, uid))
      .first->second.c_str();
}

const char* ShmNameProvider::AppIndexs(uid_t uid) {
  uid = ConvertUID(uid);
  auto it = app_indexs_names_.find(uid);
  if (it != app_indexs_names_.end())
    return it->second.c_str();

  return app_indexs_names_.emplace(uid, GetName(APP_INDEXS_SHM_NAME, uid))
      .first->second.c_str();
}

const char* ShmNameProvider::AppKeys(uid_t uid) {
  uid = ConvertUID(uid);
  auto it = app_keys_names_.find(uid);
  if (it != app_keys_names_.end())
    return it->second.c_str();

  return app_keys_names_.emplace(uid, GetName(APP_KEYS_SHM_NAME, uid))
      .first->second.c_str();
}

ShmMapper::ShmMapper(const char* shm_name)
    : shm_name_(shm_name), mem_size_(0), mem_ptr_(nullptr) {}

ShmMapper::~ShmMapper() {
  if (mem_ptr_)
    munmap(mem_ptr_, mem_size_);
}

uint8_t* ShmMapper::GetPtr() const {
  return mem_ptr_;
}

size_t ShmMapper::GetSize() const {
  return mem_size_;
}

ShmWriteMapper::ShmWriteMapper(const char* shm_name) :
    ShmMapper(shm_name), fd_(-1) {}

ShmWriteMapper::~ShmWriteMapper() {
  if (fd_ != -1)
    close(fd_);
  if (munmap(mem_ptr_, mem_size_) != 0)
    LOGE("Failed to munmap %s", shm_name_);
}

bool ShmWriteMapper::Init(size_t mem_size) {
  if(shm_unlink(shm_name_) != 0) {
    LOGD("failed to unlink(%s) %d", shm_name_, errno);
  } else {
    LOGD("success to unlink(%s)", shm_name_);
  }

  int fd = shm_open(shm_name_, O_CREAT|O_RDWR, 0664);
  if(fd == -1) {
    LOGE("failed to open(%s). errno(%d)", shm_name_, errno);
    return false;
  }

  if(ftruncate(fd, mem_size) != 0) {
    LOGE("failed to truncate (%d:%zu)", fd, mem_size);
    close(fd);
    return false;
  }

  uint8_t* mem_ptr = nullptr;
  if (mem_size != 0) {
    mem_ptr = (uint8_t*)mmap(NULL, mem_size, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
    if(mem_ptr == MAP_FAILED) {
      LOGE("failed to mmap(%s), size(%zu). errno(%d)", shm_name_, mem_size, errno);
      if(ftruncate(fd, 0) != 0)
        LOGE("failed to truncate (%d:0)", fd);

      shm_unlink(shm_name_);
      close(fd);
      return false;
    }
  }

  fd_ = fd;
  mem_size_ = mem_size;
  mem_ptr_ = mem_ptr;

  return true;
}

bool ShmWriteMapper::Resize(size_t mem_size) {
  LOGD("try resize %zu to %zu", mem_size_, mem_size);

  if (munmap(mem_ptr_, mem_size_) != 0) {
    LOGE("Failed to munmap %s", shm_name_);
    return false;
  }

  if (ftruncate(fd_, mem_size) != 0) {
    LOGE("failed to truncate (%d:%zu), %s", fd_, mem_size, shm_name_);
    return false;
  }

  uint8_t* mem_ptr = (uint8_t*)mmap(NULL, mem_size, PROT_READ|PROT_WRITE, MAP_SHARED, fd_, 0);
  if(mem_ptr == MAP_FAILED) {
    LOGE("failed to mmap(%s). errno(%d)", shm_name_, errno);
    if(ftruncate(fd_, 0) != 0)
      LOGE("failed to truncate (%d:0)", fd_);

    shm_unlink(shm_name_);
    close(fd_);
    fd_ = -1;
    return false;
  }

  mem_size_ = mem_size;
  mem_ptr_ = mem_ptr;

  return true;
}

ShmReadMapper::ShmReadMapper(const char* shm_name) :
    ShmMapper(shm_name), fd_(-1) {}

ShmReadMapper::~ShmReadMapper() {
  if (fd_ != -1)
    close(fd_);
  if (mem_ptr_ && munmap(mem_ptr_, mem_size_) != 0)
    LOGE("Failed to munmap %s", shm_name_);
}

bool ShmReadMapper::Init() {
  if(fd_ > 0) return true;

  int fd = shm_open(shm_name_, O_RDONLY, 0664);
  if(fd == -1) {
    LOGE("failed to open(%s). errno(%d)", shm_name_, errno);
    return false;
  }

  fd_ = fd;
  return true;
}

bool ShmReadMapper::LoadAll(size_t mem_size) {
  if(mem_ptr_){
    if (mem_size == mem_size_) {
      return true;
    } else {
      if (munmap(mem_ptr_, mem_size_) != 0) {
        LOGE("Failed to munmap %s", shm_name_);
        return false;
      }
      mem_ptr_ = nullptr;
      mem_size_ = 0;
    }
  }

  uint8_t* shm = (uint8_t*)mmap(NULL, mem_size, PROT_READ, MAP_SHARED, fd_, 0);
  if (shm == MAP_FAILED) {
    LOGE("failed to mmap(%s). errno(%d)", shm_name_, errno);
    close(fd_);
    fd_ = -1;
    mem_ptr_ = nullptr;
    mem_size_ = 0;
    return false;
  }

  mem_ptr_ = shm;
  mem_size_ = mem_size;

  return true;
}

uint8_t* ShmReadMapper::CopyPartial(size_t offset, size_t size) {
  uint8_t* ptr = reinterpret_cast<uint8_t*>(malloc(size));
  if (ptr == nullptr) {
    LOGE("Out of memory, len(%zu)", size);
    close(fd_);
    fd_ = -1;
    return nullptr;
  }

  if (mem_ptr_ && ((offset + size) < mem_size_)) {// case in-mmap, read mem
    memcpy(ptr, mem_ptr_, size);
  } else { // case out-mmap, read file
    if (lseek(fd_, offset, SEEK_SET) == -1) {
      LOGE("lseek fail fd(%d), index(%zd)", fd_, offset);
      close(fd_);
      fd_ = -1;
      return nullptr;
    }

    ssize_t read_num = read(fd_, ptr, size);
    LOGD("read_num: %zd, len: %zu", read_num, size);
    if (read_num == -1) {
      LOGE("Failed to read %zu bytes, read_num(%zd)", size, read_num);
      free(ptr);
      close(fd_);
      fd_ = -1;
      return nullptr;
    }
  }
  return ptr;
}

ShmConfigHandler::~ShmConfigHandler() {
  if (has_lock_) {
    Unlock();
  }

  if (config_data_)
    munmap(config_data_, sizeof(ConfigData));
}

bool ShmConfigHandler::Create() {
  if(shm_unlink(shm_name_) != 0) {
    LOGD("failed to unlink(%s) %d", shm_name_, errno);
  } else {
    LOGD("success to unlink(%s)", shm_name_);
  }

  int fd = shm_open(shm_name_, O_CREAT|O_RDWR, 0664);
  if(fd == -1) {
    LOGE("failed to open(%s). errno(%d)", shm_name_, errno);
    return false;
  }

  if (fchmod(fd, 0666) != 0) {
    LOGE("Failed to change permission to 0666, %d", errno);
    return false;
  }

  size_t len = sizeof(ConfigData);
  LOGD("config_data len : %zu", len);
  LOGD("pthread_rwlock_t len : %zu", sizeof(pthread_rwlock_t));
  if(ftruncate(fd, len) != 0) {
    LOGE("failed to truncate (%d:%zu)", fd, len);
    close(fd);
    return false;
  }

  config_data_ = (ConfigData*)mmap(NULL, len, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
  if(config_data_ == MAP_FAILED) {
    LOGE("failed to mmap(%s). errno(%d)", shm_name_, errno);
    if(ftruncate(fd, 0) != 0)
      LOGE("failed to truncate (%d:0)", fd);

    shm_unlink(shm_name_);
    close(fd);
    return false;
  }
  close(fd);

  pthread_rwlockattr_t attr;
  if (pthread_rwlockattr_init(&attr)) {
    LOGE("pthread_mutexattr_init fail");
    return false;
  }

  if (pthread_rwlockattr_setpshared(&attr, PTHREAD_PROCESS_SHARED)) {
    LOGE("pthread_mutexattr_setpshared fail");
    pthread_rwlockattr_destroy(&attr);
    return false;
  }

  if (pthread_rwlock_init(&config_data_->lock, &attr)) {
    LOGE("pthread_mutex_init fail");
    pthread_rwlockattr_destroy(&attr);
    return false;
  }

  if (pthread_rwlockattr_destroy(&attr)) {
    LOGE("pthread_rwlockattr_destroy fail");
    return false;
  }

  return true;
}

bool ShmConfigHandler::Load() {
  int fd = shm_open(shm_name_, O_RDWR, 0664);
  if(fd == -1) {
    LOGE("failed to open(%s). errno(%d)", shm_name_, errno);
    return false;
  }

  config_data_ = (ConfigData*)mmap(NULL, sizeof(ConfigData), PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
  if(config_data_ == MAP_FAILED) {
    LOGE("failed to mmap(%s). errno(%d)", shm_name_, errno);
    close(fd);
    return false;
  }
  close(fd);

  return true;
}

int ShmConfigHandler::GetWriteLock() {
  if (has_lock_) {
    LOGD("This object already has lock");
    return 0;
  }

  timespec timeout {
    .tv_sec = 5,
    .tv_nsec = 0,
  };

  LOGD("try get write lock");
  int ret = pthread_rwlock_timedwrlock(&config_data_->lock, &timeout);
  if (ret != 0) {
    LOGE("Failed to get write lock, %d", ret);
    return ret;
  }

  has_lock_ = true;
  return 0;
}

int ShmConfigHandler::GetReadLock() {
  if (has_lock_) {
    LOGD("This object already has lock");
    return 0;
  }

  LOGD("try get read lock");
  int ret = pthread_rwlock_tryrdlock(&config_data_->lock);
  if (ret != 0) {
    LOGE("Failed to get read lock, %d", ret);
    return ret;
  }

  has_lock_ = true;
  return 0;
}

int ShmConfigHandler::Unlock() {
  if (!has_lock_) {
    LOGD("This object doesn't have a lock");
    return 0;
  }
  LOGD("try unlock");
  int ret = pthread_rwlock_unlock(&config_data_->lock);
  if (ret != 0) {
    LOGE("Failed to unlock, %d", ret);
    return ret;
  }

  has_lock_ = false;
  return ret;
}

size_t ShmConfigHandler::GetMemSize() const {
  return config_data_->mem_size;
}

size_t ShmConfigHandler::GetIndexMemSize() const {
  return config_data_->index_mem_size;
}

size_t ShmConfigHandler::GetKeyMemSize() const {
  return config_data_->key_mem_size;
}

void ShmConfigHandler::SetMemSize(size_t mem_size) {
  config_data_->mem_size = mem_size;
}

void ShmConfigHandler::SetIndexMemSize(size_t index_mem_size) {
  config_data_->index_mem_size = index_mem_size;
}

void ShmConfigHandler::SetKeyMemSize(size_t key_mem_size) {
  config_data_->key_mem_size = key_mem_size;
}


}  // namespace shared_memory
}  // namespace pkgmgr_common
