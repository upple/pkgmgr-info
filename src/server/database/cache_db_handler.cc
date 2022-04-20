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

#include "cache_db_handler.hh"

#include <shared_mutex>
#include <vector>

#include "cache_flag.hh"
#include "db_handle_provider.hh"
#include "utils/logging.hh"

namespace pkgmgr_server {
namespace database {

CacheDBHandler::CacheDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

CacheDBHandler::~CacheDBHandler() {}

int CacheDBHandler::Execute() {
  std::shared_lock<std::shared_timed_mutex> s(lock_);
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);

  std::vector<std::pair<sqlite3*, uid_t>> conn_list;
  if (!Connect()) {
    CacheFlag::SetStatus(CacheFlag::Status::UNPREPARED);
    return PMINFO_R_ERROR;
  }

  conn_list = GetConnection();
  auto lock = CacheFlag::GetWriterLock();
  int ret = PMINFO_R_OK;
  for (auto& conn : conn_list) {
    ret = DBHandleProvider::GetInst(conn.second)
              .UpdateCache(conn.first, GetPID(), uid_, false, GetLocale());
    if (ret != PMINFO_R_OK) {
      LOG(ERROR) << "Failed to update pkginfo cache : " << ret;
      break;
    }
  }

  CacheFlag::SetStatus(ret == PMINFO_R_OK ?
      CacheFlag::Status::PREPARED :
      CacheFlag::Status::UNPREPARED);

  return ret;
}

}  // namespace database
}  // namespace pkgmgr_server
