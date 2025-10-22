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

#include "update_pending_cache_handler.hh"

#include "cache_flag.hh"
#include "db_handle_provider.hh"
#include "shm_manager.hh"

namespace pkgmgr_server {
namespace database {

UpdatePendingCacheHandler::UpdatePendingCacheHandler(
    uid_t uid, std::unordered_set<pid_t> pids, std::vector<std::string> args)
    : AbstractDBHandler(uid, 0),
      uid_(uid),
      pids_(std::move(pids)),
      args_(std::move(args)) {}

int UpdatePendingCacheHandler::Execute() {
  std::unique_lock<std::shared_mutex> u(lock_);
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);

  if (!Connect()) {
    auto lock = CacheFlag::GetWriterLock();
    shared_memory::ShmManager::GetInst(GetUID()).TrimCache();
    return PMINFO_R_ERROR;
  }

  const auto& conn_list = GetConnection();
  auto lock = CacheFlag::GetWriterLock();
  if (CacheFlag::GetStatus() != CacheFlag::Status::PREPARED) return PMINFO_R_OK;

  CacheFlag::SetStatus(CacheFlag::Status::PREPARING);
  int ret = PMINFO_R_OK;
  for (const auto& [db, uid] : conn_list) {
    auto& shm_manager = shared_memory::ShmManager::GetInst(uid);
    if (!args_.empty()) {
      if (!shm_manager.UpdatePendingPackageInfo(db, uid, GetLocale(), args_)) {
        LOGE("UpdatePendingPackageInfo fail");
        ret = PMINFO_R_ERROR;
        shm_manager.TrimCache();
      }
    } else {
      if (!shm_manager.UpdateCrashedWriterPackageInfo(db, uid, GetLocale(),
                                                      pids_)) {
        LOGE("UpdateCrashedWriterPackageInfo fail");
        ret = PMINFO_R_ERROR;
        shm_manager.TrimCache();
      }
    }
  }

  CacheFlag::SetStatus(ret == PMINFO_R_OK ? CacheFlag::Status::PREPARED
                                          : CacheFlag::Status::UNPREPARED);

  return PMINFO_R_OK;
}

}  // namespace database
}  // namespace pkgmgr_server
