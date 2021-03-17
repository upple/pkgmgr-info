/*
 * Copyright (c) 2000 - 2017 Samsung Electronics Co., Ltd. All rights reserved.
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

#include <fcntl.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/smack.h>
#include <sys/sysmacros.h>
#include <linux/limits.h>
#include <unistd.h>
#include <pwd.h>

#include <glib.h>
#include <gio/gio.h>
#include <sqlite3.h>

#include <tzplatform_config.h>
#include <system_info.h>

#include "pkgmgr-info.h"
#include "pkgmgrinfo_basic.h"
#include "pkgmgr_parser.h"
#include "pkgmgr_parser_db_queries.h"
#include "pkgmgr_parser_debug.h"
#include "pkgmgr_parser_internal.h"
#include "manager/pkginfo_manager.h"

#ifndef OWNER_ROOT
#define OWNER_ROOT 0
#endif
#ifndef GLOBAL_USER
#define GLOBAL_USER tzplatform_getuid(TZ_SYS_GLOBALAPP_USER)
#endif
#ifndef APPFW_USER
#define APPFW_USER "app_fw"
#endif

#define BUFSIZE 4096

#define LDPI "ldpi"
#define MDPI "mdpi"
#define HDPI "hdpi"
#define XHDPI "xhdpi"
#define XXHDPI "xxhdpi"

#define LDPI_MIN 0
#define LDPI_MAX 240
#define MDPI_MIN 241
#define MDPI_MAX 300
#define HDPI_MIN 301
#define HDPI_MAX 380
#define XHDPI_MIN 381
#define XHDPI_MAX 480
#define XXHDPI_MIN 481
#define XXHDPI_MAX 600

/* app background category value */
#define APP_BG_CATEGORY_USER_DISABLE_FALSE_VAL 0x00000
#define APP_BG_CATEGORY_USER_DISABLE_TRUE_VAL  0x00001
#define APP_BG_CATEGORY_MEDIA_VAL              0x00002
#define APP_BG_CATEGORY_DOWNLOAD_VAL           0x00004
#define APP_BG_CATEGORY_BGNETWORK_VAL          0x00008
#define APP_BG_CATEGORY_LOCATION_VAL           0x00010
#define APP_BG_CATEGORY_SENSOR_VAL             0x00020
#define APP_BG_CATEGORY_IOTCOMM_VAL            0x00040
#define APP_BG_CATEGORY_SYSTEM_VAL             0x00080

#define APP_BG_CATEGORY_USER_DISABLE_FALSE_STR "enable"
#define APP_BG_CATEGORY_USER_DISABLE_TRUE_STR  "disable"
#define APP_BG_CATEGORY_MEDIA_STR              "media"
#define APP_BG_CATEGORY_DOWNLOAD_STR           "download"
#define APP_BG_CATEGORY_BGNETWORK_STR          "background-network"
#define APP_BG_CATEGORY_LOCATION_STR           "location"
#define APP_BG_CATEGORY_SENSOR_STR             "sensor"
#define APP_BG_CATEGORY_IOTCOMM_STR            "iot-communication"
#define APP_BG_CATEGORY_SYSTEM                 "system"

#define REGULAR_USER 5000
static inline uid_t __getuid(void)
{
	uid_t uid = getuid();

	if (uid < REGULAR_USER)
		return tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
	else
		return uid;
}

#define __BEGIN_TRANSACTION(db)                                                \
do {                                                                           \
	if (sqlite3_exec(db, "BEGIN DEFERRED", NULL, NULL, NULL) !=           \
			SQLITE_OK) {                                           \
		_LOGE("begin transaction failed: %s", sqlite3_errmsg(db));     \
		return PM_PARSER_R_ERROR;                                      \
	}                                                                      \
} while (0)                                                                    \

#define __DO_TRANSACTION(db, func)                                             \
do {                                                                           \
	if (func) {                                                            \
		_LOGE("transaction failed: %s, rollback", sqlite3_errmsg(db)); \
		if (sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL) !=          \
				SQLITE_OK)                                     \
			_LOGE("roll back transaction failed: %s",              \
					sqlite3_errmsg(db));                   \
		return PM_PARSER_R_ERROR;                                      \
	}                                                                      \
} while (0)                                                                    \

