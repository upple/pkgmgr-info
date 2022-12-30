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

#include <database.hpp>
#include "db_handle_provider.hh"
#include "utils/logging.hh"

#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

namespace {

constexpr useconds_t BUSY_WAITING_USEC = (1000000 / 10 / 2); /* 0.05 sec */
constexpr int BUSY_WAITING_MAX = 100; /* wait for max 5 sec */

bool ReadDbBusyHandler(int count) {
  if (count < BUSY_WAITING_MAX) {
    usleep(BUSY_WAITING_USEC);
    return true;
  } else {
    return false;
  }
}

tizen_base::Database OpenReadDb(const std::string& path) {
  tizen_base::Database db(path.c_str(), SQLITE_OPEN_READONLY | SQLITE_OPEN_URI,
      ReadDbBusyHandler);

  return db;
}

constexpr const char RESOURCED_BUS_NAME[] = "org.tizen.resourced";
constexpr const char RESOURCED_PROC_PATH[] = "/Org/Tizen/ResourceD/Process";
constexpr const char RESOURCED_PROC_INTERFACE[] = "org.tizen.resourced.process";
constexpr const char RESOURCED_PROC_METHOD[] = "ProcExclude";

bool WriteDbBusyHandler(int count) {
  if (count < (BUSY_WAITING_MAX / 2)) {
    usleep(BUSY_WAITING_USEC);
    return true;
  } else if (count < BUSY_WAITING_MAX) {
    usleep(BUSY_WAITING_USEC);
    return true;
  } else {
    return false;
  }
}

tizen_base::Database OpenWriteDb(uid_t uid, const std::string& path) {
  tizen_base::Database db(path.c_str(), SQLITE_OPEN_READWRITE,
      WriteDbBusyHandler);
  db.OneStepExec({ "PRAGMA foreign_keys=ON" });

  return db;
}

tizen_base::Database OpenCreateDb(uid_t uid, const std::string& path) {
  tizen_base::Database db(path.c_str(), SQLITE_OPEN_READWRITE |
      SQLITE_OPEN_CREATE, WriteDbBusyHandler);

  return db;
}

uid_t ConvertUID(uid_t uid) {
  static uid_t globaluser_uid = -1;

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

AbstractDBHandler::~AbstractDBHandler() = default;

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

  try {
    for (const auto& [path, uid] : dbpath_list) {
      if (op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_READ) {
        db_handle_list_.emplace_back(OpenReadDb(path), uid);
      } else if (
          op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_WRITE) {
        if (ConvertUID(uid) != ConvertUID(uid_))
          continue;
        db_handle_list_.emplace_back(OpenWriteDb(uid_, path), uid);
      } else {
        if (ConvertUID(uid) != ConvertUID(uid_))
          continue;

        if (access(path.c_str(), F_OK) != -1) {
          LOG(ERROR) << "Database for user " << uid_ << " is already exists";
          return false;
        }

        db_handle_list_.emplace_back(OpenCreateDb(uid_, path), uid);
      }
    }
  } catch (const tizen_base::DbException& e) {
    LOG(ERROR) << e.msg();
    return false;
  }

  return true;
}

void AbstractDBHandler::ClearDBHandle() {
  db_handle_list_.clear();
}

const std::vector<std::pair<tizen_base::Database, uid_t>>&
    AbstractDBHandler::GetConnection() {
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
