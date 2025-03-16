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

#include "db_handle_provider.hh"

#include <fcntl.h>
#include <glib.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <tzplatform_config.h>

#include <algorithm>
#include <string>
#include <vector>

#include "cache_flag.hh"
#include "utils/logging.hh"

#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgr_info_handle.hh"


#include <fstream>

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

namespace {

uid_t GetGlobalUID() {
  const static uid_t globaluser_uid = tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
  return globaluser_uid;
}

uid_t ConvertUID(uid_t uid) {
  if (uid < REGULAR_USER) return GetGlobalUID();

  return uid;
}

}  // namespace

namespace pkgmgr_server {
namespace database {

std::unordered_map<uid_t, std::unique_ptr<DBHandleProvider>>
    DBHandleProvider::provider_map_;
std::string DBHandleProvider::global_parser_filedb_path_;
std::string DBHandleProvider::cert_filedb_path_;

DBHandleProvider::DBHandleProvider(uid_t uid) : uid_(uid) {
  char* tmp_path;

  if (global_parser_filedb_path_.empty()) {
    tmp_path = getUserPkgParserDBPathUID(GetGlobalUID());
    global_parser_filedb_path_ = tmp_path;
    free(tmp_path);
  }

  if (cert_filedb_path_.empty()) {
    tmp_path = getUserPkgCertDBPath();
    cert_filedb_path_ = tmp_path;
    free(tmp_path);
  }

  tmp_path = getUserPkgParserDBPathUID(uid_);
  user_parser_filedb_path_ = tmp_path;
  free(tmp_path);
}

DBHandleProvider& DBHandleProvider::GetInst(uid_t uid) {
  static std::shared_mutex singleton_lock_;
  std::shared_lock<std::shared_mutex> s(singleton_lock_);

  uid = ConvertUID(uid);
  auto it = provider_map_.find(uid);
  if (it != provider_map_.end())
    return *(it->second);

  s.unlock();
  std::unique_lock<std::shared_mutex> u(singleton_lock_);
  auto& prov = provider_map_[uid];
  if (prov == nullptr)
    prov.reset(new DBHandleProvider(uid));

  return *prov;
}

std::vector<std::pair<std::string, uid_t>> DBHandleProvider::GetParserDBPath() {
  std::vector<std::pair<std::string, uid_t>> db_path_list;

  if (uid_ > REGULAR_USER)
    db_path_list.emplace_back(std::make_pair(user_parser_filedb_path_, uid_));

  db_path_list.emplace_back(
      std::make_pair(global_parser_filedb_path_, GetGlobalUID()));

  if (db_path_list.size() == 1) {
    LOG(DEBUG) << "global db path : " << db_path_list[0].first;
  } else {
    LOG(DEBUG) << "local db path : " << db_path_list[0].first;
    LOG(DEBUG) << "global db path : " << db_path_list[1].first;
  }

  return db_path_list;
}

std::string DBHandleProvider::GetCertDBPath() {
  return cert_filedb_path_;
}

}  // namespace database
}  // namespace pkgmgr_server
