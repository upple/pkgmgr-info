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

#include <vector>

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"

namespace {

void _move(gpointer key, gpointer value, gpointer user_data) {
  package_x* appinfo = static_cast<package_x*>(value);
  std::vector<package_x*>* app_list =
      static_cast<std::vector<package_x*>*>(user_data);
  app_list->emplace_back(appinfo);
}

}  // namespace

namespace pkgmgr_common {
namespace database {

PkgGetDBHandler::PkgGetDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

PkgGetDBHandler::~PkgGetDBHandler() {}

std::vector<package_x*> PkgGetDBHandler::GetPkgHandle() {
  return std::move(handle_list_);
}

void PkgGetDBHandler::SetFilter(pkgmgrinfo_filter_x* filter) {
  filter_ = filter;
}

int PkgGetDBHandler::Execute() {
  SetOpType(OPERATION_TYPE_READ);
  SetDBType(DB_TYPE_FILE_PKGDB);
  if (!Connect()) {
    _LOGE("Failed to connect database");
    return PMINFO_R_ERROR;
  }

  // TODO: db handle should be delivered
  GHashTable* list;
  std::vector<sqlite3*> conn_list = GetConnection();
  int ret;
  for (auto& conn : conn_list) {
    ret = pkginfo_internal_filter_get_list(conn, filter_, uid_,
                                            GetLocale().c_str(), &list);
    if (ret == PMINFO_R_ERROR) {
      g_hash_table_destroy(list);
      return ret;
    }
  }

  // TODO: possible memory leak?
  g_hash_table_foreach(list, _move, &handle_list_);
  g_hash_table_destroy(list);

  return ret;
}

}  // namespace database
}  // namespace pkgmgr_common
