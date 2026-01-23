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

#include <malloc.h>

#include <shared_mutex>
#include <vector>

#include "cache_flag.hh"
#include "db_handle_provider.hh"
#include "shm_manager.hh"
#include "utils/logging.hh"

namespace pkgmgr_server {
namespace database {

CacheDBHandler::CacheDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

CacheDBHandler::~CacheDBHandler() {}

bool CacheDBHandler::IsBackupDBExist() {
  auto dbpath_list = GetDBPath();
  for (const auto& [path, uid] : dbpath_list) {
    auto backup_db_path = path + ".bck";

    if (access(backup_db_path.c_str(), F_OK) == 0) {
      LOG(WARNING)
          << "Backup database[" << backup_db_path
          << "] created during pkg_upgrade remain, Try to delay cache creation";
      return true;
    }
  }

  return false;
}

int CacheDBHandler::Execute() {
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);

  while (IsBackupDBExist()) sleep(1);

  std::shared_lock<std::shared_mutex> s(lock_);

  if (!Connect()) {
    CacheFlag::SetStatus(CacheFlag::Status::UNPREPARED);
    return PMINFO_R_ERROR;
  }

  const auto& conn_list = GetConnection();
  auto lock = CacheFlag::GetWriterLock();
  int ret = PMINFO_R_OK;
  for (const auto& [db, uid] : conn_list)
    shared_memory::ShmManager::GetInst(uid);

  for (const auto& [db, uid] : conn_list) {
    ret = shared_memory::ShmManager::GetInst(uid).CreateSharedMemory(
        db, uid_, GetLocale());
    if (ret != PMINFO_R_OK) {
      LOG(ERROR) << "Failed to update pkginfo cache : " << ret;
      break;
    }
  }

  ClearDBHandle();
  sqlite3_release_memory(-1);
  malloc_trim(0);

  CacheFlag::SetStatus(ret == PMINFO_R_OK ? CacheFlag::Status::PREPARED
                                          : CacheFlag::Status::UNPREPARED);

  return ret;
}

}  // namespace database
}  // namespace pkgmgr_server
