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

int __open_read_db(const char *path, sqlite3 **db, int flags) {
  int ret;

  ret = sqlite3_open_v2(path, db, flags, NULL);
  if (ret != SQLITE_OK) {
    sqlite3_close_v2(*db);
    return ret;
  }

  ret = sqlite3_busy_handler(*db, __readdb_busy_handler, NULL);
  if (ret != SQLITE_OK) {
    _LOGE("failed to register busy handler: %s",
        sqlite3_errmsg(*db));
    sqlite3_close_v2(*db);
    return ret;
  }

  return ret;
}

constexpr const char RESOURCED_BUS_NAME[] = "org.tizen.resourced";
constexpr const char RESOURCED_PROC_PATH[] = "/Org/Tizen/ResourceD/Process";
constexpr const char RESOURCED_PROC_INTERFACE[] = "org.tizen.resourced.process";
constexpr const char RESOURCED_PROC_METHOD[] = "ProcExclude";

// This should be removed when the client server structure is complete
void __send_wakeup_signal_to_resourced(pid_t pid) {
  GError *error = NULL;
  GDBusConnection *conn;
  GDBusProxy *proxy;
  GVariant *reply;

  conn = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, &error);
  if (conn == NULL) {
    _LOGE("Failed to connect to dbus: %s", error->message);
    g_error_free(error);
    return;
  }

  proxy = g_dbus_proxy_new_sync(conn,
      G_DBUS_PROXY_FLAGS_DO_NOT_LOAD_PROPERTIES,
      NULL, RESOURCED_BUS_NAME,
      RESOURCED_PROC_PATH, RESOURCED_PROC_INTERFACE,
      NULL, &error);
  if (proxy == NULL) {
    _LOGE("failed to get proxy object: %s", error->message);
    g_error_free(error);
    g_object_unref(conn);
    return;
  }

  reply = g_dbus_proxy_call_sync(proxy, RESOURCED_PROC_METHOD,
      g_variant_new("(si)", "wakeup", pid),
      G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
  if (reply == NULL)
    _LOGE("failed to get reply from resourced");
  if (error) {
    _LOGE("failed to send request: %s", error->message);
    g_error_free(error);
  }

  g_object_unref(proxy);
  g_object_unref(conn);
}

void __check_db_lock(const char *dbpath) {
  FILE *fp;
  FILE *fp_cmdline;
  struct stat sb;
  char type[BUFSIZE];
  int pid;
  unsigned int maj;
  unsigned int min;
  unsigned long long ino;
  char cmdline[BUFSIZE];
  char name[BUFSIZE];
  size_t len;

  if (stat(dbpath, &sb) == -1) {
    _LOGE("get db file(%s) status failed: %d", dbpath, errno);
    return;
  }

  fp = fopen("/proc/locks", "r");
  if (fp == NULL) {
    _LOGE("Failed to open lock info: %d", errno);
    return;
  }

  while (fscanf(fp, "%*s %*s %*s %5s %d %x:%x:%llu %*s %*s",
        type, &pid, &maj, &min, &ino) != EOF) {
    if (maj != major(sb.st_dev) || min != minor(sb.st_dev) ||
        ino != sb.st_ino || pid == getpid() ||
        strcasecmp(type, "WRITE"))
      continue;

    snprintf(cmdline, sizeof(cmdline), "/proc/%d/cmdline", pid);
    fp_cmdline = fopen(cmdline, "r");
    name[0] = '\0';
    if (fp_cmdline != NULL) {
      len = fread(name, sizeof(char), sizeof(name) - 1,
          fp_cmdline);
      if (len > 0) {
        if (name[len - 1] == '\n')
          name[len - 1] = '\0';
        else
          name[len] = '\0';
      }
      fclose(fp_cmdline);
    }

    _LOGE("%s (%d) has lock on pkgmgr db(%s)!", name, pid, dbpath);
    __send_wakeup_signal_to_resourced(pid);
  }

  fclose(fp);
}

