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

#include "depinfo_db_handler.hh"

#include <shared_mutex>
#include <vector>

#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"

namespace pkgmgr_server {
namespace database {

DepInfoGetDBHandler::DepInfoGetDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

DepInfoGetDBHandler::~DepInfoGetDBHandler() {}

std::vector<dependency_x*> DepInfoGetDBHandler::GetDependencyList() {
  return std::move(dependency_list_);
}

void DepInfoGetDBHandler::SetPkgID(const std::string& pkgid) {
  pkgid_ = pkgid;
}

int DepInfoGetDBHandler::Execute() {
  std::shared_lock<std::shared_timed_mutex> s(lock_);
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);

  if (!Connect()) {
    LOG(ERROR) << "Failed to connect database";
    return PMINFO_R_ERROR;
  }
  GList* list = nullptr;
  std::vector<std::pair<sqlite3*, uid_t>> conn_list = GetConnection();
  int ret = PMINFO_R_OK;
  for (auto& conn : conn_list) {
    ret = pkginfo_internal_filter_get_depends_on(
        conn.first, pkgid_.c_str(), &list);
    if (ret == PMINFO_R_ERROR)
      break;
  }

  for (GList* tmp = list; tmp; tmp = tmp->next)
    dependency_list_.emplace_back(reinterpret_cast<dependency_x *>(tmp->data));

  g_list_free(list);

  return ret;
}

}  // namespace database
}  // namespace pkgmgr_server
