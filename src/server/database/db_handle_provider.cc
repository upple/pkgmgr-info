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
#include <sys/types.h>

#include <tzplatform_config.h>

#include <algorithm>
#include <string>
#include <vector>

#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"
#include "pkgmgr-info.h"

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

namespace {

constexpr uid_t REGULAR_USER = 5000;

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

static const std::string global_parser_memory_db_path =
    "file:parserdb?mode=memory&cache=shared";

static const std::string cert_memory_db_path =
    "file:certdb?mode=memory&cache=shared";

}  // namespace

namespace pkgmgr_server {
namespace database {

std::unordered_map<uid_t, std::unique_ptr<DBHandleProvider>>
    DBHandleProvider::provider_;
bool DBHandleProvider::is_memory_global_ = false;
std::unique_ptr<sqlite3, decltype(sqlite3_close_v2)*>
    DBHandleProvider::global_parser_memory_db_handle_(
        nullptr, sqlite3_close_v2);
std::unique_ptr<sqlite3, decltype(sqlite3_close_v2)*>
    DBHandleProvider::cert_memory_db_handle_(nullptr, sqlite3_close_v2);
std::string DBHandleProvider::global_parser_file_db_path_;
std::string DBHandleProvider::cert_file_db_path_;
std::unordered_set<pid_t> DBHandleProvider::pid_list_;
std::recursive_mutex DBHandleProvider::lock_;

DBHandleProvider::DBHandleProvider(uid_t uid) : uid_(uid),
    is_memory_(false), parser_memory_db_handle_(nullptr, sqlite3_close_v2) {
  char* tmp_path;

  if (global_parser_file_db_path_.empty()) {
    tmp_path = getUserPkgParserDBPathUID(GetGlobalUID());
    global_parser_file_db_path_ = tmp_path;
    free(tmp_path);

    tmp_path = getUserPkgCertDBPath();
    cert_file_db_path_ = tmp_path;
    free(tmp_path);
  }

  tmp_path = getUserPkgParserDBPathUID(uid_);
  parser_file_db_path_ = tmp_path;
  free(tmp_path);

  parser_memory_db_path_ = "file:parserdb" +
      std::to_string(static_cast<int>(uid_)) + "?mode=memory&cache=shared";
}

DBHandleProvider& DBHandleProvider::GetInst(uid_t uid) {
  static std::mutex singleton_lock;
  std::unique_lock<std::mutex> u(singleton_lock);

  uid = ConvertUID(uid);
  auto& prov = provider_[uid];
  if (prov == nullptr)
    prov.reset(new DBHandleProvider(uid));

  return *prov;
}

bool DBHandleProvider::IsCrashedWriteRequest() {
  std::unique_lock<std::recursive_mutex> u(lock_);

  if (pid_list_.empty())
    return false;

  bool ret = true;
  LOG(DEBUG) << "Check process count : " << pid_list_.size();
  std::vector<pid_t> remove_pids;
  for (pid_t pid : pid_list_) {
    std::string status_path = "/proc/" + std::to_string(pid) + "/status";

    int fd = open(status_path.c_str(), O_RDONLY);
    if (fd < 0) {
      LOG(ERROR) << "Process is crashed : " << pid;
      remove_pids.push_back(pid);
    } else {
      ret = false;
      close(fd);
    }
  }

  for (pid_t pid : remove_pids)
    pid_list_.erase(pid);

  return ret;
}

std::vector<std::pair<std::string, uid_t>> DBHandleProvider::GetParserDBPath(
    pid_t pid, bool write) {
  std::unique_lock<std::recursive_mutex> u(lock_);
  std::vector<std::pair<std::string, uid_t>> db_path_list;

  if (is_memory_ != is_memory_global_)
    is_memory_global_ ? SetMemoryMode(pid) : UnsetMemoryMode(pid);

  if (IsMemoryDBActive(pid, write)) {
    if (uid_ > REGULAR_USER)
      db_path_list.emplace_back(std::make_pair(parser_memory_db_path_, uid_));
    db_path_list.emplace_back(
        std::make_pair(global_parser_memory_db_path, GetGlobalUID()));
  } else {
    if (uid_ > REGULAR_USER)
      db_path_list.emplace_back(std::make_pair(parser_file_db_path_, uid_));
    db_path_list.emplace_back(
        std::make_pair(global_parser_file_db_path_, GetGlobalUID()));
  }

  if (db_path_list.size() == 1) {
    LOG(DEBUG) << "global db path : " << db_path_list[0].first;
  } else {
    LOG(DEBUG) << "local db path : " << db_path_list[0].first;
    LOG(DEBUG) << "global db path : " << db_path_list[1].first;
  }

  return db_path_list;
}

std::string DBHandleProvider::GetCertDBPath(pid_t pid, bool write) {
  std::unique_lock<std::recursive_mutex> u(lock_);
  if (is_memory_ != is_memory_global_)
    is_memory_global_ ?
        SetMemoryMode(pid) : UnsetMemoryMode(is_memory_global_);

  if (IsMemoryDBActive(pid, write))
    return cert_memory_db_path;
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
    LOG(ERROR) << "Failed to open memory DB " << ret << ": " << memorydb_path;
    return nullptr;
  }

