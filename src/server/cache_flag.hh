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

#ifndef CACHE_FLAG_HH_
#define CACHE_FLAG_HH_

#include <mutex>
#include <shared_mutex>

namespace pkgmgr_server {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CacheFlag {
 public:
  enum class EXPORT_API Status {
    UNPREPARED,
    PREPARING,
    PREPARED
  };

  static bool SetPreparing() {
    bool ret = false;
    std::unique_lock<std::mutex> u(status_lock_);
    if (status_ == Status::UNPREPARED) {
      status_ = Status::PREPARING;
      ret = true;
    }
    return ret;
  }

  static void SetStatus(Status status) {
    std::unique_lock<std::mutex> u(status_lock_);
    status_ = status;
  }

  static Status GetStatus() {
    std::unique_lock<std::mutex> u(status_lock_);
    return status_;
  }

  static std::unique_lock<std::shared_timed_mutex> GetWriterLock() {
    return std::unique_lock<std::shared_timed_mutex>(lock_);
  }

  static void WriterUnLock() {
    lock_.unlock();
  }

  static std::shared_lock<std::shared_timed_mutex> GetReaderLock() {
    return std::shared_lock<std::shared_timed_mutex>(lock_, std::defer_lock);
  }

  static void ReaderUnLock() {
    lock_.unlock_shared();
  }

 private:
  static inline Status status_;
  static inline std::mutex status_lock_;
  static inline std::shared_timed_mutex lock_;
};

}  // namespace pkgmgr_server

#endif  // CACHE_FLAG_HH_
