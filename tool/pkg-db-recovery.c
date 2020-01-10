/*
 * Copyright (c) 2000 - 2017 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact: Junghyun Yeon <jungh.yeon@samsung.com>,
 * Jongmyeong Ko <jongmyeong.ko@samsung.com>, Sangyoon Jang <s89.jang@samsung.com>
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
 *
 */

#define _GNU_SOURCE

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <glib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <pwd.h>
#include <unistd.h>

#include <dlog.h>
#include <sqlite3.h>
#include <tzplatform_config.h>

#include <pkgmgr_parser_db.h>

#ifdef LOG_TAG
#undef LOG_TAG
#endif

#define LOG_TAG "PKG_DB_RECOVERY"

#ifndef APPFW_USER
#define APPFW_USER "app_fw"
#endif
#ifndef OWNER_ROOT
#define OWNER_ROOT 0
#endif
#define REGULAR_USER 5000
#define MAX_QUERY_LEN	4096
#define BUFSIZE 4096

#define PKGMGR_PARSER_DB_FILE tzplatform_mkpath(TZ_SYS_DB, ".pkgmgr_parser.db")
#define PKGMGR_CERT_DB_FILE tzplatform_mkpath(TZ_SYS_DB, ".pkgmgr_cert.db")
#define NEED_RECOVERY_FILE tzplatform_mkpath(TZ_SYS_DB, ".need_pkg_recovery")

#define GLOBAL_USER tzplatform_getuid(TZ_SYS_GLOBALAPP_USER)

typedef struct user_info {
	uid_t uid;
	char *db_path;
} user_info;

static GList *user_info_list;

static char *__get_dbpath(uid_t uid)
{
	const char *db_path;
	char path[PATH_MAX];

	db_path = tzplatform_getenv(TZ_SYS_DB);
	if (db_path == NULL) {
		LOGE("Failed to get TZ_SYS_DB path");
		return NULL;
	}

	snprintf(path, sizeof(path), "%s/user/%d/.pkgmgr_parser.db", db_path, uid);
	return strdup(path);
}

#define BUSY_WAITING_USEC (1000000 / 10 / 2) /* 0.05 sec */
#define BUSY_WAITING_MAX 100 /* wait for max 5 sec */
static int __db_busy_handler(void *data, int count)
{
	if (count < BUSY_WAITING_MAX) {
		usleep(BUSY_WAITING_USEC);
		return 1;
	} else {
		/* sqlite3_prepare_v2 will return SQLITE_BUSY */
		return 0;
	}
}

static bool __check_aborted(uid_t uid)
{
	char buf[BUFSIZE];

	snprintf(buf, sizeof(buf), "%s_%d", NEED_RECOVERY_FILE, uid);
	if (access(buf, F_OK) == 0) {
		return true;
	} else {
		if (errno != ENOENT)
			LOGE("failed to access %s, errno: %d", buf, errno);
		return false;
	}
}

static void __create_need_to_recovery_file(uid_t uid)
{
	int fd;
	char buf[BUFSIZE];

	snprintf(buf, sizeof(buf), "%s_%d", NEED_RECOVERY_FILE, uid);
	fd = open(buf, O_CREAT | O_WRONLY, S_IRWXU);
	if (fd == -1)
		LOGE("failed to create file: %s, errno: %d", buf, errno);
	else
		close(fd);
}

static void __remove_need_to_recovery_file(uid_t uid)
{
	char buf[BUFSIZE];

	snprintf(buf, sizeof(buf), "%s_%d", NEED_RECOVERY_FILE, uid);
	if (unlink(buf))
		LOGE("failed to remove file: %s, errno: %d", buf, errno);
}

static bool __integrity_check(const char *db_path)
{
	int ret = -1;
	sqlite3_stmt *stmt = NULL;
	const char *check_result;
	static const char integrity_check_query[] =
			"PRAGMA integrity_check";
	sqlite3 *db;

	ret = sqlite3_open_v2(db_path, &db,
			SQLITE_OPEN_READWRITE, NULL);
	if (ret != SQLITE_OK) {
		LOGE("Failed to open db");
		sqlite3_close_v2(db);
		return false;
	}

	ret = sqlite3_busy_handler(db, __db_busy_handler, NULL);
	if (ret != SQLITE_OK) {
		LOGE("failed to register busy handler: %s",
				sqlite3_errmsg(db));
		sqlite3_close_v2(db);
		return ret;
	}

	ret = sqlite3_prepare_v2(db, integrity_check_query,
			strlen(integrity_check_query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		LOGE("Failed to check integrity_check : %s", sqlite3_errmsg(db));
		goto err;
	}

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_ROW) {
		LOGE("Failed to check integrity db :%s", sqlite3_errmsg(db));
		goto err;
	}

	check_result = (const char *)sqlite3_column_text(stmt, 0);
	if (!check_result) {
		LOGE("Failed to check integrity db :%s", sqlite3_errmsg(db));
		goto err;
	}

	if (strcasecmp(check_result, "ok") != 0) {
		LOGE("db corrupted :%s", db_path);
		goto err;
	}

	sqlite3_finalize(stmt);
	sqlite3_close(db);
	return true;

err:
	sqlite3_finalize(stmt);
	sqlite3_close(db);
	return false;
}

