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

#include "cache_flag.hh"
#include "db_handle_provider.hh"
#include "utils/logging.hh"

#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_internal.h"

namespace {

gboolean _move_func(gpointer key, gpointer value, gpointer user_data) {
  application_x* info = static_cast<application_x*>(value);
  std::vector<std::shared_ptr<application_x>>* app_list =
      static_cast<std::vector<std::shared_ptr<application_x>>*>(user_data);
  app_list->push_back(
      std::shared_ptr<application_x>(info, pkgmgrinfo_basic_free_application));

  return true;
}

}  // namespace

namespace pkgmgr_server {
namespace database {

AppInfoDBHandler::AppInfoDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), filter_(nullptr), uid_(uid) {}

AppInfoDBHandler::~AppInfoDBHandler() {}

std::vector<std::shared_ptr<application_x>> AppInfoDBHandler::DetachAppHandle() {
  return std::move(handle_list_);
}

void AppInfoDBHandler::SetFilter(pkgmgrinfo_filter_x* filter) {
  filter_ = filter;
}

int AppInfoDBHandler::GetHandleFromDB(
    std::vector<std::pair<sqlite3*, uid_t>>& conn_list) {
  GHashTable* list =
      g_hash_table_new_full(g_str_hash, g_str_equal, nullptr, nullptr);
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

int AppInfoDBHandler::GetHandleFromCache(
    std::vector<std::pair<sqlite3*, uid_t>>& conn_list) {
  bool is_write_op =
      GetOpType() == pkgmgr_common::DBOperationType::OPERATION_TYPE_WRITE;
  int ret = PMINFO_R_OK;
  std::string application;

  for (auto* it = filter_->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    if (node->prop == E_PMINFO_APPINFO_PROP_APP_ID) {
      application = node->value;
      break;
    }
  }

  std::vector<std::shared_ptr<application_x>> app_list;
  for (auto& conn : conn_list) {
    app_list = DBHandleProvider::GetInst(conn.second)
                  .GetApplications(
                      GetPID(), is_write_op, filter_, application);

    handle_list_.reserve(app_list.size() + handle_list_.size());
    std::move(std::begin(app_list), std::end(app_list),
              std::back_inserter(handle_list_));
  }

  if (handle_list_.empty())
    ret = PMINFO_R_ENOENT;

  return ret;
}

int AppInfoDBHandler::Execute() {
  std::shared_lock<std::shared_timed_mutex> s(lock_);
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);

  if (!Connect())
    return PMINFO_R_ERROR;

  std::vector<std::pair<sqlite3*, uid_t>> conn_list = GetConnection();

  bool is_writer = false;
  for (auto& conn : conn_list) {
    if (DBHandleProvider::GetInst(conn.second).IsWriter(GetPID()))
      is_writer = true;
  }
  if (is_writer)
    return GetHandleFromDB(conn_list);

  if (CacheFlag::GetStatus() == CacheFlag::Status::PREPARED) {
    auto cache_lock = CacheFlag::GetReaderLock();
    if (cache_lock.try_lock() &&
        CacheFlag::GetStatus() == CacheFlag::Status::PREPARED)
      return GetHandleFromCache(conn_list);
  }

  return GetHandleFromDB(conn_list);
}

}  // namespace database
}  // namespace pkgmgr_server
