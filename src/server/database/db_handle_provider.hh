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
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <database.hpp>
#include "filter_checker_provider.hh"
#include "pkg_write_type.hh"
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
  static std::unordered_set<pid_t> CrashedWriteRequestPIDs();
  static bool IsWriter(pid_t pid);
  std::vector<std::pair<std::string, uid_t>> GetParserDBPath();
  std::string GetCertDBPath();
  int UpdateCache(const tizen_base::Database& db, pid_t pid, uid_t uid,
      bool write, const std::string& locale);
  std::vector<std::shared_ptr<package_x>> GetPackages(
      pid_t pid, pkgmgrinfo_filter_x* filter,
      const std::string& package);
  std::vector<std::shared_ptr<application_x>> GetApplications(
      pid_t pid, pkgmgrinfo_filter_x* filter,
      const std::string& app);
  void TrimCache();
  void RegisterPendingPackageInfo(const tizen_base::Database& db,
      package_x* info, pid_t pid, uid_t uid, const std::string& locale,
      pkgmgr_common::PkgWriteType write_type);
  void UpdatePendingPackageInfo(const tizen_base::Database& db,
      uid_t uid, const std::string& locale,
      const std::vector<std::string>& pkgids);
  void UpdateCrashedWriterPackageInfo(const tizen_base::Database& db,
      uid_t uid, const std::string& locale,
      const std::unordered_set<pid_t>& pids);
  bool UpdateCachePkg(const tizen_base::Database& db, uid_t uid,
      const std::string& pkgid, const std::string& locale);
  bool UpdateCacheApp(const tizen_base::Database& db, uid_t uid,
      const std::string& appid, const std::string& locale);
  bool UpdateCacheAppByPkgid(const tizen_base::Database& db, uid_t uid,
      const std::string& pkgid, const std::string& locale);

 private:
  explicit DBHandleProvider(uid_t uid);
  void ReleaseCache();
  void AddPackage(std::shared_ptr<package_x> info);
  void AddApplication(std::shared_ptr<application_x> info);
  void ErasePackage(const std::string& pkgid);
  void InsertWriterPID(pid_t pid);
  bool EraseWriterPID(pid_t pid);
  std::shared_ptr<package_x> GetPackageByApp(const char* appid);

 private:
  static std::unordered_map<uid_t,
        std::unique_ptr<DBHandleProvider>> provider_map_;
  static std::string global_parser_filedb_path_;
  static std::string cert_filedb_path_;
  static std::unordered_set<pid_t> writer_pid_list_;
  static std::shared_mutex pid_list_lock_;

  uid_t uid_;
  std::string user_parser_memdb_path_;
  std::string user_parser_filedb_path_;
  bool released_ = true;
  std::unordered_map<std::string, std::shared_ptr<package_x>> pkg_map_;
  std::unordered_map<std::string, std::shared_ptr<application_x>> app_map_;
  std::unordered_map<std::string, std::unordered_set<std::string>> pkg_app_map_;
  std::unordered_map<std::string, pid_t> pending_pkg_;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // SERVER_DB_HANDLE_PROVIDER_HH_