static bool __change_owner(const char *files[2], uid_t uid)
{
	int ret;
	int i;
	int fd;
	struct passwd pwd;
	struct passwd *result;
	char buf[BUFSIZE];
	struct stat sb;
	mode_t mode;

	if (uid == OWNER_ROOT) {
		ret = getpwnam_r(APPFW_USER, &pwd, buf, sizeof(buf), &result);
		if (result == NULL) {
			if (ret == 0)
				LOGE("no such user: %d", uid);
			else
				LOGE("getpwnam_r failed: %d", errno);
			return false;
		}
		uid = pwd.pw_uid;
	}

	ret = getpwuid_r(uid, &pwd, buf, sizeof(buf), &result);
	if (result == NULL) {
		if (ret == 0)
			LOGE("no such user: %d", uid);
		else
			LOGE("getpwuid_r failed: %d", errno);
		return false;
	}

	for (i = 0; i < 2; i++) {
		fd = open(files[i], O_RDONLY);
		if (fd == -1) {
			LOGE("open %s failed: %d", files[i], errno);
			return false;
		}
		ret = fstat(fd, &sb);
		if (ret == -1) {
			LOGE("stat %s failed: %d", files[i], errno);
			close(fd);
			return false;
		}
		if (S_ISLNK(sb.st_mode)) {
			LOGE("%s is symlink!", files[i]);
			close(fd);
			return false;
		}
		ret = fchown(fd, uid, pwd.pw_gid);
		if (ret == -1) {
			LOGE("fchown %s failed: %d", files[i], errno);
			close(fd);
			return false;
		}

		mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH;
		if (strstr(files[0], PKGMGR_CERT_DB_FILE) != NULL)
			mode |= S_IWOTH;
		ret = fchmod(fd, mode);
		if (ret == -1) {
			LOGE("fchmod %s failed: %d", files[i], errno);
			close(fd);
			return false;;
		}
		close(fd);
	}

	return true;
}

static void __change_permission(uid_t uid)
{
	const char *files[2];
	char *parser_dbpath = NULL;
	char journal_file[PATH_MAX];
	GList *tmp_list;
	user_info *tmp_info;

	if (uid < REGULAR_USER) {
		files[0] = PKGMGR_PARSER_DB_FILE;
		snprintf(journal_file, sizeof(journal_file),
				"%s-journal", PKGMGR_PARSER_DB_FILE);
		files[1] = journal_file;

		if (!__change_owner(files, uid)) {
			LOGE("Failed to change ownership");
			return;
		}

		files[0] = PKGMGR_CERT_DB_FILE;
		snprintf(journal_file, sizeof(journal_file),
				"%s-journal", PKGMGR_CERT_DB_FILE);
		files[1] = journal_file;
		if (!__change_owner(files, uid)) {
			LOGE("Failed to change ownership");
			return;
		}
	} else {
		for (tmp_list = user_info_list; tmp_list != NULL;
				tmp_list = g_list_next(tmp_list)) {
			tmp_info = (user_info *)tmp_list->data;
			if (!tmp_info)
				continue;

			if (tmp_info->uid == uid) {
				parser_dbpath = tmp_info->db_path;
				break;
			}
		}
		files[0] = parser_dbpath;
		snprintf(journal_file, sizeof(journal_file),
				"%s-journal", parser_dbpath);
		files[1] = journal_file;

		if (!__change_owner(files, uid)) {
			LOGE("Failed to change ownership");
			return;
		}
	}
}

static void _xsystem(const char *argv[])
{
	int status = 0;
	pid_t pid;

	pid = fork();
	switch (pid) {
	case -1:
		perror("fork failed");
		return;
	case 0:
		/* child */
		execvp(argv[0], (char *const *)argv);
		_exit(-1);
	default:
		/* parent */
		break;
	}
	if (waitpid(pid, &status, 0) == -1) {
		perror("waitpid failed");
		return;
	}
	if (WIFSIGNALED(status)) {
		perror("signal");
		return;
	}
	if (!WIFEXITED(status)) {
		/* shouldn't happen */
		perror("should not happen");
		return;
	}
}

