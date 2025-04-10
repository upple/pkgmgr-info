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

#include "appinfo_db_handler.hh"

#include <shared_mutex>
#include <vector>

#include "cache_flag.hh"
#include "db_handle_provider.hh"
#include "utils/logging.hh"

#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_internal.h"

namespace pkgmgr_server {
namespace database {

AppInfoDBHandler::AppInfoDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), filter_(nullptr), uid_(uid) {}

AppInfoDBHandler::~AppInfoDBHandler() {}

std::vector<pkgmgr_common::AppInfoHandle> AppInfoDBHandler::DetachAppHandle() {
  return std::move(handle_list_);
}

void AppInfoDBHandler::SetFilter(pkgmgrinfo_filter_x* filter) {
  filter_ = filter;
}

int AppInfoDBHandler::GetHandle() {
  if (!Connect()) {
    LOG(ERROR) << "Failed to connect database";
    return PMINFO_R_ERROR;
  }

  const auto& conn_list = GetConnection();
  std::vector<pkgmgr_common::AppInfoHandle> list;
  int ret = PMINFO_R_OK;
  for (const auto& [db, uid] : conn_list) {
    ret = internal::GetAppInfo(db, filter_, uid, uid_, GetLocale(), list);
    if (ret == PMINFO_R_ERROR) {
      LOG(DEBUG) << "Failed to GetAppInfo: " << ret;
      break;
    }
  }

  if (list.empty())
    ret = PMINFO_R_ENOENT;

  if (ret == PMINFO_R_OK)
    handle_list_ = std::move(list);

  return ret;
}

int AppInfoDBHandler::Execute() {
  std::shared_lock<std::shared_mutex> s(lock_);
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);

  return GetHandle();
}

}  // namespace database
}  // namespace pkgmgr_server