int __writedb_busy_handler(void *data, int count) {
  if (count < (BUSY_WAITING_MAX / 2)) {
    usleep(BUSY_WAITING_USEC);
    return 1;
  } else if (count == (BUSY_WAITING_MAX / 2)) {
    __check_db_lock((const char *)data);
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
    sqlite3** db, int flags) {
  int ret;

  ret = sqlite3_open_v2(path, db, flags, NULL);
  if (ret != SQLITE_OK) {
    sqlite3_close_v2(*db);
    return ret;
  }

  ret = sqlite3_busy_handler(*db, __writedb_busy_handler,
      reinterpret_cast<void*>(const_cast<char*>(path)));
  if (ret != SQLITE_OK) {
    _LOGE("failed to register busy handler: %s",
        sqlite3_errmsg(*db));
    sqlite3_close_v2(*db);
    return ret;
  }

  ret = sqlite3_exec(*db, "PRAGMA foreign_keys=ON", NULL, NULL, NULL);
  if (ret != SQLITE_OK) {
    _LOGE("failed to enable foreign key support: %s",
        sqlite3_errmsg(*db));
    sqlite3_close_v2(*db);
    return ret;
  }

  return ret;
}

int __open_create_db(uid_t uid, const char* path,
    sqlite3** db, int flags) {
  int ret;

  ret = sqlite3_open_v2(path, db, flags, NULL);
  if (ret != SQLITE_OK) {
    sqlite3_close_v2(*db);
    return ret;
  }

  ret = sqlite3_busy_handler(*db, __writedb_busy_handler,
      reinterpret_cast<void*>(const_cast<char*>(path)));
  if (ret != SQLITE_OK) {
    _LOGE("failed to register busy handler: %s",
        sqlite3_errmsg(*db));
    sqlite3_close_v2(*db);
    return ret;
  }

  return ret;
}

uid_t ConvertUID(uid_t uid) {
  if (uid < REGULAR_USER)
    return tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
  else
    return uid;
}

}  // namespace

namespace pkgmgr_server {
namespace database {

std::shared_timed_mutex AbstractDBHandler::lock_;

AbstractDBHandler::AbstractDBHandler(uid_t uid, int pid) {
  uid_ = uid;
  pid_ = pid;
}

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
            op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_WRITE), uid_));

  return db_path;
}

bool AbstractDBHandler::Connect() {
  if (db_type_ == pkgmgr_common::DBType::DB_TYPE_NONE || op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_NONE) {
    // error log
    return false;
  }
  auto dbpath_list = GetDBPath();
  int ret = 0;
  sqlite3* db;
  for (auto& dbpath : dbpath_list) {
    if (op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_READ) {
      ret = __open_read_db(dbpath.first.c_str(), &db, SQLITE_OPEN_READONLY |
          SQLITE_OPEN_URI);
    } else if (op_type_ == pkgmgr_common::DBOperationType::OPERATION_TYPE_WRITE) {
      if (ConvertUID(dbpath.second) != ConvertUID(uid_))
        continue;
      ret = __open_write_db(uid_, dbpath.first.c_str(), &db,
          SQLITE_OPEN_READWRITE);
    } else {
      if (ConvertUID(dbpath.second) != ConvertUID(uid_))
        continue;

      if (access(dbpath.first.c_str(), F_OK) != -1) {
        _LOGE("Database for user %d is already exists", uid_);
        return false;
      }
      ret = __open_create_db(uid_, dbpath.first.c_str(), &db,
          SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE);
    }

    if (ret != SQLITE_OK)
      return false;

    db_handle_list_.emplace_back(std::make_pair(db, dbpath.second));
  }

  return true;
}

void AbstractDBHandler::ClearDBHandle() {
  for (auto db_handle : db_handle_list_)
    sqlite3_close_v2(db_handle.first);

  db_handle_list_.clear();
}

std::vector<std::pair<sqlite3*, uid_t>> AbstractDBHandler::GetConnection() {
  return db_handle_list_;
}

void AbstractDBHandler::SetOpType(pkgmgr_common::DBOperationType type) {
  op_type_ = type;
}

const std::string& AbstractDBHandler::GetLocale() { return locale_; }

int AbstractDBHandler::GetPID() { return pid_; }

uid_t AbstractDBHandler::GetUID() { return uid_; }

void AbstractDBHandler::SetLocale(std::string locale) {
  locale_ = std::move(locale);
}

void AbstractDBHandler::SetDBType(pkgmgr_common::DBType type) { db_type_ = type; }

pkgmgr_common::DBOperationType AbstractDBHandler::GetOpType() {
  return op_type_;
}

}  // namespace database
}  // namespace pkgmgr_server
