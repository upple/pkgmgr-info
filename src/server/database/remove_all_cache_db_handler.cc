/*
 * Copyright (c) 2023 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "remove_all_cache_db_handler.hh"

#include "cache_flag.hh"
#include "db_handle_provider.hh"
#include "utils/logging.hh"

namespace {

uid_t globaluser_uid = -1;

uid_t GetGlobalUID() {
  if (globaluser_uid == (uid_t)-1)
    globaluser_uid = tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);

  return globaluser_uid;
}

}  // namespace

namespace pkgmgr_server {
namespace database {

RemoveAllCacheDBHandler::RemoveAllCacheDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

int RemoveAllCacheDBHandler::Execute() {
  std::unique_lock<std::shared_mutex> u(lock_);

  auto lock = CacheFlag::GetWriterLock();
  if (CacheFlag::GetStatus() != CacheFlag::Status::PREPARED)
    return PMINFO_R_OK;
  CacheFlag::SetStatus(CacheFlag::Status::PREPARING);
  database::DBHandleProvider::GetInst(GetUID()).TrimCache();
  database::DBHandleProvider::GetInst(GetGlobalUID()).TrimCache();

  CacheFlag::SetStatus(CacheFlag::Status::UNPREPARED);

  return PMINFO_R_OK;
}

}  // namespace database
}  // namespace pkgmgr_server
