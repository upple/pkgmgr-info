/*
 * Copyright (c) 2022 Samsung Electronics Co., Ltd All Rights Reserved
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

#ifndef SERVER_CACHE_HH_
#define SERVER_CACHE_HH_

#include <sys/types.h>

#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

#include <sqlite3.h>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_server {
namespace database {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API Cache {
 public:
  ~Cache() = default;
  static Cache& GetInst(uid_t uid);

  void ReleaseCache();
  bool IsCachePreparationNecessary();
  int UpdateCache(sqlite3* db, pid_t pid, uid_t uid, bool write,
                  const std::string& locale);
  std::vector<std::shared_ptr<package_x>> GetPackages(
      pid_t pid, bool write, pkgmgrinfo_filter_x* filter,
      const std::string& package);
  std::vector<std::shared_ptr<application_x>> GetApplications(
      pid_t pid, bool write, pkgmgrinfo_filter_x* filter,
      const std::string& app);
  void SetPrepared();
  void SetUnprepared();
  void SetPreparing();
  bool IsPrepared();

  std::unique_lock<std::shared_timed_mutex> GetWriterLock();
  void WriterUnLock();
  std::shared_lock<std::shared_timed_mutex> GetReaderLock();
  void ReaderUnLock();

  static void ReleaseAll();

 private:
  explicit Cache(uid_t uid);
  enum class EXPORT_API Status {
    UNPREPARED,
    PREPARING,
    PREPARED
  };

  void SetStatus(Status status);

  void AddPackage(std::string package, package_x* info);
  void AddApplication(std::string app, std::shared_ptr<application_x> info);

  std::mutex status_lock_;
  std::shared_timed_mutex lock_;
  uid_t uid_;
  Status status_;
  std::unordered_map<std::string, std::vector<std::shared_ptr<package_x>>>
      pkg_map_;
  std::unordered_map<std::string, std::vector<std::shared_ptr<application_x>>>
      app_map_;

  static std::unordered_map<uid_t, std::unique_ptr<Cache>> cache_map_;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // SERVER_CACHE_HH_