static void __create_db(uid_t uid)
{
	char uid_string[11];
	const char *create_db[] = { "/usr/bin/pkg-db-creator", uid_string, NULL};

	snprintf(uid_string, sizeof(uid_string), "%d", (int)uid);
	_xsystem(create_db);
}

static void __initdb(uid_t uid)
{
	char uid_string[11];
	const char *initdb_rw[] = { "/usr/bin/pkg_initdb",
			"--recover-db", "--uid", uid_string, "--keep-db", NULL};
	const char *initdb_ro[] =  { "/usr/bin/pkg_initdb",
			"--recover-db", "--keep-db", NULL};

	__create_need_to_recovery_file(uid);
	__create_db(uid);
	__change_permission(uid);
	snprintf(uid_string, sizeof(uid_string), "%d", (int)uid);
	_xsystem((uid > REGULAR_USER) ? initdb_rw : initdb_ro);
	__remove_need_to_recovery_file(uid);
}

static void __initdb_all()
{
	GList *tmp_list = NULL;
	user_info *tmp_info;
	__initdb(GLOBAL_USER);

	for (tmp_list = user_info_list;
			tmp_list != NULL; tmp_list = g_list_next(tmp_list)) {
		tmp_info = (user_info *)tmp_list->data;
		if (!tmp_info || tmp_info->uid < REGULAR_USER)
			continue;
		__initdb(tmp_info->uid);
	}
}

static void __check_user_db()
{
	GList *tmp_list = NULL;
	user_info *tmp_info;
	bool need_recovery = false;

	for (tmp_list = user_info_list;
			tmp_list != NULL; tmp_list = g_list_next(tmp_list)) {
		tmp_info = (user_info *)tmp_list->data;
		if (!tmp_info)
			continue;
		if (!__integrity_check(tmp_info->db_path)) {
			LOGE("User db for %d has corrupted", (int)tmp_info->uid);
			need_recovery = true;
		} else if (__check_aborted(tmp_info->uid)) {
			need_recovery = true;
		}

		if (need_recovery)
			__initdb(tmp_info->uid);
	}
}

static void _free_user_info(gpointer data)
{
	user_info *info = (user_info *)data;
	free(info->db_path);
	free(info);
}

static void _get_user_list()
{
	DIR *dir;
	struct dirent *ent;
	struct stat stats;
	char traverse_path[PATH_MAX];
	char abs_dirname[PATH_MAX];
	const char *db_path;
	int ret;
	uid_t uid;
	user_info *info;

	db_path = tzplatform_getenv(TZ_SYS_DB);
	if (db_path == NULL) {
		LOGE("Failed to get TZ_SYS_DB path");
		return;
	}

	snprintf(traverse_path, sizeof(traverse_path), "%s/user", db_path);
	dir = opendir(traverse_path);

	while ((ent = readdir(dir)) != NULL) {
		ret = snprintf(abs_dirname, PATH_MAX, "%s/%s", traverse_path,
			 ent->d_name);
		if (ret < 0 || ret > PATH_MAX) {
			LOGE("snprintf fail");
			closedir(dir);
			return;
		}

		ret = stat(abs_dirname, &stats);
		if (ret != 0) {
			LOGE("failed to stat: %d (%s)", errno, abs_dirname);
			continue;
		}

		if (!strcmp(".", ent->d_name) || !strcmp("..", ent->d_name) ||
				!S_ISDIR(stats.st_mode))
			continue;
		info = calloc(1, sizeof(user_info));
		if (!info) {
			closedir(dir);
			return;
		}

		uid = (uid_t)atoi(ent->d_name);
		if (!uid) {
			free(info);
			continue;
		}
		info->uid = uid;
		info->db_path = __get_dbpath(uid);
		user_info_list = g_list_append(user_info_list, info);
	}

	closedir(dir);
}

static void _check_db()
{
	int need_recovery = false;

	if (!__integrity_check(PKGMGR_CERT_DB_FILE)) {
		LOGE("Cert db corrupted. restore entire pkgmgr db");
		need_recovery = true;
	} else if (!__integrity_check(PKGMGR_PARSER_DB_FILE)) {
		LOGE("Global parser db corrupted. restore entire pkgmgr db");
		need_recovery = true;
	} else if (__check_aborted(GLOBAL_USER)) {
		LOGE("Previous recovery was aborted. restore entire pkgmgr db");
		need_recovery = true;
	}

	if (need_recovery) {
		__initdb_all();
		return;
	}

	__check_user_db();
}

int main(int argc, char *argv[])
{
	if ((int)getuid() > REGULAR_USER) {
		LOGE("This cmd is not allowed for regular user");
		return -1;
	}

	_get_user_list();
	_check_db();

	g_list_free_full(user_info_list, _free_user_info);
	return 0;
}
