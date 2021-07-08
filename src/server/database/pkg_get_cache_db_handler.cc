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

#include "pkg_get_cache_db_handler.hh"

#include <shared_mutex>
#include <vector>

#include "utils/logging.hh"

#include "db_handle_provider.hh"
#include "pkgmgrinfo_debug.h"

namespace pkgmgr_server {
namespace database {

PkgGetCacheDBHandler::PkgGetCacheDBHandler(uid_t uid, int pid)
    : PkgGetDBHandler(uid, pid) {}

int PkgGetCacheDBHandler::Execute() {
  std::shared_lock<std::shared_timed_mutex> s(lock_);
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);
  bool write =
      GetOpType() == pkgmgr_common::DBOperationType::OPERATION_TYPE_WRITE;

  std::vector<std::pair<sqlite3*, uid_t>> conn_list;
  if (!Connect())
    return PMINFO_R_ERROR;

  conn_list = GetConnection();

  int ret = PMINFO_R_OK;
  std::string package;

  for (auto* it = filter_->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    if (node->prop == E_PMINFO_PKGINFO_PROP_PACKAGE_ID) {
      package = node->value;
      break;
    }
  }

  std::vector<std::shared_ptr<package_x>> pkg_list;
  for (auto& conn : conn_list) {
    ret = DBHandleProvider::GetInst(conn.second)
              .UpdateCache(conn.first, GetPID(), uid_, write, GetLocale());
    if (ret != PMINFO_R_OK) {
      LOG(ERROR) << "Failed to update pkginfo cache : " << ret;
      break;
    }

    pkg_list = DBHandleProvider::GetInst(conn.second)
                        .GetPackages(GetPID(), write, filter_, package);

    handle_list_.reserve(pkg_list.size() + handle_list_.size());
    std::move(std::begin(pkg_list), std::end(pkg_list),
              std::back_inserter(handle_list_));
  }

  if (handle_list_.empty())
    return PMINFO_R_ENOENT;

  return ret;
}

}  // namespace database
}  // namespace pkgmgr_server
