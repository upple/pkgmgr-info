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

#include "appinfo_db_handler.hh"

#include <shared_mutex>
#include <vector>

#include "utils/logging.hh"

#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"

namespace {

gboolean _move_func(gpointer key, gpointer value, gpointer user_data) {
  application_x* appinfo = static_cast<application_x*>(value);
  std::vector<application_x*>* app_list =
      static_cast<std::vector<application_x*>*>(user_data);
  app_list->emplace_back(appinfo);

  return true;
}

void __free_applications(gpointer data) {
  pkgmgrinfo_basic_free_application(reinterpret_cast<application_x*>(data));
}

}  // namespace

namespace pkgmgr_server {
namespace database {

AppInfoDBHandler::AppInfoDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), filter_(nullptr), uid_(uid) {}

AppInfoDBHandler::~AppInfoDBHandler() {}

std::vector<application_x*> AppInfoDBHandler::GetAppHandle() {
  return std::move(handle_list_);
}

void AppInfoDBHandler::SetFilter(pkgmgrinfo_filter_x* filter) {
  filter_ = filter;
}

int AppInfoDBHandler::Execute() {
  std::shared_lock<std::shared_timed_mutex> s(lock_);
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);

  if (!Connect())
    return PMINFO_R_ERROR;

  GHashTable* list = g_hash_table_new_full(g_str_hash, g_str_equal,
      NULL, __free_applications);
  std::vector<std::pair<sqlite3*, uid_t>> conn_list = GetConnection();
  int ret = PMINFO_R_OK;
  for (auto& conn : conn_list) {
    ret = appinfo_internal_filter_get_list(conn.first, filter_, conn.second,
        uid_, GetLocale().c_str(), list);
    if (ret == PMINFO_R_ERROR) {
      LOG(DEBUG) << "Failed to appinfo_internal_filter_get_list: " << ret;
      break;
    }
  }

  if (g_hash_table_size(list) == 0)
    ret = PMINFO_R_ENOENT;

  if (ret == PMINFO_R_OK)
    g_hash_table_foreach_steal(list, _move_func, &handle_list_);

  g_hash_table_destroy(list);
  return ret;
}

}  // namespace database
}  // namespace pkgmgr_server
