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

namespace pkgmgr_common {
namespace database {

CacheDBHandler::CacheDBHandler(uid_t uid, int pid) : AbstractDBHandler(uid, pid), uid_(uid) {}

CacheDBHandler::~CacheDBHandler() {}

bool CacheDBHandler::InitCacheDB() { return true; }

bool CacheDBHandler::RemoveCache(std::string pkgid) { return true; }

int CacheDBHandler::Execute() {
  SetOpType(OPERATION_TYPE_READ);
  SetDBType(DB_TYPE_MEMORY_PKGDB);
  return PMINFO_R_OK;
}

}  // namespace database
}  // namespace pkgmgr_common
