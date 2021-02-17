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

#include <stdlib.h>
#include <tzplatform_config.h>

#include <string>

#include "pkgmgr-info.h"
#include "pkgmgrinfo_private.h"

namespace {

const char kMemoryDBPrefix[] = "file:memdb_";
const char kMemoryDBPostFix[] = "?mode=memory&cache=shared";

uid_t ConvertUID(uid_t uid) {
  if (uid < REGULAR_USER)
    return tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
  else
    return uid;
}

}  // namespace

namespace pkgmgr_common {
namespace database {

AbstractDBHandler::AbstractDBHandler(uid_t uid) { uid_ = uid; }

AbstractDBHandler::~AbstractDBHandler() {
  // Is this necessary?
  sqlite3_close(db_);
}

std::string AbstractDBHandler::GetDBPath() {
  std::string db_path;
  if (db_type_ == DB_TYPE_MEMORY_PKGDB) {
    db_path += kMemoryDBPrefix;
    db_path += std::to_string(ConvertUID(uid_));
    db_path += kMemoryDBPostFix;
  } else if (db_type_ == DB_TYPE_FILE_PKGDB) {
    char* tmp_dbpath = getUserPkgParserDBPathUID(uid_);
    if (!tmp_dbpath)
      return "";
    db_path = tmp_dbpath;
    free(tmp_dbpath);
  } else if (db_type_ == DB_TYPE_FILE_CERTDB) {
    char *tmp_dbpath = getUserPkgCertDBPath();
    if (!tmp_dbpath)
      return "";
    db_path = tmp_dbpath;
    free(tmp_dbpath);
  }

  return db_path;
}

bool AbstractDBHandler::Connect() {
  if (db_type_ == DB_TYPE_NONE || op_type_ == OPERATION_TYPE_NONE) {
    // error log
    return false;
  }
  std::string db_path = GetDBPath();
  int flag = 0;
  if (op_type_ == OPERATION_TYPE_READ)
    flag = SQLITE_OPEN_READONLY;
  else
    flag = SQLITE_OPEN_READWRITE;

  int ret = __open_db(db_path.c_str(), &db_, flag);
  if (ret != SQLITE_OK) {
    // error log
    return false;
  }
  return true;
}

sqlite3* AbstractDBHandler::GetConnection() { return db_; }

void AbstractDBHandler::SetOpType(OperationType type) {
  op_type_ = type;
}

std::string AbstractDBHandler::GetLocale() { return locale_; }

void AbstractDBHandler::SetLocale(const std::string& locale) {
  locale_ = locale;
}

void AbstractDBHandler::SetDBType(DBType type) { db_type_ = type; }

}  // namespace database
}  // namespace pkgmgr_common
