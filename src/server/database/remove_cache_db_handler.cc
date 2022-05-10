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

#include "remove_cache_db_handler.hh"

#include "db_handle_provider.hh"

namespace pkgmgr_server {
namespace database {

RemoveCacheDBHandler::RemoveCacheDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid) {}

int RemoveCacheDBHandler::Execute() {
  std::unique_lock<std::shared_timed_mutex> u(lock_);

  database::DBHandleProvider::GetInst(GetUID()).UnsetMemoryMode(GetPID());
  database::DBHandleProvider::GetInst(GetUID()).TrimCache();

  return PMINFO_R_OK;
}

}  // namespace database
}  // namespace pkgmgr_server