  ret = sqlite3_open_v2(filedb_path.c_str(), &filedb,
      SQLITE_OPEN_READONLY, nullptr);
  if (ret != SQLITE_OK) {
    LOG(ERROR) << "Failed to open file DB " << ret << ": " << filedb_path;
    sqlite3_close_v2(memorydb);
    return nullptr;
  }

  sqlite3_backup* backup = sqlite3_backup_init(memorydb, "main",
      filedb, "main");
  if (backup == nullptr) {
    LOG(ERROR) << "Failed to backup for memory DB";
    sqlite3_close_v2(memorydb);
    sqlite3_close_v2(filedb);
    return nullptr;
  }

  sqlite3_backup_step(backup, -1);
  sqlite3_backup_finish(backup);
  sqlite3_close_v2(filedb);
  return memorydb;
}

void DBHandleProvider::SetMemoryMode(pid_t pid) {
  std::unique_lock<std::recursive_mutex> u(lock_);
  if (is_memory_global_ && is_memory_)
    return;

  sqlite3* parser_db = GetMemoryDBHandle(parser_file_db_path_,
      parser_memory_db_path_);
  if (parser_db != nullptr)
    parser_memory_db_handle_.reset(parser_db);

  if (is_memory_ == is_memory_global_) {  /* first call */
    sqlite3* global_parser_file_db = GetMemoryDBHandle(
        global_parser_file_db_path_, global_parser_memory_db_path);
    if (global_parser_file_db)
      global_parser_memory_db_handle_.reset(global_parser_file_db);
    sqlite3* cert_db = GetMemoryDBHandle(cert_file_db_path_,
        cert_memory_db_path);
    if (cert_db != nullptr)
      cert_memory_db_handle_.reset(cert_db);

    if (pid_list_.find(pid) == pid_list_.end())
      pid_list_.insert(pid);
  }

  is_memory_ = true;
  is_memory_global_ = true;
  LOG(DEBUG) << "Set Memory mode : Memory";
}

void DBHandleProvider::UnsetMemoryMode(pid_t pid) {
  std::unique_lock<std::recursive_mutex> u(lock_);
  if (!is_memory_global_ && !is_memory_)
    return;

  parser_memory_db_handle_.reset(nullptr);
  cert_memory_db_handle_.reset(nullptr);
  global_parser_memory_db_handle_.reset(nullptr);

  auto it = pid_list_.find(pid);
  if (it != pid_list_.end())
    pid_list_.erase(it);
  else
    LOG(ERROR) << "Given pid is not exists in pid list : " << pid;

  is_memory_ = false;
  is_memory_global_ = false;
  LOG(DEBUG) << "Set Memory mode : File";
}

bool DBHandleProvider::IsMemoryDBActive(pid_t pid, bool write) {
  return (is_memory_ && pid_list_.find(pid) == pid_list_.end() && !write);
}

}  // namespace database
}  // namespace pkgmgr_server
