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

#include "query_handler.hh"

namespace pkgmgr_common {
namespace database {

QueryHandler::QueryHandler(uid_t uid) : AbstractDBHandler(uid), uid_(uid) {}

QueryHandler::~QueryHandler() {}

void QueryHandler::SetQuery(std::string query) {}

bool QueryHandler::BindString(std::string value) { return true; }
bool QueryHandler::BindInt(int value) { return true; }
std::string QueryHandler::GetString() { return std::string(); }
int QueryHandler::GetInt() { return 0; }
int QueryHandler::GetRecordCount() { return 0; }

bool QueryHandler::Execute() {
  SetOpType(OPERATION_TYPE_READ);
  SetDBType(DB_TYPE_FILE_PKGDB);
  return true;
}

}  // namespace database
}  // namespace pkgmgr_common
