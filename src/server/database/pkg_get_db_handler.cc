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

#include "pkg_get_db_handler.hh"

#include <shared_mutex>
#include <vector>

#include "cache_flag.hh"
#include "db_handle_provider.hh"

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"
#include "utils/logging.hh"

namespace pkgmgr_server {
namespace database {

PkgGetDBHandler::PkgGetDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

PkgGetDBHandler::~PkgGetDBHandler() {}

std::vector<pkgmgr_common::PkgInfoHandle> PkgGetDBHandler::GetPkgHandle() {
  return std::move(handle_list_);
}

void PkgGetDBHandler::SetFilter(pkgmgrinfo_filter_x* filter) {
  filter_ = filter;
}

int PkgGetDBHandler::GetHandle() {
  if (!Connect()) {
    LOG(ERROR) << "Failed to connect database";
    return PMINFO_R_ERROR;
  }

  const auto& conn_list = GetConnection();
  int ret = PMINFO_R_OK;
  std::vector<pkgmgr_common::PkgInfoHandle> pkgs;
  //std::map<std::string, std::shared_ptr<package_x>> pkgs;
  for (const auto& [db, uid] : conn_list) {
    ret = internal::GetPkgInfo(db, filter_, uid, GetLocale(), pkgs);
    if (ret == PMINFO_R_ERROR) {
      LOG(ERROR) << "Failed to pkginfo_internal_filter_get_list : " << ret;
      break;
    }
  }

  if (pkgs.empty())
    return PMINFO_R_ENOENT;

  handle_list_ = std::move(pkgs);

  return PMINFO_R_OK;
}

int PkgGetDBHandler::Execute() {
  std::shared_lock<std::shared_mutex> s(lock_);
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);

  return GetHandle();
}

}  // namespace database
}  // namespace pkgmgr_server
