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

#include "pkg_set_db_handler.hh"

#include <vector>

#include "cache_flag.hh"
#include "db_handle_provider.hh"
#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"

namespace pkgmgr_server {
namespace database {

PkgSetDBHandler::PkgSetDBHandler(uid_t uid, int pid, bool is_offline)
    : AbstractDBHandler(uid, pid), uid_(uid), is_offline_(is_offline) {}

PkgSetDBHandler::~PkgSetDBHandler() {}

void PkgSetDBHandler::SetPkgInfo(package_x* package) {
  package_ = package;
}

void PkgSetDBHandler::SetPkgID(std::string pkgid) {
  pkgid = std::move(pkgid);
}

void PkgSetDBHandler::SetWriteType(pkgmgr_common::PkgWriteType write_type) {
  write_type_ = write_type;
}

std::vector<std::vector<std::string>> PkgSetDBHandler::GetResult() {
  return std::move(result_);
}

int PkgSetDBHandler::Execute() {
  std::unique_lock<std::shared_mutex> u(lock_);
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_WRITE);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);

  if (!Connect())
    return PMINFO_R_ERROR;

  if (!is_offline_)
    DBHandleProvider::GetInst(uid_).SetMemoryMode(GetPID());

  std::vector<std::pair<sqlite3*, uid_t>> conn_list = GetConnection();
  sqlite3* conn = conn_list.front().first;
  int ret = 0;

  if (write_type_ == pkgmgr_common::PkgWriteType::Insert)
    ret = pkgmgr_parser_insert_pkg_info(conn, package_, uid_);
  else if (write_type_ == pkgmgr_common::PkgWriteType::Update)
    ret = pkgmgr_parser_update_pkg_info(conn, package_, uid_);
  else if (write_type_ == pkgmgr_common::PkgWriteType::Delete)
    ret = pkgmgr_parser_delete_pkg_info(conn, package_->package, uid_);
  else
    LOG(ERROR) << "Unknown db write type";

  if (is_offline_ || ret != PMINFO_R_OK)
    return ret;

  auto lock = CacheFlag::GetWriterLock();
  if (CacheFlag::GetStatus() == CacheFlag::Status::PREPARED)
    DBHandleProvider::GetInst(uid_)
        .RegisterPendingPackageInfo(package_, GetPID());

  return ret;
}

}  // namespace database
}  // namespace pkgmgr_server
