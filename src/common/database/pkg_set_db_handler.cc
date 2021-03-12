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

#include "db_handle_provider.hh"
#include "pkg_set_db_handler.hh"

#include <vector>

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"

namespace pkgmgr_common {
namespace database {

PkgSetDBHandler::PkgSetDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

PkgSetDBHandler::~PkgSetDBHandler() {}

void PkgSetDBHandler::SetPkgInfo(package_x* package) { package_ = package; }
void PkgSetDBHandler::SetPkgID(std::string pkgid) { pkgid = std::move(pkgid); }
void PkgSetDBHandler::SetWriteType(WriteType write_type) { write_type_ = write_type; }

std::vector<std::vector<std::string>>&& PkgSetDBHandler::GetResult() {
  return std::move(result_);
}

int PkgSetDBHandler::Execute() {
  SetOpType(OPERATION_TYPE_WRITE);
  SetDBType(DB_TYPE_FILE_PKGDB);
  //result_.clear();
  //result_.resize(1);

  if (!Connect()) {
    //result_[0].emplace_back("FAIL");
    return PMINFO_R_ERROR;
  }

  int ret = 0;

  DBHandleProvider::GetInst(uid_).SetMemoryMode(GetPID(), true);
  std::vector<std::pair<sqlite3*, uid_t>> conn_list = GetConnection();
  sqlite3* conn = conn_list.front().first;
  if (write_type_ == Insert) {
    ret = pkgmgr_parser_insert_pkg_info(conn, package_, uid_);
  } else if (write_type_ == Update) {
    ret = pkgmgr_parser_update_pkg_info(conn, package_, uid_);
  } else if (write_type_ == Delete) {
    ret = pkgmgr_parser_delete_pkg_info(conn, package_->package, uid_);
  } else {
    _LOGE("Unknown db write type");
  }

  if (ret != PM_PARSER_R_OK) {
    //result_[0].emplace_back("FAIL");
    return ret;
  }

  //result_[0].emplace_back("SUCCESS");

  return ret;
}

}  // namespace database
}  // namespace pkgmgr_common
