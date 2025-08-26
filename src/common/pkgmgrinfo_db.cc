/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd. All rights reserved.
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

#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <grp.h>
#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <tzplatform_config.h>
#include <unistd.h>

#include "manager/pkginfo_manager.h"
#include "pkgmgr-info.h"
#include "pkgmgr_parser.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

typedef int (*sqlite_query_callback)(void* data,
                                     int ncols,
                                     char** coltxt,
                                     char** colname);

static int _mkdir_for_user(const char* dir, uid_t uid, gid_t gid) {
  char* fullpath = strdup(dir);
  if (fullpath == nullptr)
    return -1;
  char* subpath = dirname(fullpath);
  if (strlen(subpath) > 1 && strcmp(subpath, fullpath) != 0) {
    int ret = _mkdir_for_user(fullpath, uid, gid);
    if (ret == -1) {
      free(fullpath);
      return ret;
    }
  }

  int ret = mkdir(dir, S_IRWXU | S_IRGRP | S_IXGRP | S_IXOTH);
  if (ret && errno != EEXIST) {
    free(fullpath);
    return ret;
  } else if (ret && errno == EEXIST) {
    free(fullpath);
    return 0;
  }

  if (getuid() == ROOT_UID) {
    char buf[1024];
    int fd = open(dir, O_RDONLY);
    if (fd == -1) {
      _LOGE("FAIL : open %s : %s", dir, strerror_r(errno, buf, sizeof(buf)));
      free(fullpath);
      return -1;
    }
    struct stat sb;
    ret = fstat(fd, &sb);
    if (ret == -1) {
      _LOGE("FAIL : fstat %s : %s", dir, strerror_r(errno, buf, sizeof(buf)));
      close(fd);
      free(fullpath);
      return -1;
    }
    if (S_ISLNK(sb.st_mode)) {
      _LOGE("FAIL : %s is symlink!", dir);
      close(fd);
      free(fullpath);
      return -1;
    }
    ret = fchown(fd, uid, gid);
    if (ret == -1) {
      _LOGE("FAIL : fchown %s %d.%d, because %s", dir, uid, gid,
            strerror_r(errno, buf, sizeof(buf)));
      close(fd);
      free(fullpath);
      return -1;
    }
    close(fd);
  }

  free(fullpath);

  return 0;
}

static char* _get_db_path(uid_t uid) {
  const char* db_path = tzplatform_getenv(TZ_SYS_DB);
  if (db_path == nullptr) {
    _LOGE("Failed to get TZ_SYS_DB path");
    return nullptr;
  }

  if (uid == GLOBAL_USER || uid == ROOT_UID)
    return strdup(db_path);

  char path[PATH_MAX];
  snprintf(path, sizeof(path), "%s/user/%d", db_path, uid);

  return strdup(path);
}

static gid_t _get_gid(const char* name) {
  char buf[BUFSIZE];
  struct group entry;
  struct group* ge;

  int ret = getgrnam_r(name, &entry, buf, sizeof(buf), &ge);
  if (ret || ge == nullptr) {
    _LOGE("fail to get gid of %s", name);
    return -1;
  }

  return entry.gr_gid;
}

API const char* getIconPath(uid_t uid, bool readonly) {
  const char* path = nullptr;
  uid_t uid_caller = getuid();
  gid_t gid = ROOT_UID;

  if (uid != GLOBAL_USER && uid != ROOT_UID) {
    _LOGD("not supported target user");
    return nullptr;
  }

  if (readonly)
    path = tzplatform_mkpath(TZ_SYS_RO_ICONS, "/");

  /* just allow certain users to create the icon directory if needed. */
  if (path &&
      (uid_caller == ROOT_UID || uid_caller == APPFW_UID || uid_caller == uid))
    _mkdir_for_user(path, uid, gid);

  return path;
}

API char* getUserPkgParserDBPath(void) {
  return getUserPkgParserDBPathUID(_getuid());
}

API char* getUserPkgParserDBPathUID(uid_t uid) {
  char* db_path = _get_db_path(uid);
  if (db_path == nullptr) {
    _LOGE("Failed to get db path %d", uid);
    return nullptr;
  }

  char pkgmgr_parser_db[PATH_MAX];
  snprintf(pkgmgr_parser_db, sizeof(pkgmgr_parser_db), "%s/.pkgmgr_parser.db",
           db_path);
  if (access(db_path, F_OK) != 0) {
    gid_t gid = ROOT_UID;
    if (uid != GLOBAL_USER && uid != ROOT_UID) {
      tzplatform_set_user(uid);
      gid = _get_gid(tzplatform_getenv(TZ_SYS_USER_GROUP));
      tzplatform_reset_user();
    }
    /* just allow certain users to create the dbspace directory if needed. */
    uid_t uid_caller = getuid();
    if (uid_caller == ROOT_UID || uid_caller == APPFW_UID)
      _mkdir_for_user(db_path, uid, gid);
  }
  free(db_path);

  return strdup(pkgmgr_parser_db);
}

API char* getUserPkgCertDBPath(void) {
  char* db_path = _get_db_path(GLOBAL_USER);
  char pkgmgr_cert_db[PATH_MAX];
  snprintf(pkgmgr_cert_db, sizeof(pkgmgr_cert_db), "%s/.pkgmgr_cert.db",
           db_path);
  free(db_path);

  return strdup(pkgmgr_cert_db);
}

API const char* getUserManifestPath(uid_t uid, bool readonly) {
  const char* path = nullptr;
  gid_t gid = ROOT_UID;

  if (uid != GLOBAL_USER && uid != ROOT_UID) {
    tzplatform_set_user(uid);
    path = tzplatform_mkpath(TZ_USER_PACKAGES, "/");
    gid = _get_gid(tzplatform_getenv(TZ_SYS_USER_GROUP));
    tzplatform_reset_user();
  } else {
    if (readonly)
      path = tzplatform_mkpath(TZ_SYS_RO_PACKAGES, "/");
    else
      path = tzplatform_mkpath(TZ_SYS_RW_PACKAGES, "/");
  }

  /* just allow certain users to create the icon directory if needed. */
  uid_t uid_caller = getuid();
  if (uid_caller == ROOT_UID || uid_caller == APPFW_UID || uid_caller == uid)
    _mkdir_for_user(path, uid, gid);

  return path;
}

API int pkgmgrinfo_pkginfo_set_usr_installed_storage(
    const char* pkgid,
    INSTALL_LOCATION location,
    const char* external_pkg_path,
    uid_t uid) {
  retvm_if(pkgid == nullptr, PMINFO_R_EINVAL, "pkgid is nullptr\n");
  return _pkginfo_set_usr_installed_storage(pkgid, location, external_pkg_path,
                                            uid);
}

API int pkgmgrinfo_pkginfo_set_installed_storage(
    const char* pkgid,
    INSTALL_LOCATION location,
    const char* external_pkg_path) {
  return pkgmgrinfo_pkginfo_set_usr_installed_storage(
      pkgid, location, external_pkg_path, _getuid());
}
