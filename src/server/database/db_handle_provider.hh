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
#include "pkg_write_type.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"
#include "shared_object.hh"
#include "shm_writer.hh"

namespace pkgmgr_server {
namespace database {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API DBHandleProvider {
 public:
  ~DBHandleProvider() = default;
  static DBHandleProvider& GetInst(uid_t uid);
  std::vector<std::pair<std::string, uid_t>> GetParserDBPath();
  std::string GetCertDBPath();

 private:
  explicit DBHandleProvider(uid_t uid);

 private:
  static std::unordered_map<uid_t,
        std::unique_ptr<DBHandleProvider>> provider_map_;
  static std::string global_parser_filedb_path_;
  static std::string cert_filedb_path_;

  uid_t uid_;
  std::string user_parser_filedb_path_;
  bool released_ = true;
  std::unordered_map<std::string, pid_t> pending_pkg_;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // SERVER_DB_HANDLE_PROVIDER_HH_
