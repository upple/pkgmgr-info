/*
* Copyright (c) 2023 Samsung Electronics Co., Ltd All Rights Reserved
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

#include <fcntl.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/smack.h>
#include <pwd.h>
#include <gio/gio.h>
#include <sqlite3.h>
#include <pkgmgr_parser_db_queries.h>
#include <system_info.h>

#include <fstream>
#include <string_view>

#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_debug.h"

namespace {

constexpr const char DB_LABEL[] = "User::Home";
constexpr const char APPFW_USER[] = "app_fw";
constexpr const int OWNER_ROOT = 0;
constexpr const char DB_VERSION_PATH[] =
    SYSCONFDIR "/package-manager/pkg_db_version.txt";
constexpr const char DB_VERSION_PATH_UNIT_TEST[] =
    "./pkg_db_version.txt";
bool IsUnitTest;

void SetSmackLabel(const char* x) {
  if (smack_setlabel(x, DB_LABEL, SMACK_LABEL_ACCESS))
    _LOGE("failed chsmack -a %s %s", DB_LABEL, x);
  else
    _LOGD("chsmack -a %s %s", DB_LABEL, x);
}

const char* GetVersionPath() {
  if (IsUnitTest)
    return DB_VERSION_PATH_UNIT_TEST;
  return DB_VERSION_PATH;
}

const char* GetCertDbPath() {
  return tzplatform_mkpath(TZ_SYS_DB, ".pkgmgr_cert.db");
}

int SetDbPermission(const char* path, uid_t uid) {
  int fd;
  const char *files[2];
  char journal_file[BUFSIZE];
  struct stat sb;
  mode_t mode;
  struct passwd pwd;
  struct passwd *result;
  char buf[BUFSIZE];
  int ret;
  int i;

  if (getuid() != OWNER_ROOT)
    return 0;

  if (uid == OWNER_ROOT || uid == GLOBAL_USER) {
    ret = getpwnam_r(APPFW_USER, &pwd, buf, sizeof(buf), &result);
    if (result == nullptr) {
      if (ret == 0)
        _LOGE("no such user: %d", uid);
      else
        _LOGE("getpwuid_r failed: %d", errno);
      return -1;
    }
    uid = pwd.pw_uid;
  }

  snprintf(journal_file, sizeof(journal_file), "%s-journal", path);
  files[0] = path;
  files[1] = journal_file;

  ret = getpwuid_r(uid, &pwd, buf, sizeof(buf), &result);
  if (result == nullptr) {
    if (ret == 0)
      _LOGE("no such user: %d", uid);
    else
      _LOGE("getpwuid_r failed: %d", errno);
    return -1;
  }

  for (i = 0; i < 2; i++) {
    fd = open(files[i], O_RDONLY);
    if (fd == -1) {
      _LOGE("open %s failed: %d", files[i], errno);
      return -1;
    }
    ret = fstat(fd, &sb);
    if (ret == -1) {
      _LOGE("stat %s failed: %d", files[i], errno);
      close(fd);
      return -1;
    }
    if (S_ISLNK(sb.st_mode)) {
      _LOGE("%s is symlink!", files[i]);
      close(fd);
      return -1;
    }
    ret = fchown(fd, uid, pwd.pw_gid);
    if (ret == -1) {
      _LOGE("fchown %s failed: %d", files[i], errno);
      close(fd);
      return -1;
    }

    mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH;
    if (!strcmp(path, GetCertDbPath()))
      mode |= S_IWOTH;
    ret = fchmod(fd, mode);
    if (ret == -1) {
      _LOGD("fchmod %s failed: %d", files[i], errno);
      close(fd);
      return -1;
    }
    close(fd);
    SetSmackLabel(files[i]);
  }

  return 0;
}

int SetDbVersion(const tizen_base::Database& db) {
  std::ifstream file(GetVersionPath(), std::fstream::in);
  if (!static_cast<bool>(file)) {
    _LOGE("Failed to open db version file: %s", GetVersionPath());
    return -1;
  }

  std::string version;
  std::getline(file, version);
  if (version.empty()) {
    _LOGE("Failed to get version information");
    return -1;
  }

  std::string sql = "PRAGMA user_version=" + version;
  try {
    db.OneStepExec({ std::move(sql) });
  } catch (const tizen_base::DbException& e) {
    _LOGE("OneStepExec failed: %s", e.msg());
    return -1;
  }

  return 0;
}

int CreateTables(const tizen_base::Database& db, const char** queries) {
  try {
    for (int i = 0; queries[i] != nullptr; i++)
      db.OneStepExec({ queries[i] });
  } catch (const tizen_base::DbException& e) {
    _LOGE("OneStepExec failed: %s", e.msg());
    return -1;
  }

  return 0;
}

int InitDb(const tizen_base::Database& db, std::string_view dbpath,
    uid_t uid) {
  const char** queries;

  if (SetDbVersion(db))
    return -1;

  if (dbpath.rfind(".pkgmgr_parser.db") != std::string::npos) {
    queries = PARSER_INIT_QUERIES;
  } else if (dbpath.rfind(".pkgmgr_cert.db") != std::string::npos) {
    queries = CERT_INIT_QUERIES;
  } else {
    _LOGE("unexpected dbpath: %s", dbpath.data());
    return -1;
  }

  auto guard = db.CreateTransactionGuard();

  if (CreateTables(db, queries) != 0)
    return -1;

  guard.Commit();
  if (SetDbPermission(dbpath.data(), uid))
    _LOGE("failed to set db permission");

  return 0;
}

}  // namespace

namespace pkgmgr_server::internal {

void SetEnableUnitTest(bool enable) {
  IsUnitTest = enable;
}

int InitializeDb(const tizen_base::Database& db, uid_t uid) {
  const char* dbpath = sqlite3_db_filename(db.GetRaw(), "main");
  if (dbpath == nullptr) {
    _LOGE("Fail to get db filename");
    return -1;
  }

  return InitDb(db, dbpath, uid);
}

}  // namespace pkgmgr_server::internal
