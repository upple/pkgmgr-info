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

#define _GNU_SOURCE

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

#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_debug.h"


#ifndef OWNER_ROOT
#define OWNER_ROOT 0
#endif
#ifndef APPFW_USER
#define APPFW_USER "app_fw"
#endif

/* TODO: Do not labeling directly */
#define DB_LABEL "User::Home"
#define SET_SMACK_LABEL(x)                                                     \
do {                                                                           \
	if (smack_setlabel((x), DB_LABEL, SMACK_LABEL_ACCESS))                 \
		_LOGE("failed chsmack -a %s %s", DB_LABEL, x);                 \
	else                                                                   \
		_LOGD("chsmack -a %s %s", DB_LABEL, x);                        \
} while (0)

#define DB_VERSION_PATH SYSCONFDIR "/package-manager/pkg_db_version.txt"

static const char *__get_cert_db_path(void)
{
	return tzplatform_mkpath(TZ_SYS_DB, ".pkgmgr_cert.db");
}

static int __set_db_permission(const char *path, uid_t uid)
{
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
		if (result == NULL) {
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
	if (result == NULL) {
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
		if (!strcmp(path, __get_cert_db_path()))
			mode |= S_IWOTH;
		ret = fchmod(fd, mode);
		if (ret == -1) {
			_LOGD("fchmod %s failed: %d", files[i], errno);
			close(fd);
			return -1;
		}
		close(fd);
		SET_SMACK_LABEL(files[i]);
	}

	return 0;
}

static int __set_db_version(sqlite3 *db) {
	static const char query_raw[] = "PRAGMA user_version=%Q";
	int ret;
	FILE *fp = NULL;
	sqlite3_stmt *stmt;
	char version[PKG_STRING_LEN_MAX] = { 0 };
	char *query = NULL;

	fp = fopen(DB_VERSION_PATH, "r");
	if (fp == NULL) {
		_LOGE("Failed to open db version file");
		return -1;
	}

	if (fgets(version, sizeof(version), fp) == NULL) {
		_LOGE("Failed to get version information");
		fclose(fp);
		return -1;
	}
	fclose(fp);

	query = sqlite3_mprintf(query_raw, version);
	if (!query) {
		_LOGE("Out of memory");
		return -1;
	}

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	sqlite3_free(query);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("sqlite3_step failed: %d", ret);
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __create_tables(sqlite3 *db, const char **queries)
{
	int ret;
	int i;
	for (i = 0; queries[i] != NULL; i++) {
		ret = sqlite3_exec(db, queries[i], NULL, NULL, NULL);
		if (ret != SQLITE_OK) {
			_LOGE("exec failed: %s", sqlite3_errmsg(db));
			return -1;
		}
	}
	return 0;
}

static int __initialize_db(sqlite3 *db, const char *dbpath, uid_t uid)
{
	const char **queries;

	if (__set_db_version(db))
		return -1;

	if (strstr(dbpath, ".pkgmgr_parser.db")) {
		queries = PARSER_INIT_QUERIES;
	} else if (strstr(dbpath, ".pkgmgr_cert.db")) {
		queries = CERT_INIT_QUERIES;
	} else {
		_LOGE("unexpected dbpath: %s", dbpath);
		return -1;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __create_tables(db, queries));
	__END_TRANSACTION(db);

	if (__set_db_permission(dbpath, uid))
		_LOGE("failed to set db permission");

	return 0;
}

API int pkgmgr_parser_internal_initialize_db(sqlite3 *db, uid_t uid)
{
	const char *dbpath;

	dbpath = sqlite3_db_filename(db, "main");
	if (dbpath == NULL) {
		_LOGE("Fail to get db filename");
		return -1;
	}

	return __initialize_db(db, dbpath, uid);
}
