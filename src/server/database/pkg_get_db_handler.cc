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

  const auto& conn_list = GetConnection();
  int ret = PMINFO_R_OK;
  std::map<std::string, std::shared_ptr<package_x>> pkgs;
  for (const auto& [db, uid] : conn_list) {
    ret = internal::GetPkgInfo(db, filter_, uid, GetLocale(), pkgs);
    if (ret == PMINFO_R_ERROR) {
      LOG(ERROR) << "Failed to pkginfo_internal_filter_get_list : " << ret;
      break;
    }
  }

  if (pkgs.empty())
    return PMINFO_R_ENOENT;

  for (auto& [key, val] : pkgs)
    handle_list_.push_back(std::move(val));

  return PMINFO_R_OK;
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
