/*
 * Copyright (c) 2022 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "cache_provider.hh"

#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

#include <glib.h>
#include <sys/types.h>
#include <sqlite3.h>
#include <tzplatform_config.h>

#include "cache.hh"
#include "filter_checker_provider.hh"
#include "utils/logging.hh"

#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_internal.hh"

namespace {

uid_t globaluser_uid = -1;

uid_t GetGlobalUID() {
  if (globaluser_uid == (uid_t)-1)
    globaluser_uid = tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);

  return globaluser_uid;
}

uid_t ConvertUID(uid_t uid) {
  if (uid < REGULAR_USER)
    return GetGlobalUID();
  else
    return uid;
}

}  // namespace

namespace pkgmgr_server {
namespace database {

bool CacheProvider::IsCachePreparationNecessary() {
  return Cache::GetInst(ConvertUID(uid_)).IsCachePreparationNecessary();
}

void CacheProvider::ReleaseCache() {
  Cache::GetInst(ConvertUID(uid_)).ReleaseCache();
}

void CacheProvider::ReleaseAll() {
  Cache::ReleaseAll();
}

bool CacheProvider::IsPrepared() {
  return Cache::GetInst(ConvertUID(uid_)).IsPrepared();
}

bool CacheProvider::GetReadLock() {
  reader_lock_ = Cache::GetInst(ConvertUID(uid_)).GetReaderLock();
  if (reader_lock_.try_lock() && Cache::GetInst(ConvertUID(uid_)).IsPrepared())
    return true;

  reader_lock_.unlock();
  return false;
}

void CacheProvider::SetUnprepared() {
  Cache::GetInst(ConvertUID(uid_)).SetUnprepared();
}

int CacheProvider::UpdateCache(sqlite3* db, pid_t pid, uid_t uid, bool write,
    const std::string& locale) {
  auto lock = Cache::GetInst(ConvertUID(uid_)).GetWriterLock();

  int ret = Cache::GetInst(ConvertUID(uid_)).UpdateCache(
      db, pid, uid, write, locale);

  if (ret == PMINFO_R_OK)
    Cache::GetInst(ConvertUID(uid_)).SetPrepared();
  else
    Cache::GetInst(ConvertUID(uid_)).SetUnprepared();

  return ret;
}

std::vector<std::shared_ptr<package_x>> CacheProvider::GetPackages(
    pid_t pid, bool write, pkgmgrinfo_filter_x* filter,
    const std::string& package) {
  std::vector<std::shared_ptr<package_x>> ret;

  uid_t target_uid = ConvertUID(uid_);
  ret = Cache::GetInst(target_uid).GetPackages(pid, write, filter, package);

  return ret;
}

std::vector<std::shared_ptr<application_x>> CacheProvider::GetApplications(
    pid_t pid, bool write, pkgmgrinfo_filter_x* filter,
    const std::string& app) {
  std::vector<std::shared_ptr<application_x>> ret;
  uid_t target_uid = ConvertUID(uid_);
  ret = Cache::GetInst(target_uid).GetApplications(pid, write, filter, app);

  return ret;
}


}  // namespace database
}  // namespace pkgmgr_server
