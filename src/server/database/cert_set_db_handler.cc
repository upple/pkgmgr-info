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

#include "cert_set_db_handler.hh"

#include <vector>

#include "db_handle_provider.hh"

#include "pkgmgrinfo_internal.h"

namespace pkgmgr_server {
namespace database {

CertSetDBHandler::CertSetDBHandler(uid_t uid, int pid, bool is_offline)
    : AbstractDBHandler(uid, pid), uid_(uid),
      is_offline_(is_offline), handle_(nullptr) {}

CertSetDBHandler::~CertSetDBHandler() {}

void CertSetDBHandler::SetCertHandle(pkgmgr_certinfo_x* cert_info) {
  handle_ = cert_info;
}

int CertSetDBHandler::Execute() {
  std::unique_lock<std::shared_timed_mutex> u(lock_);

  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_WRITE);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_CERTDB);

  if (!Connect())
    return PMINFO_R_ERROR;

  if (!is_offline_)
    DBHandleProvider::GetInst(uid_).SetMemoryMode(GetPID());
  sqlite3* conn = GetConnection().front().first;

  return certinfo_internal_set(conn, handle_->pkgid, handle_, uid_);
}

}  // namespace database
}  // namespace pkgmgr_server
