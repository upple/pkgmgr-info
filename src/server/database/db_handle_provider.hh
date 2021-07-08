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

#ifndef SERVER_DB_HANDLE_PROVIDER_HH_
#define SERVER_DB_HANDLE_PROVIDER_HH_

#include <sqlite3.h>
#include <stdlib.h>
#include <sys/types.h>

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "filter_checker_provider.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"
#include "shared_object.hh"

namespace pkgmgr_server {
namespace database {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API DBHandleProvider {
 public:
  ~DBHandleProvider() = default;
  static DBHandleProvider& GetInst(uid_t uid);
  static bool IsCrashedWriteRequest();
  std::vector<std::pair<std::string, uid_t>> GetParserDBPath(int pid,
                                                             bool write);
  std::string GetCertDBPath(int pid, bool write);
  void SetMemoryMode(pid_t pid);
  void UnsetMemoryMode(pid_t pid);
  bool NeedUpdate(pid_t pid, bool write, const std::string& locale);
  int UpdateCache(sqlite3* db, pid_t pid, uid_t uid, bool write,
                  const std::string& locale);
  std::vector<std::shared_ptr<package_x>> GetPackages(
      pid_t pid, bool write, pkgmgrinfo_filter_x* filter,
      const std::string& package);
  std::vector<std::shared_ptr<application_x>> GetApplications(
      pid_t pid, bool write, pkgmgrinfo_filter_x* filter,
      const std::string& app);
  void TrimCache();

 private:
  explicit DBHandleProvider(uid_t uid);
  sqlite3* GetMemoryDBHandle(const std::string& filedb_path,
                             const std::string& memorydb_path);
  bool IsMemoryDBActive(pid_t pid, bool write);
  void ReleaseCache();
  void AddPackage(std::string package, package_x* info);
  void AddApplication(std::string app, application_x* info);

 private:
  static std::unordered_map<uid_t, std::unique_ptr<DBHandleProvider>> provider_;
  static bool is_memory_global_;
  static std::unique_ptr<sqlite3, decltype(sqlite3_close_v2)*>
      global_parser_memory_db_handle_;
  static std::unique_ptr<sqlite3, decltype(sqlite3_close_v2)*>
      cert_memory_db_handle_;
  static std::string global_parser_file_db_path_;
  static std::string cert_file_db_path_;
  static std::unordered_set<pid_t> pid_list_;
  static std::recursive_mutex lock_;

  uid_t uid_;
  bool is_memory_;
  std::unique_ptr<sqlite3, decltype(sqlite3_close_v2)*>
      parser_memory_db_handle_;
  std::string parser_memory_db_path_;
  std::string parser_file_db_path_;
  std::string locale_;
  bool released_ = true;
  std::unordered_map<std::string, std::vector<std::shared_ptr<package_x>>>
      pkg_map_;
  std::unordered_map<std::string, std::vector<std::shared_ptr<package_x>>>
      old_pkg_map_;
  std::unordered_map<std::string, std::vector<std::shared_ptr<application_x>>>
      app_map_;
  std::unordered_map<std::string, std::vector<std::shared_ptr<application_x>>>
      old_app_map_;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // SERVER_DB_HANDLE_PROVIDER_HH_
