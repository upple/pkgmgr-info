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

#include <sys/types.h>

#include <tzplatform_config.h>

#include "db_handle_provider.hh"
#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"

#include <algorithm>
#include <vector>

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

namespace {

constexpr uid_t REGULAR_USER = 5000;

uid_t GetGlobalUID() {
  return tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
}

bool IsUserRequest(uid_t uid) {
  return (uid > REGULAR_USER);
}

uid_t ConvertUID(uid_t uid) {
  if (uid < REGULAR_USER)
    return tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
  else
    return uid;
}

}  // namespace

namespace pkgmgr_common {

std::unordered_map<uid_t, std::unique_ptr<DBHandleProvider>>
    DBHandleProvider::provider_;
bool DBHandleProvider::is_memory_ = false;
std::vector<pid_t> DBHandleProvider::pid_list_;

DBHandleProvider::DBHandleProvider(uid_t uid) : uid_(uid),
    global_parser_memory_db_handle_(nullptr, sqlite3_close_v2),
    parser_memory_db_handle_(nullptr, sqlite3_close_v2),
    cert_memory_db_handle_(nullptr, sqlite3_close_v2) {
  char *tmp_path = getUserPkgParserDBPathUID(GetGlobalUID());
  global_parser_file_db_path_ = tmp_path;
  free(tmp_path);

  tmp_path = getUserPkgParserDBPathUID(uid_);
  parser_file_db_path_ = tmp_path;
  free(tmp_path);

  tmp_path = getUserPkgCertDBPath();
  cert_file_db_path_ = tmp_path;
  free(tmp_path);

  global_parser_memory_db_path_ = "file:parserdb?mode=memory&cache=shared";
  parser_memory_db_path_ = "file:parserdb" +
      std::to_string(static_cast<int>(uid_)) + "?mode=memory&cache=shared";
  cert_memory_db_path_ = "file:certdb" +
      std::to_string(static_cast<int>(uid_)) + "?mode=memory&cache=shared";
}

DBHandleProvider& DBHandleProvider::GetInst(uid_t uid) {
  static std::mutex singleton_lock;
  std::unique_lock<std::mutex> u(singleton_lock);
  uid = ConvertUID(uid);
  auto& prov = provider_[uid];
  if (prov == nullptr) {
    prov.reset(new DBHandleProvider(uid));
  }

  return *prov;
}

std::vector<std::string> DBHandleProvider::GetParserDBPath(pid_t pid) {
  std::unique_lock<std::mutex> u(lock_);
  std::vector<std::string> db_path_list;
  bool tmp_is_memory = is_memory_;

  if (tmp_is_memory) {
    std::vector<pid_t>::iterator it = std::find(pid_list_.begin(),
        pid_list_.end(), pid);
    if (it != pid_list_.end())
      tmp_is_memory = false;
  }


  if (tmp_is_memory) {
    db_path_list.emplace_back(parser_memory_db_path_);
    if (IsUserRequest(uid_))
      db_path_list.emplace_back(global_parser_memory_db_path_);
  } else {
    db_path_list.emplace_back(parser_file_db_path_);
    if (IsUserRequest(uid_))
      db_path_list.emplace_back(global_parser_file_db_path_);
  }
  return db_path_list;
}

std::string DBHandleProvider::GetCertDBPath(pid_t pid) {
  std::unique_lock<std::mutex> u(lock_);
  bool tmp_is_memory = is_memory_;

  if (tmp_is_memory) {
    std::vector<pid_t>::iterator it = std::find(pid_list_.begin(),
        pid_list_.end(), pid);
    if (it != pid_list_.end())
      tmp_is_memory = false;
  }

  if (tmp_is_memory)
    return cert_memory_db_path_;
  else
    return cert_file_db_path_;
}

sqlite3* DBHandleProvider::GetMemoryDBHandle(const std::string& filedb_path,
    const std::string& memorydb_path) {
  sqlite3* memorydb = nullptr;
  sqlite3* filedb = nullptr;
  int ret = sqlite3_open_v2(memorydb_path.c_str(), &memorydb,
      SQLITE_OPEN_READONLY | SQLITE_OPEN_URI, nullptr);
  if (ret != SQLITE_OK) {
    LOGE("Failed to open memory DB %d(%s)", ret, memorydb_path.c_str());
    return nullptr;
  }

  ret = sqlite3_open_v2(filedb_path.c_str(), &filedb,
      SQLITE_OPEN_READONLY, nullptr);
  if (ret != SQLITE_OK) {
    LOGE("Failed to open file DB %d(%s)", ret, filedb_path.c_str());
    sqlite3_close_v2(memorydb);
    return nullptr;
  }
  sqlite3_backup* backup = sqlite3_backup_init(memorydb, "main",
      filedb, "main");
  if (backup == nullptr) {
    LOGE("Failed to backup for memory DB");
    sqlite3_close_v2(memorydb);
    sqlite3_close_v2(filedb);
    return nullptr;
  }

  sqlite3_backup_step(backup, -1);
  sqlite3_backup_finish(backup);
  LOGD("Set memory DB(%s)", memorydb_path.c_str());
  sqlite3_close_v2(filedb);
  return memorydb;
}

void DBHandleProvider::SetMemoryMode(pid_t pid, bool flag) {
  std::unique_lock<std::mutex> u(lock_);
  if (is_memory_ == flag)
    return;

  is_memory_ = flag;
  if (is_memory_ == true) {
    sqlite3* parser_db = GetMemoryDBHandle(parser_file_db_path_,
        parser_memory_db_path_);
    if (parser_db != nullptr)
      parser_memory_db_handle_.reset(parser_db);
    sqlite3* global_parser_file_db = GetMemoryDBHandle(global_parser_file_db_path_,
        global_parser_memory_db_path_);
    if (global_parser_file_db)
      global_parser_memory_db_handle_.reset(global_parser_file_db);
    sqlite3* cert_db = GetMemoryDBHandle(cert_file_db_path_,
        cert_memory_db_path_);
    if (cert_db != nullptr)
      cert_memory_db_handle_.reset(cert_db);
    std::vector<pid_t>::iterator it =
        std::find(pid_list_.begin(), pid_list_.end(), pid);

    if (it == pid_list_.end())
      pid_list_.emplace_back(pid);
  } else {
    parser_memory_db_handle_.reset(nullptr);
    cert_memory_db_handle_.reset(nullptr);
    global_parser_memory_db_handle_.reset(nullptr);
    std::vector<pid_t>::iterator it =
        std::find(pid_list_.begin(), pid_list_.end(), pid);
    if (it != pid_list_.end())
      pid_list_.erase(it);
    else
      LOGE("Given pid is not exists in pid list : %d", pid);
  }

  LOGD("Set Memory mode : %s", flag ? "Memory" : "File");
}

}  // namespace pkgmgr_common
