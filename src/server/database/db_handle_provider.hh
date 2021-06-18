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

#include <string>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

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
  std::vector<std::pair<std::string, uid_t>> GetParserDBPath(
      int pid, bool write);
  std::string GetCertDBPath(int pid, bool write);
  void SetMemoryMode(pid_t pid, bool flag);

 private:
  DBHandleProvider(uid_t uid);
  sqlite3* GetMemoryDBHandle(const std::string& filedb_path,
      const std::string& memorydb_path);

 private:
  static std::unordered_map<uid_t,
      std::unique_ptr<DBHandleProvider>> provider_;
  static bool is_memory_global_;
  static std::unique_ptr<sqlite3, decltype(sqlite3_close_v2)*>
      global_parser_memory_db_handle_;
  static std::unique_ptr<sqlite3, decltype(sqlite3_close_v2)*>
      cert_memory_db_handle_;
  static std::string global_parser_memory_db_path_;
  static std::string global_parser_file_db_path_;
  static std::string cert_memory_db_path_;
  static std::string cert_file_db_path_;
  static std::unordered_set<pid_t> pid_list_;
  static std::recursive_mutex lock_;

  uid_t uid_;
  bool is_memory_;
  std::unique_ptr<sqlite3,
      decltype(sqlite3_close_v2)*> parser_memory_db_handle_;
  std::string parser_memory_db_path_;
  std::string parser_file_db_path_;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // SERVER_DB_HANDLE_PROVIDER_HH_
