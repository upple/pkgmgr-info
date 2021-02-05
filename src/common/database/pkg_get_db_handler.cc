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

#include "pkg_get_db_handler.hh"

namespace pkgmgr_common {
namespace database {

PkgGetDBHandler::PkgGetDBHandler(uid_t uid)
    : AbstractDBHandler(uid), uid_(uid) {}

PkgGetDBHandler::~PkgGetDBHandler() {}

std::list<package_x*> PkgGetDBHandler::GetPkgHandle() { return handle_list_; }

void PkgGetDBHandler::SetFilter(pkgmgrinfo_filter_x* filter) {
  filter_ = filter;
}

bool PkgGetDBHandler::Execute() {
  SetOpType(OPERATION_TYPE_READ);
  SetDBType(DB_TYPE_FILE_PKGDB);
  return true;
}

}  // namespace database
}  // namespace pkgmgr_common