#define __END_TRANSACTION(db)                                                  \
do {                                                                           \
	if (sqlite3_exec(db, "COMMIT", NULL, NULL, NULL) !=                    \
			SQLITE_OK) {                                           \
		_LOGE("commit failed: %s, rollback", sqlite3_errmsg(db));      \
		if (sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL) !=          \
				SQLITE_OK)                                     \
			_LOGE("roll back transaction failed: %s",              \
					sqlite3_errmsg(db));                   \
		return PM_PARSER_R_ERROR;                                      \
	}                                                                      \
} while (0)                                                                    \

static const char *__get_parser_db_path(uid_t uid)
{
	char buf[PATH_MAX];
	const char *path;

	if (uid == GLOBAL_USER || uid == OWNER_ROOT) {
		path = tzplatform_mkpath(TZ_SYS_DB, ".pkgmgr_parser.db");
	} else {
		snprintf(buf, sizeof(buf), "user/%d/.pkgmgr_parser.db", uid);
		path = tzplatform_mkpath(TZ_SYS_DB, buf);
	}

	return path;
}

static const char *__get_cert_db_path(void)
{
	return tzplatform_mkpath(TZ_SYS_DB, ".pkgmgr_cert.db");
}

#define DB_VERSION_PATH SYSCONFDIR "/package-manager/pkg_db_version.txt"
static int __set_db_version(sqlite3 *db)
{
	int ret;
	FILE *fp = NULL;
	char version[PKG_STRING_LEN_MAX] = { 0 };
	char *query = NULL;

	fp = fopen(DB_VERSION_PATH, "r");
	retvm_if(fp == NULL, -1, "Failed to open db version file");
	if (fgets(version, sizeof(version), fp) == NULL) {
		_LOGE("Failed to get version information");
		fclose(fp);
		return -1;
	}
	fclose(fp);

	query = sqlite3_mprintf("PRAGMA user_version=%Q", version);
	if (!query) {
		_LOGE("Out of memory");
		return -1;
	}

	ret = sqlite3_exec(db, query, NULL, NULL, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("exec failed: %s", sqlite3_errmsg(db));
		sqlite3_free(query);
		return -1;
	}
	sqlite3_free(query);

	return 0;
}

/* TODO: Do not labeling directly */
#define DB_LABEL "User::Home"
#define SET_SMACK_LABEL(x)                                                     \
do {                                                                           \
	if (smack_setlabel((x), DB_LABEL, SMACK_LABEL_ACCESS))                 \
		_LOGE("failed chsmack -a %s %s", DB_LABEL, x);                 \
	else                                                                   \
		_LOGD("chsmack -a %s %s", DB_LABEL, x);                        \
} while (0)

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

