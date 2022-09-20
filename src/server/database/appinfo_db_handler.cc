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
#include "pkgmgrinfo_internal.hh"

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

AppInfoDBHandler::AppInfoDBHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), filter_(nullptr), uid_(uid) {}

AppInfoDBHandler::~AppInfoDBHandler() {}

std::vector<std::shared_ptr<application_x>> AppInfoDBHandler::DetachAppHandle() {
  return std::move(handle_list_);
}

void AppInfoDBHandler::SetFilter(pkgmgrinfo_filter_x* filter) {
  filter_ = filter;
}

int AppInfoDBHandler::GetHandleFromDB() {
  if (!Connect()) {
    LOG(ERROR) << "Failed to connect database";
    return PMINFO_R_ERROR;
  }

  std::vector<std::pair<sqlite3*, uid_t>> conn_list = GetConnection();
  std::vector<std::shared_ptr<application_x>> list;
  int ret = PMINFO_R_OK;
  for (auto& conn : conn_list) {
    ret = pkgmgr_server::internal::appinfo_internal_filter_get_list(conn.first,
        filter_, conn.second, uid_, GetLocale().c_str(), list);
    if (ret == PMINFO_R_ERROR) {
      LOG(DEBUG) << "Failed to appinfo_internal_filter_get_list: " << ret;
      break;
    }
  }

  if (list.empty())
    ret = PMINFO_R_ENOENT;

  if (ret == PMINFO_R_OK)
    handle_list_ = std::move(list);

  return ret;
}

void AppInfoDBHandler::GetApplicationFromCache(uid_t uid,
    const std::string& application) {
  std::vector<std::shared_ptr<application_x>> app_list;
  app_list = DBHandleProvider::GetInst(uid).GetApplications(GetPID(),
      filter_, application);

  handle_list_.reserve(app_list.size() + handle_list_.size());
  std::move(std::begin(app_list), std::end(app_list),
            std::back_inserter(handle_list_));
}

int AppInfoDBHandler::GetHandleFromCache() {
  std::string application;

  for (auto* it = filter_->list; it != nullptr; it = g_slist_next(it)) {
    auto node = reinterpret_cast<pkgmgrinfo_node_x*>(it->data);
    if (node->prop == E_PMINFO_APPINFO_PROP_APP_ID) {
      application = node->value;
      break;
    }
  }

  if (uid_ > REGULAR_USER)
    GetApplicationFromCache(uid_, application);

  GetApplicationFromCache(GetGlobalUID(), application);

  if (handle_list_.empty())
    return PMINFO_R_ENOENT;

  return PMINFO_R_OK;
}

int AppInfoDBHandler::Execute() {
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
