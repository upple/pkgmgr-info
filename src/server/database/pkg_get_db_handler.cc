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

#include <shared_mutex>
#include <vector>

#include "cache_flag.hh"
#include "db_handle_provider.hh"

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"
#include "utils/logging.hh"

namespace {

gboolean _move_func(gpointer key, gpointer value, gpointer user_data) {
  package_x* info = static_cast<package_x*>(value);
  std::vector<std::shared_ptr<package_x>>* app_list =
      static_cast<std::vector<std::shared_ptr<package_x>>*>(user_data);
  app_list->emplace_back(info, pkgmgrinfo_basic_free_package);

  return true;
}

uid_t globaluser_uid = -1;

uid_t GetGlobalUID() {
  if (globaluser_uid == (uid_t)-1)
    globaluser_uid = tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);

  return globaluser_uid;
}

}  // namespace

namespace pkgmgr_server {
namespace database {

PkgGetDBHandler::PkgGetDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

PkgGetDBHandler::~PkgGetDBHandler() {}

std::vector<std::shared_ptr<package_x>> PkgGetDBHandler::GetPkgHandle() {
  return std::move(handle_list_);
}

void PkgGetDBHandler::SetFilter(pkgmgrinfo_filter_x* filter) {
  filter_ = filter;
}

int PkgGetDBHandler::GetHandleFromDB() {
  if (!Connect()) {
    LOG(ERROR) << "Failed to connect database";
    return PMINFO_R_ERROR;
  }

  std::vector<std::pair<sqlite3*, uid_t>> conn_list = GetConnection();
  GHashTable* list =
      g_hash_table_new_full(g_str_hash, g_str_equal, nullptr, nullptr);
  int ret = PMINFO_R_OK;
  for (auto& conn : conn_list) {
    ret = pkginfo_internal_filter_get_list(conn.first, filter_, conn.second,
                                           GetLocale().c_str(), list);
    if (ret == PMINFO_R_ERROR) {
      LOG(ERROR) << "Failed to pkginfo_internal_filter_get_list : " << ret;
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

void PkgGetDBHandler::GetPackageFromCache(uid_t uid,
    const std::string& package) {
  std::vector<std::shared_ptr<package_x>> pkg_list =
      DBHandleProvider::GetInst(uid).GetPackages(GetPID(), filter_, package);

  handle_list_.reserve(pkg_list.size() + handle_list_.size());
  std::move(std::begin(pkg_list), std::end(pkg_list),
            std::back_inserter(handle_list_));
}

int PkgGetDBHandler::GetHandleFromCache() {
  std::string package;

  for (auto* it = filter_->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    if (node->prop == E_PMINFO_PKGINFO_PROP_PACKAGE_ID) {
      package = node->value;
      break;
    }
  }

  if (uid_ > REGULAR_USER)
    GetPackageFromCache(uid_, package);

  GetPackageFromCache(GetGlobalUID(), package);

  if (handle_list_.empty())
    return PMINFO_R_ENOENT;

  return PMINFO_R_OK;
}

int PkgGetDBHandler::Execute() {
  std::shared_lock<std::shared_mutex> s(lock_);
  SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_READ);
  SetDBType(pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB);

  if (DBHandleProvider::IsWriter(GetPID()))
    return GetHandleFromDB();

  if (uid_ <= GetDefaultUser() &&
      CacheFlag::GetStatus() == CacheFlag::Status::PREPARED) {
    auto cache_lock = CacheFlag::GetReaderLock();
    if (cache_lock.try_lock() &&
        CacheFlag::GetStatus() == CacheFlag::Status::PREPARED)
      return GetHandleFromCache();
  }

  return GetHandleFromDB();
}

}  // namespace database
}  // namespace pkgmgr_server
