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
#include <string>

namespace pkgmgr_common {
namespace shared_memory {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API ShmNameProvider {
 public:
  static const char* PkgConfig(uid_t uid);
  static const char* PkgHandle(uid_t uid);
  static const char* PkgIndexs(uid_t uid);
  static const char* PkgKeys(uid_t uid);
  static const char* AppConfig(uid_t uid);
  static const char* AppHandle(uid_t uid);
  static const char* AppIndexs(uid_t uid);
  static const char* AppKeys(uid_t uid);

 private:
  ShmNameProvider() = delete;
  static inline std::map<uid_t, std::string> pkg_config_names_;
  static inline std::map<uid_t, std::string> pkg_handle_names_;
  static inline std::map<uid_t, std::string> pkg_indexs_names_;
  static inline std::map<uid_t, std::string> pkg_keys_names_;
  static inline std::map<uid_t, std::string> app_config_names_;
  static inline std::map<uid_t, std::string> app_handle_names_;
  static inline std::map<uid_t, std::string> app_indexs_names_;
  static inline std::map<uid_t, std::string> app_keys_names_;
};

class EXPORT_API ShmMapper {
 public:
  ShmMapper(const char* shm_name);
  virtual ~ShmMapper();
  uint8_t* GetPtr() const;
  size_t GetSize() const;

 protected:
  const char* shm_name_;
  size_t mem_size_;
  uint8_t* mem_ptr_;
};

class EXPORT_API ShmWriteMapper : public ShmMapper {
 public:
  ShmWriteMapper(const char* shm_name);
  ~ShmWriteMapper();

  bool Init(size_t mem_size);
  bool Resize(size_t mem_size);

 private:
  int fd_;
};

class EXPORT_API ShmReadMapper : public ShmMapper {
 public:
  ShmReadMapper(const char* shm_name);
  ~ShmReadMapper();

  bool Init();
  bool LoadAll(size_t mem_size);
  uint8_t* CopyPartial(size_t offset, size_t size);

 private:
  int fd_;
};

class EXPORT_API ShmConfigHandler {
 public:
  ShmConfigHandler(const char* shm_name) :
      config_data_(nullptr), has_lock_(false), shm_name_(shm_name) {}
  ~ShmConfigHandler();

  bool Create();
  bool Load();
  int GetWriteLock();
  int GetReadLock();
  int Unlock();
  size_t GetMemSize() const;
  size_t GetIndexMemSize() const;
  size_t GetKeyMemSize() const;
  void SetMemSize(size_t app_mem_size);
  void SetIndexMemSize(size_t app_index_mem_size);
  void SetKeyMemSize(size_t pkg_mem_size);

 private:
  struct ConfigData {
    pthread_rwlock_t lock;
    size_t mem_size;
    size_t index_mem_size;
    size_t key_mem_size;
  };

  ConfigData* config_data_;
  bool has_lock_;
  const char* shm_name_;
};

struct HandleMappingData {
  uint32_t key_index;
  uint32_t index;
  uint32_t len;
};

}  // namespace shared_memory
}  // namespace pkgmgr_common

#endif  // COMMON_SHM_CONFIG_HH_