#define RESOURCED_BUS_NAME "org.tizen.resourced"
#define RESOURCED_PROC_PATH "/Org/Tizen/ResourceD/Process"
#define RESOURCED_PROC_INTERFACE "org.tizen.resourced.process"
#define RESOURCED_PROC_METHOD "ProcExclude"
// This should be removed when the client server structure is complete
static void __send_wakeup_signal_to_resourced(pid_t pid)
{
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

// This should be removed when the client server structure is complete
static void __check_db_lock(const char *dbpath)
{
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

#define BUSY_WAITING_USEC (1000000 / 10 / 2) /* 0.05 sec */
#define BUSY_WAITING_MAX 100 /* wait for max 5 sec */

// This should be removed when the client server structure is complete
static int __db_busy_handler(void *data, int count)
{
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

API int pkgmgr_parser_initialize_parser_db(uid_t uid)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	dbpath = __get_parser_db_path(uid);
	if (access(dbpath, F_OK) != -1) {
		_LOGE("Manifest db for user %d is already exists", uid);
		return PM_PARSER_R_ERROR;
	}

	ret = sqlite3_open_v2(dbpath, &db,
			SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		sqlite3_close_v2(db);
		return PM_PARSER_R_ERROR;
	}

	ret = sqlite3_busy_handler(db, __db_busy_handler, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("failed to register busy handler: %s",
				sqlite3_errmsg(db));
		sqlite3_close_v2(db);
		return ret;
	}

	if (__initialize_db(db, dbpath, uid)) {
		sqlite3_close_v2(db);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_initialize_cert_db(void)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	dbpath = __get_cert_db_path();
	if (access(dbpath, F_OK) != -1) {
		_LOGE("Cert db is already exists");
		return PM_PARSER_R_ERROR;
	}

	ret = sqlite3_open_v2(dbpath, &db,
			SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		sqlite3_close_v2(db);
		return PM_PARSER_R_ERROR;
	}

	ret = sqlite3_busy_handler(db, __db_busy_handler, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("failed to register busy handler: %s",
				sqlite3_errmsg(db));
		sqlite3_close_v2(db);
		return ret;
	}

	if (__initialize_db(db, dbpath, GLOBAL_USER)) {
		sqlite3_close_v2(db);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_create_and_initialize_db(uid_t uid)
{
	int ret;
	struct passwd pwd;
	struct passwd *result;
	char buf[BUFSIZE];

	ret = getpwnam_r(APPFW_USER, &pwd, buf, sizeof(buf), &result);
	if (result == NULL) {
		if (ret == 0)
			_LOGE("no such user: %s", APPFW_USER);
		else
			_LOGE("getpwnam_r failed: %d", errno);
		return PM_PARSER_R_ERROR;
	}

	if (getuid() != OWNER_ROOT && getuid() != pwd.pw_uid) {
		_LOGE("Only root or app_fw user is allowed");
		return PM_PARSER_R_EINVAL;
	}

	if (pkgmgr_parser_initialize_parser_db(uid))
		return PM_PARSER_R_ERROR;

	if (uid == OWNER_ROOT || uid == GLOBAL_USER)
		if (pkgmgr_parser_initialize_cert_db())
			return PM_PARSER_R_ERROR;

	return PM_PARSER_R_OK;
}

/* TODO: move to installer */

/* TODO: refactor inserting localized info */

static int __insert_package_plugin_execution_info(
		manifest_x *mfx, uid_t uid)
{
	GList *tmp;
	plugin_x *plugin;
	char **queries = NULL;
	int idx = 0;
	int i = 0;

	if (!mfx->plugin)
		return PM_PARSER_R_OK;

	queries = calloc(g_list_length(mfx->plugin), sizeof (char *));
	if (queries == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	for (tmp = mfx->plugin; tmp; tmp = tmp->next) {
		plugin = (plugin_x *)tmp->data;
		if (plugin == NULL)
			continue;

		queries[idx] = sqlite3_mprintf("INSERT INTO package_plugin_info "
				"(pkgid, appid, plugin_type, plugin_name) "
				"VALUES (%Q, %Q, %Q, %Q)",
				plugin->pkgid, plugin->appid,
				plugin->plugin_type, plugin->plugin_name);
		if (queries[idx] == NULL) {
			_LOGE("Out of memory");
			for (i = 0; i < idx; ++i)
				sqlite3_free(queries[i]);
			free(queries);
			return PM_PARSER_R_ERROR;
		}

		idx++;
	}

	if (_parser_execute_write_queries((const char **)queries, idx, uid) < 0) {
		_LOGE("Fail to write to db");
		for (i = 0; i < idx; ++i)
			sqlite3_free(queries[i]);
		free(queries);
		return PM_PARSER_R_ERROR;
	}

	for (i = 0; i < idx; ++i)
		sqlite3_free(queries[i]);
	free(queries);

	return PM_PARSER_R_OK;
}

static int __delete_package_plugin_execution_info(const char *pkgid, uid_t uid)
{
	char *query = NULL;

	query = sqlite3_mprintf(
			"DELETE FROM package_plugin_info WHERE pkgid=%Q", pkgid);
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_insert_manifest_info_in_usr_db(manifest_x *mfx, uid_t uid)
{
	if (_parser_insert_manifest_info(mfx, uid) < 0) {
		_LOGE("Fail to insert manifest uid[%d]", uid);
		return PM_PARSER_R_ERROR;
	}

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_insert_manifest_info_in_db(manifest_x *mfx)
{
	return pkgmgr_parser_insert_manifest_info_in_usr_db(mfx, __getuid());
}

API int pkgmgr_parser_delete_manifest_info_from_usr_db(manifest_x *mfx,
	uid_t uid)
{
	if (_parser_delete_manifest_info(mfx, uid) < 0) {
		_LOGE("Fail to update manifest uid[%d]", uid);
		return PM_PARSER_R_ERROR;
	}

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_delete_manifest_info_from_db(manifest_x *mfx)
{
	return pkgmgr_parser_delete_manifest_info_from_usr_db(mfx, __getuid());
}

API int pkgmgr_parser_update_manifest_info_in_usr_db(manifest_x *mfx, uid_t uid)
{
	if (_parser_update_manifest_info(mfx, uid) < 0) {
		_LOGE("Fail to update manifest uid[%d]", uid);
		return PM_PARSER_R_ERROR;
	}

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_manifest_info_in_db(manifest_x *mfx)
{
	return pkgmgr_parser_update_manifest_info_in_usr_db(mfx, __getuid());
}

API int pkgmgr_parser_update_global_app_disable_for_uid_info_in_db(
		const char *appid, uid_t uid, int is_disable)
{
	// TODO: construct query at here and send it to server
	char *query = NULL;

	query = sqlite3_mprintf("INSERT OR REPLACE INTO package_app_info_for_uid ("
			"  app_id, uid, is_disabled, is_splash_screen_enabled) "
			"VALUES (%Q, %u, %Q,"
			"  (SELECT app_splash_screen_display FROM package_app_info"
			"   WHERE app_id=%Q))", appid, uid,
			(is_disable ? "true" : "false"), appid);
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_app_disable_info_in_usr_db(const char *appid,
		uid_t uid, int is_disable)
{
	char *query = NULL;

	query = sqlite3_mprintf("UPDATE package_app_info SET app_disable=%Q "
		"WHERE app_id=%Q", (is_disable ? "true" : "false"), appid);
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_app_disable_info_in_db(const char *appid,
		int is_disable)
{
	return pkgmgr_parser_update_app_disable_info_in_usr_db(appid,
			__getuid(), is_disable);
}

API int pkgmgr_parser_update_pkg_disable_info_in_usr_db(const char *pkgid,
		uid_t uid, int is_disable)
{
	char *query = NULL;

	query = sqlite3_mprintf("UPDATE package_info SET package_disable=%Q "
			"WHERE package=%Q", (is_disable ? "true" : "false"), pkgid);
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_pkg_disable_info_in_db(const char *pkgid,
		int is_disable)
{
	return pkgmgr_parser_update_pkg_disable_info_in_usr_db(pkgid,
			__getuid(), is_disable);
}

API int pkgmgr_parser_update_global_app_splash_screen_display_info_in_usr_db(
		const char *appid, uid_t uid, int flag)
{
	char *query = NULL;

	query = sqlite3_mprintf("INSERT OR REPLACE INTO package_app_info_for_uid("
		"  app_id, uid, is_splash_screen_enabled) "
		"VALUES (%Q, %u, %Q)", appid, uid, (flag == 1 ? "true" : "false"));
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_app_splash_screen_display_info_in_usr_db(
		const char *appid, uid_t uid, int flag)
{
	char *query = NULL;

	query = sqlite3_mprintf("UPDATE package_app_info SET app_splash_screen_display=%Q "
		"WHERE app_id=%Q", (flag == 1 ? "true" : "false"), appid);
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_app_splash_screen_display_info_in_db(
		const char *appid, int flag)
{
	return pkgmgr_parser_update_app_splash_screen_display_info_in_usr_db(
			appid, __getuid(), flag);
}

API int pkgmgr_parser_update_app_label_info_in_usr_db(const char *appid,
		uid_t uid, const char *label)
{
	char *query = NULL;

	query = sqlite3_mprintf("UPDATE package_app_localized_info SET app_label=%Q "
		"WHERE app_id=%Q AND app_label IS NOT NULL", label, appid);
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_app_label_info_in_db(const char *appid,
		const char *label)
{
	return pkgmgr_parser_update_app_label_info_in_usr_db(appid, __getuid(),
			label);
}

API int pkgmgr_parser_update_app_icon_info_in_usr_db(const char *appid,
		uid_t uid, const char *icon_path)
{
	char *query = NULL;

	query = sqlite3_mprintf("UPDATE package_app_localized_info SET app_icon=%Q "
		"WHERE app_id=%Q AND app_icon IS NOT NULL", icon_path, appid);
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_app_icon_info_in_db(const char *appid,
		const char *icon_path)
{
	return pkgmgr_parser_update_app_icon_info_in_usr_db(appid, __getuid(),
			icon_path);
}

API int pkgmgr_parser_update_tep_info_in_usr_db(const char *pkgid,
		const char *tep_path, uid_t uid)
{
	char *query = NULL;

	query = sqlite3_mprintf("UPDATE package_info SET package_tep_name=%Q "
		"WHERE package=%Q", tep_path, pkgid);
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_tep_info_in_db(const char *pkgid,
		const char *tep_path)
{
	return pkgmgr_parser_update_tep_info_in_usr_db(pkgid, tep_path,
			__getuid());
}

static int __convert_update_type(pkgmgrinfo_updateinfo_update_type type,
		const char **update_type)
{
	if (type == PMINFO_UPDATEINFO_NONE)
		*update_type = PMINFO_UPDATEINFO_TYPE_NONE;
	else if (type == PMINFO_UPDATEINFO_FORCE)
		*update_type = PMINFO_UPDATEINFO_TYPE_FORCE;
	else if (type == PMINFO_UPDATEINFO_OPTIONAL)
		*update_type = PMINFO_UPDATEINFO_TYPE_OPTIONAL;
	else
		return -1;
	return 0;
}

static int __register_pkg_update_info(updateinfo_x *info,
		const char *update_type, uid_t uid)
{
	char *query = NULL;

	query = sqlite3_mprintf("UPDATE package_update_info "
		"SET update_version=%Q, update_type=%Q "
		"WHERE package=%Q", info->version, update_type, info->pkgid);
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_register_pkg_update_info_in_usr_db(
		pkgmgrinfo_updateinfo_h handle, uid_t uid)
{
	int ret;
	updateinfo_x *update_info;
	updateinfo_x *prev_update_info;
	pkgmgrinfo_updateinfo_h prev_update_handle;
	pkgmgrinfo_pkginfo_h pkginfo;
	pkgmgrinfo_version_compare_type compare_result;
	bool is_global_pkg;
	const char *update_type;

	if (handle == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	update_info = (updateinfo_x *)handle;
	if (update_info->pkgid == NULL || update_info->version == NULL)
		return PM_PARSER_R_EINVAL;
	if (__convert_update_type(update_info->type, &update_type) != 0)
		return PM_PARSER_R_EINVAL;

	ret = pkgmgrinfo_updateinfo_get_usr_updateinfo(update_info->pkgid,
			&prev_update_handle, uid);
	if (ret != PMINFO_R_OK)
		return PM_PARSER_R_ERROR;

	prev_update_info = (updateinfo_x *)prev_update_handle;
	ret = pkgmgrinfo_compare_package_version(update_info->version,
			prev_update_info->version, &compare_result);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_updateinfo_destroy(prev_update_handle);
		return PM_PARSER_R_ERROR;
	}

	if (compare_result == PMINFO_VERSION_SAME &&
			prev_update_info->type == PMINFO_UPDATEINFO_NONE) {
		_LOGI("Given update info version[%s] of pkgid[%s] "
				"will be ignored",
				update_info->version, update_info->pkgid);
		pkgmgrinfo_updateinfo_destroy(prev_update_handle);
		return PM_PARSER_R_OK;
	}
	pkgmgrinfo_updateinfo_destroy(prev_update_handle);

	ret = pkgmgrinfo_pkginfo_get_usr_pkginfo(update_info->pkgid, uid,
			&pkginfo);
	if (ret != PMINFO_R_OK)
		return PM_PARSER_R_ERROR;

	ret = pkgmgrinfo_pkginfo_is_global(pkginfo, &is_global_pkg);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_pkginfo_destroy_pkginfo(pkginfo);
		return PM_PARSER_R_ERROR;
	}
	pkgmgrinfo_pkginfo_destroy_pkginfo(pkginfo);

	return __register_pkg_update_info(update_info, update_type, uid);
}

API int pkgmgr_parser_register_pkg_update_info_in_db(
		pkgmgrinfo_updateinfo_h handle)
{
	return pkgmgr_parser_register_pkg_update_info_in_usr_db(handle,
			__getuid());
}

static int __unregister_pkg_update_info(const char *pkgid, uid_t uid)
{
	char *query = NULL;

	query = sqlite3_mprintf("UPDATE package_update_info "
		"SET update_type='none' WHERE package=%Q", pkgid);
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_unregister_pkg_update_info_in_usr_db(const char *pkgid,
		uid_t uid)
{
	int ret;
	pkgmgrinfo_pkginfo_h pkginfo;
	bool is_global_pkg;
	uid_t target_uid;

	if (pkgid == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	ret = pkgmgrinfo_pkginfo_get_usr_pkginfo(pkgid, uid, &pkginfo);
	if (ret != PMINFO_R_OK)
		return PM_PARSER_R_EINVAL;

	ret = pkgmgrinfo_pkginfo_is_global(pkginfo, &is_global_pkg);
	pkgmgrinfo_pkginfo_destroy_pkginfo(pkginfo);
	if (ret != PMINFO_R_OK)
		return PM_PARSER_R_ERROR;

	target_uid = is_global_pkg ? GLOBAL_USER : uid;

	// TODO: what we do with is_global_pkg?
	return __unregister_pkg_update_info(pkgid, target_uid);
}

API int pkgmgr_parser_unregister_pkg_update_info_in_db(const char *pkgid)
{
	return pkgmgr_parser_unregister_pkg_update_info_in_usr_db(pkgid,
			__getuid());
}

API int pkgmgr_parser_unregister_all_pkg_update_info_in_usr_db(uid_t uid)
{
	char *query = NULL;

	query = sqlite3_mprintf("UPDATE package_update_info "
			"SET update_type='none'");
	if (query == NULL) {
		_LOGE("Out of memory");
		return PM_PARSER_R_ERROR;
	}

	if (_parser_execute_write_query(query, uid) < 0) {
		_LOGE("Fail to write to db");
		sqlite3_free(query);
		return PM_PARSER_R_ERROR;
	}
	sqlite3_free(query);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_unregister_all_pkg_update_info_in_db(void)
{
	return pkgmgr_parser_unregister_all_pkg_update_info_in_usr_db(
			__getuid());
}

API int pkgmgr_parser_register_pkg_plugin_info_in_usr_db(
		manifest_x *mfx, uid_t uid)
{
	return __insert_package_plugin_execution_info(mfx, uid);
}

API int pkgmgr_parser_register_pkg_plugin_info_in_db(manifest_x *mfx)
{
	return pkgmgr_parser_register_pkg_plugin_info_in_usr_db(mfx, __getuid());
}

API int pkgmgr_parser_update_pkg_plugin_info_in_usr_db(
		manifest_x *mfx, uid_t uid)
{
	// TODO: construct query and send to server
	int ret;

	ret = __delete_package_plugin_execution_info(mfx->package, uid);
	if (ret != PM_PARSER_R_OK)
		return ret;
	ret = __insert_package_plugin_execution_info(mfx, uid);
	if (ret != PM_PARSER_R_OK)
		return ret;

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_pkg_plugin_info_in_db(manifest_x *mfx)
{
	return pkgmgr_parser_update_pkg_plugin_info_in_usr_db(mfx, __getuid());
}

API int pkgmgr_parser_unregister_pkg_plugin_info_in_usr_db(
		const char *pkgid, uid_t uid)
{
	return __delete_package_plugin_execution_info(pkgid, uid);
}

API int pkgmgr_parser_unregister_pkg_plugin_info_in_db(const char *pkgid)
{
	return pkgmgr_parser_unregister_pkg_plugin_info_in_usr_db(pkgid, __getuid());
}

API int pkgmgr_parser_clear_cache_usr_memory_db(uid_t uid)
{
	return _parser_clear_cache_memory_db(uid);
}

API int pkgmgr_parser_clear_cache_memory_db(void)
{
	return pkgmgr_parser_clear_cache_usr_memory_db(__getuid());
}
