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

#include "create_db_handler.hh"

#include <vector>

#include "db_handle_provider.hh"
#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"

#ifndef OWNER_ROOT
#define OWNER_ROOT 0
#endif
#ifndef GLOBAL_USER
#define GLOBAL_USER tzplatform_getuid(TZ_SYS_GLOBALAPP_USER)
#endif

namespace pkgmgr_server {
namespace database {

CreateDBHandler::CreateDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid) {}

CreateDBHandler::~CreateDBHandler() {}

std::vector<std::vector<std::string>> CreateDBHandler::GetResult() {
  return std::move(result_);
}

int CreateDBHandler::Execute() {
  std::unique_lock<std::shared_timed_mutex> u(lock_);

  if (CreateParserDB() < 0) {
    LOG(ERROR) << "Failed to create parser db for uid : " << GetUID();
    return PMINFO_R_ERROR;
  }

  if (CreateCertDB() < 0) {
    LOG(ERROR) << "Failed to create cert db";
    return PMINFO_R_ERROR;
  }

  return PMINFO_R_OK;
}

int CreateDBHandler::CreateParserDB() {
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);
  ClearDBHandle();

  if (!Connect())
    return PMINFO_R_ERROR;

  std::vector<std::pair<sqlite3*, uid_t>> conn_list = GetConnection();
  sqlite3* conn = conn_list.front().first;
  uid_t uid = conn_list.front().second;

  return pkgmgr_parser_internal_initialize_db(conn, uid);
}

int CreateDBHandler::CreateCertDB() {
  if (GetUID() != GLOBAL_USER && GetUID() != OWNER_ROOT)
    return PMINFO_R_OK;

  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_CERTDB);
  ClearDBHandle();

  if (!Connect())
    return PMINFO_R_ERROR;

  std::vector<std::pair<sqlite3*, uid_t>> conn_list = GetConnection();
  sqlite3* conn = conn_list.front().first;
  uid_t uid = conn_list.front().second;

  return pkgmgr_parser_internal_initialize_db(conn, uid);
}

}  // namespace database
}  // namespace pkgmgr_server
