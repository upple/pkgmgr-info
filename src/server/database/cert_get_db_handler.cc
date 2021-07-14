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

#include "cert_get_db_handler.hh"

#include <shared_mutex>
#include <vector>

#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"

namespace pkgmgr_server {
namespace database {

CertGetDBHandler::CertGetDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid), handle_(nullptr) {}

CertGetDBHandler::~CertGetDBHandler() {}

pkgmgr_certinfo_x* CertGetDBHandler::GetCertHandle() {
  return handle_;
}

void CertGetDBHandler::SetPkgID(std::string pkgid) {
  pkgid_ = std::move(pkgid);
}

int CertGetDBHandler::Execute() {
  std::shared_lock<std::shared_timed_mutex> s(lock_);

  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_CERTDB);

  if (!Connect()) {
    LOG(ERROR) << "Failed to connect database";
    return PMINFO_R_ERROR;
  }

  pkgmgrinfo_certinfo_h handle;
  int ret = pkgmgrinfo_pkginfo_create_certinfo(&handle);
  if (ret != PMINFO_R_OK)
    return ret;

  handle_ = reinterpret_cast<pkgmgr_certinfo_x*>(handle);
  sqlite3* conn = GetConnection().front().first;

  return certinfo_internal_get(conn, pkgid_.c_str(), uid_, handle_);
}

}  // namespace database
}  // namespace pkgmgr_server
