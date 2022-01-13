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

#ifndef SERVER_CACHE_PROVIDER_HH_
#define SERVER_CACHE_PROVIDER_HH_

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

class EXPORT_API CacheProvider {
 public:
  enum class EXPORT_API CacheOpResult {

    PREPARED
  };

  CacheProvider(uid_t uid) : uid_(uid) {};
  bool IsCachePreparationNecessary();
  int UpdateCache(sqlite3* db, pid_t pid, uid_t uid,
      bool write, const std::string& locale);
  bool GetReadLock();
  bool IsPrepared();
  void ReleaseCache();
  static void ReleaseAll();
  void SetUnprepared();

  std::vector<std::shared_ptr<package_x>> GetPackages(
      pid_t pid, bool write, pkgmgrinfo_filter_x* filter,
      const std::string& package);
  std::vector<std::shared_ptr<application_x>> GetApplications(
      pid_t pid, bool write, pkgmgrinfo_filter_x* filter,
      const std::string& app);

 private:
  uid_t uid_;
  std::shared_lock<std::shared_timed_mutex> reader_lock_;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // SERVER_CACHE_PROVIDER_HH_
