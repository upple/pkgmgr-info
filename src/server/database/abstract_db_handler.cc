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

#include "abstract_db_handler.hh"

#include <gio/gio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/types.h>
#include <tzplatform_config.h>

#include <string>
#include <vector>

#include "db_handle_provider.hh"
#include "utils/logging.hh"

#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

namespace {

constexpr useconds_t BUSY_WAITING_USEC = (1000000 / 10 / 2); /* 0.05 sec */
constexpr int BUSY_WAITING_MAX = 100; /* wait for max 5 sec */

int __readdb_busy_handler(void *data, int count) {
  if (count < BUSY_WAITING_MAX) {
    usleep(BUSY_WAITING_USEC);
    return 1;
  } else {
    /* sqlite3_prepare_v2 will return SQLITE_BUSY */
    return 0;
  }
}

int __open_read_db(const char *path, sqlite3 **db) {
  int ret;

  ret = sqlite3_open_v2(path, db,
      SQLITE_OPEN_READONLY | SQLITE_OPEN_URI, NULL);
  if (ret != SQLITE_OK) {
    sqlite3_close_v2(*db);
    return ret;
  }

  ret = sqlite3_busy_handler(*db, __readdb_busy_handler, NULL);
  if (ret != SQLITE_OK) {
    LOG(ERROR) << "failed to register busy handler:" << sqlite3_errmsg(*db);
    sqlite3_close_v2(*db);
    return ret;
  }

  return ret;
}

constexpr const char RESOURCED_BUS_NAME[] = "org.tizen.resourced";
constexpr const char RESOURCED_PROC_PATH[] = "/Org/Tizen/ResourceD/Process";
constexpr const char RESOURCED_PROC_INTERFACE[] = "org.tizen.resourced.process";
constexpr const char RESOURCED_PROC_METHOD[] = "ProcExclude";

int __writedb_busy_handler(void *data, int count) {
  if (count < (BUSY_WAITING_MAX / 2)) {
    usleep(BUSY_WAITING_USEC);
    return 1;
  } else if (count < BUSY_WAITING_MAX) {
    usleep(BUSY_WAITING_USEC);
    return 1;
  } else {
    /* sqlite3_prepare_v2 will return SQLITE_BUSY */
    return 0;
  }
}

int __open_write_db(uid_t uid, const char* path,
    sqlite3** db) {
  int ret;

  ret = sqlite3_open_v2(path, db, SQLITE_OPEN_READWRITE, NULL);
  if (ret != SQLITE_OK) {
    sqlite3_close_v2(*db);
    return ret;
  }

  ret = sqlite3_busy_handler(*db, __writedb_busy_handler,
      reinterpret_cast<void*>(const_cast<char*>(path)));
  if (ret != SQLITE_OK) {
    LOG(ERROR) << "failed to register busy handler:" << sqlite3_errmsg(*db);
    sqlite3_close_v2(*db);
    return ret;
  }

  ret = sqlite3_exec(*db, "PRAGMA foreign_keys=ON", NULL, NULL, NULL);
  if (ret != SQLITE_OK) {
    LOG(ERROR) << "failed to enable foreign key support:"
        << sqlite3_errmsg(*db);
    sqlite3_close_v2(*db);
    return ret;
  }

  return ret;
}

int __open_create_db(uid_t uid, const char* path,
    sqlite3** db) {
  int ret;

  ret = sqlite3_open_v2(path, db,
      SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
  if (ret != SQLITE_OK) {
    sqlite3_close_v2(*db);
    return ret;
  }

  ret = sqlite3_busy_handler(*db, __writedb_busy_handler,
      reinterpret_cast<void*>(const_cast<char*>(path)));
  if (ret != SQLITE_OK) {
    LOG(ERROR) << "failed to register busy handler:" << sqlite3_errmsg(*db);
    sqlite3_close_v2(*db);
    return ret;
  }

  return ret;
}

static uid_t globaluser_uid = -1;

uid_t ConvertUID(uid_t uid) {
  if (uid < REGULAR_USER) {
    if (globaluser_uid == (uid_t)-1)
      globaluser_uid = tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);

    return globaluser_uid;
  } else {
    return uid;
  }
}

}  // namespace

namespace pkgmgr_server {
namespace database {

std::shared_mutex AbstractDBHandler::lock_;

AbstractDBHandler::~AbstractDBHandler() {
  for (auto& db_handle : db_handle_list_)
    sqlite3_close_v2(db_handle.first);
}

std::vector<std::pair<std::string, uid_t>> AbstractDBHandler::GetDBPath() {
  std::vector<std::pair<std::string, uid_t>> db_path;
  if (db_type_ == pkgmgr_common::DBType::DB_TYPE_FILE_PKGDB)
    db_path = DBHandleProvider::GetInst(uid_).GetParserDBPath(pid_,
        op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_WRITE);
  else if (db_type_ == pkgmgr_common::DBType::DB_TYPE_FILE_CERTDB)
    db_path.emplace_back(
        std::make_pair(DBHandleProvider::GetInst(uid_).GetCertDBPath(pid_,
            op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_WRITE),
            uid_));

  return db_path;
}

bool AbstractDBHandler::Connect() {
  if (db_type_ == pkgmgr_common::DBType::DB_TYPE_NONE ||
      op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_NONE) {
    LOG(ERROR) << "Invalid parameter";
    return false;
  }

  auto dbpath_list = GetDBPath();
  sqlite3* db;
  for (auto& dbpath : dbpath_list) {
    int ret = 0;
    if (op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_READ) {
      ret = __open_read_db(dbpath.first.c_str(), &db);
    } else if (
        op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_WRITE) {
      if (ConvertUID(dbpath.second) != ConvertUID(uid_))
        continue;
      ret = __open_write_db(uid_, dbpath.first.c_str(), &db);
    } else {
      if (ConvertUID(dbpath.second) != ConvertUID(uid_))
        continue;

      if (access(dbpath.first.c_str(), F_OK) != -1) {
        LOG(ERROR) << "Database for user " << uid_ << " is already exists";
        return false;
      }
      ret = __open_create_db(uid_, dbpath.first.c_str(), &db);
    }

    if (ret != SQLITE_OK)
      return false;

    db_handle_list_.emplace_back(std::make_pair(db, dbpath.second));
  }

  return true;
}

void AbstractDBHandler::ClearDBHandle() {
  for (const auto& db_handle : db_handle_list_)
    sqlite3_close_v2(db_handle.first);

  db_handle_list_.clear();
}

std::vector<std::pair<sqlite3*, uid_t>> AbstractDBHandler::GetConnection() {
  return db_handle_list_;
}

void AbstractDBHandler::SetOpType(pkgmgr_common::DBOperationType type) {
  op_type_ = type;
}

const std::string& AbstractDBHandler::GetLocale() {
  return locale_;
}

int AbstractDBHandler::GetPID() {
  return pid_;
}

uid_t AbstractDBHandler::GetUID() {
  return uid_;
}

void AbstractDBHandler::SetLocale(std::string locale) {
  locale_ = std::move(locale);
}

void AbstractDBHandler::SetDBType(pkgmgr_common::DBType type) {
  db_type_ = type;
}

pkgmgr_common::DBOperationType AbstractDBHandler::GetOpType() {
  return op_type_;
}

uid_t AbstractDBHandler::GetDefaultUser() {
  static uid_t default_user = tzplatform_getuid(TZ_SYS_DEFAULT_USER);

  return default_user;
}

}  // namespace database
}  // namespace pkgmgr_server
