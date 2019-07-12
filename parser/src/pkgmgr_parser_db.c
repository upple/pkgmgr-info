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

#define DB_POSTFIX_SHM                         "-shm"
#define DB_POSTFIX_WAL                         "-wal"

#define REGULAR_USER 5000
static inline uid_t __getuid(void)
{
	uid_t uid = getuid();

	if (uid < REGULAR_USER)
		return tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
	else
		return uid;
}

static const char *__get_bool(char *value, bool is_true)
{
	if (value != NULL) {
		if (!strcmp(value, ""))
			return (is_true) ? "true" : "false";
		return value;
	}

	return (is_true) ? "true" : "false";
}

#define __BEGIN_TRANSACTION(db)                                                \
do {                                                                           \
	if (sqlite3_exec(db, "BEGIN DEFERRED", NULL, NULL, NULL) !=           \
			SQLITE_OK) {                                           \
		_LOGE("begin transaction failed: %s", sqlite3_errmsg(db));     \
		sqlite3_close_v2(db);                                          \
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
		sqlite3_close_v2(db);                                          \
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
		sqlite3_close_v2(db);                                          \
		return PM_PARSER_R_ERROR;                                      \
	}                                                                      \
} while (0)                                                                    \

#define __BIND_TEXT(db, stmt, i, text)                                         \
do {                                                                           \
	if (sqlite3_bind_text(stmt, i, text, -1, SQLITE_STATIC) != SQLITE_OK) {\
		_LOGE("bind error(index %d): %s", i, sqlite3_errmsg(db));      \
		sqlite3_finalize(stmt);                                        \
		return -1;                                                     \
	}                                                                      \
} while (0)

#define __BIND_INT(db, stmt, i, int)                                           \
do {                                                                           \
	if (sqlite3_bind_int(stmt, i, int) != SQLITE_OK) {                     \
		_LOGE("bind error(index %d): %s", i, sqlite3_errmsg(db));      \
		sqlite3_finalize(stmt);                                        \
		return -1;                                                     \
	}                                                                      \
} while (0)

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
	const char *files[3];
	char shm_file[BUFSIZE];
	char wal_file[BUFSIZE];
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

	snprintf(shm_file, sizeof(shm_file), "%s%s", path, DB_POSTFIX_SHM);
	snprintf(wal_file, sizeof(wal_file), "%s%s", path, DB_POSTFIX_WAL);
	files[0] = path;
	files[1] = shm_file;
	files[2] = wal_file;

	ret = getpwuid_r(uid, &pwd, buf, sizeof(buf), &result);
	if (result == NULL) {
		if (ret == 0)
			_LOGE("no such user: %d", uid);
		else
			_LOGE("getpwuid_r failed: %d", errno);
		return -1;
	}

	for (i = 0; i < 3; i++) {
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

static const char *parser_init_queries[] = {
	QUERY_CREATE_TABLE_PACKAGE_INFO,
	QUERY_CREATE_TABLE_PACKAGE_LOCALIZED_INFO,
	QUERY_CREATE_TABLE_PACKAGE_PRIVILEGE_INFO,
	QUERY_CREATE_TABLE_PACKAGE_APPDEFINED_PRIVILEGE_INFO,
	QUERY_CREATE_TABLE_PACKAGE_UPDATE_INFO,
	QUERY_CREATE_TABLE_PACKAGE_APP_INFO,
	QUERY_CREATE_TABLE_PACKAGE_APP_LOCALIZED_INFO,
	QUERY_CREATE_TABLE_PACKAGE_APP_APP_CONTROL,
	QUERY_CREATE_TABLE_PACKAGE_APP_APP_CONTROL_PRIVILEGE,
	QUERY_CREATE_TABLE_PACKAGE_APP_APP_CATEGORY,
	QUERY_CREATE_TABLE_PACKAGE_APP_APP_METADATA,
	QUERY_CREATE_TABLE_PACKAGE_APP_DATA_CONTROL,
	QUERY_CREATE_TABLE_PACKAGE_APP_DATA_CONTROL_PRIVILEGE,
	QUERY_CREATE_TABLE_PACKAGE_APP_INFO_FOR_UID,
	QUERY_CREATE_TRIGGER_UPDATE_PACKAGE_APP_INFO_FOR_UID,
	QUERY_CREATE_TABLE_PACKAGE_APP_SPLASH_SCREEN,
	QUERY_CREATE_TABLE_PACKAGE_DEPENDENCY_INFO,
	QUERY_CREATE_TABLE_PACKAGE_PLUGIN_INFO,
	NULL,
};

static const char *cert_init_queries[] = {
	QUERY_CREATE_TABLE_PACKAGE_CERT_INFO,
	QUERY_CREATE_TABLE_PACKAGE_CERT_INDEX_INFO,
	QUERY_CREATE_TRIGGER_UPDATE_CERT_INFO,
	QUERY_CREATE_TRIGGER_UPDATE_CERT_INFO2,
	QUERY_CREATE_TRIGGER_DELETE_CERT_INFO,
	QUERY_CREATE_TRIGGER_UPDATE_CERT_INDEX_INFO,
	NULL
};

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
	int persist_wal = 1;
	if (__set_db_version(db))
		return -1;

	int ret = sqlite3_exec(db, "PRAGMA journal_mode=WAL", NULL, NULL, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("failed to set wal mode: %s",
				sqlite3_errmsg(db));
		sqlite3_close_v2(db);
		return ret;
	}

	ret = sqlite3_file_control(db, NULL,
			SQLITE_FCNTL_PERSIST_WAL, &persist_wal);
	if (ret != SQLITE_OK) {
		_LOGE("failed to execute sqlite3_file_control: %s",
				sqlite3_errmsg(db));
		sqlite3_close_v2(db);
		return ret;
	}

	if (strstr(dbpath, ".pkgmgr_parser.db")) {
		queries = parser_init_queries;
	} else if (strstr(dbpath, ".pkgmgr_cert.db")) {
		queries = cert_init_queries;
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

static void __check_db_lock(const char *dbpath)
{
	FILE *fp;
	FILE *fp_cmdline;
	struct stat sb;
	char type[BUFSIZE];
	int pid;
	unsigned int maj;
	unsigned int min;
	ino_t ino;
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

	while (fscanf(fp, "%*s %*s %*s %5s %d %x:%x:%lu %*s %*s",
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
#define BUSY_WAITING_MAX 40 /* wait for max 2 sec */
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

static int _internal_callback(void *userdata, sqlite3 *db,
		const char *db_name, int page_num)
{
	int ret = sqlite3_wal_checkpoint_v2(db, NULL, SQLITE_CHECKPOINT_PASSIVE,
			NULL, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("failed to checkpoint: %s",
				sqlite3_errmsg(db));
		return SQLITE_ERROR;
	}
	return SQLITE_OK;
}

static int __open_db(uid_t uid, const char *path, sqlite3 **db, int flags)
{
	int ret;
	int persist_wal = 1;

	ret = sqlite3_open_v2(path, db, flags, NULL);
	if (ret != SQLITE_OK) {
		sqlite3_close_v2(*db);
		return ret;
	}

	ret = sqlite3_busy_handler(*db, __db_busy_handler, (void *)path);
	if (ret != SQLITE_OK) {
		_LOGE("failed to register busy handler: %s",
				sqlite3_errmsg(*db));
		sqlite3_close_v2(*db);
		return ret;
	}

	if (flags & SQLITE_OPEN_CREATE) {
		ret = __initialize_db(*db, path, uid);
		if (ret) {
			_LOGE("failed to initialize db: %s", path);
			sqlite3_close_v2(*db);
			return -1;
		}
	}

	sqlite3_wal_hook(*db, _internal_callback, NULL);

	ret = sqlite3_file_control(*db, NULL,
			SQLITE_FCNTL_PERSIST_WAL, &persist_wal);
	if (ret != SQLITE_OK) {
		_LOGE("failed to execute sqlite3_file_control: %s",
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


static int __convert_background_category(GList *category_list)
{
	int ret = 0;
	GList *tmp;
	char *category_data;

	if (category_list == NULL)
		return 0;

	for (tmp = category_list; tmp; tmp = tmp->next) {
		category_data = (char *)tmp->data;
		if (category_data == NULL)
			continue;
		if (!strcmp(category_data, APP_BG_CATEGORY_MEDIA_STR))
			ret |= APP_BG_CATEGORY_MEDIA_VAL;
		else if (!strcmp(category_data, APP_BG_CATEGORY_DOWNLOAD_STR))
			ret |= APP_BG_CATEGORY_DOWNLOAD_VAL;
		else if (!strcmp(category_data, APP_BG_CATEGORY_BGNETWORK_STR))
			ret |= APP_BG_CATEGORY_BGNETWORK_VAL;
		else if (!strcmp(category_data, APP_BG_CATEGORY_LOCATION_STR))
			ret |= APP_BG_CATEGORY_LOCATION_VAL;
		else if (!strcmp(category_data, APP_BG_CATEGORY_SENSOR_STR))
			ret |= APP_BG_CATEGORY_SENSOR_VAL;
		else if (!strcmp(category_data, APP_BG_CATEGORY_IOTCOMM_STR))
			ret |= APP_BG_CATEGORY_IOTCOMM_VAL;
		else if (!strcmp(category_data, APP_BG_CATEGORY_SYSTEM))
			ret |= APP_BG_CATEGORY_SYSTEM_VAL;
		else
			_LOGE("Unidentified category [%s]", category_data);
	}

	return ret;
}

#define EFFECTIVE_APPID_KEY "http://tizen.org/metadata/effective-appid"
static const char *__find_effective_appid(GList *metadata_list)
{
	GList *tmp;
	metadata_x *md;

	for (tmp = metadata_list; tmp; tmp = tmp->next) {
		md = (metadata_x *)tmp->data;
		if (md == NULL || md->key == NULL)
			continue;

		if (strcmp(md->key, EFFECTIVE_APPID_KEY) == 0) {
			if (md->value)
				return md->value;
		}
	}

	return NULL;
}

static int __insert_appcontrol_privilege_info(sqlite3 *db, const char *appid,
		appcontrol_x *ac)
{
	static const char query[] =
		"INSERT INTO package_app_app_control_privilege (app_id,"
		"  app_control, privilege) VALUES (?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	char app_control[BUFSIZE];
	GList *tmp;
	char *privilege;

	if (ac == NULL)
		return 0;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = ac->privileges; tmp; tmp = tmp->next) {
		privilege = (char *)tmp->data;
		if (privilege == NULL || !strlen(privilege))
			continue;

		idx = 1;
		snprintf(app_control, sizeof(app_control), "%s|%s|%s",
				ac->operation ? (strlen(ac->operation) > 0 ?
					ac->operation : "NULL") : "NULL",
				ac->uri ? (strlen(ac->uri) > 0 ?
					ac->uri : "NULL") : "NULL",
				ac->mime ? (strlen(ac->mime) > 0 ?
					ac->mime : "NULL") : "NULL");
		__BIND_TEXT(db, stmt, idx++, appid);
		__BIND_TEXT(db, stmt, idx++, app_control);
		__BIND_TEXT(db, stmt, idx++, privilege);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}

		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_appcontrol_info(sqlite3 *db, application_x *app)
{
	static const char query[] =
		"INSERT INTO package_app_app_control (app_id, app_control,"
		"  visibility, app_control_id) "
		"VALUES (?, ?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	char app_control[BUFSIZE];
	GList *tmp;
	appcontrol_x *ac;

	if (app->appcontrol == NULL)
		return 0;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = app->appcontrol; tmp; tmp = tmp->next) {
		ac = (appcontrol_x *)tmp->data;
		if (ac == NULL)
			continue;
		idx = 1;
		snprintf(app_control, sizeof(app_control), "%s|%s|%s",
				ac->operation ? (strlen(ac->operation) > 0 ?
					ac->operation : "NULL") : "NULL",
				ac->uri ? (strlen(ac->uri) > 0 ?
					ac->uri : "NULL") : "NULL",
				ac->mime ? (strlen(ac->mime) > 0 ?
					ac->mime : "NULL") : "NULL");
		__BIND_TEXT(db, stmt, idx++, app->appid);
		__BIND_TEXT(db, stmt, idx++, app_control);
		__BIND_TEXT(db, stmt, idx++, ac->visibility);
		__BIND_TEXT(db, stmt, idx++, ac->id);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}

		if (__insert_appcontrol_privilege_info(db, app->appid, ac)) {
			sqlite3_finalize(stmt);
			return -1;
		}

		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_category_info(sqlite3 *db, application_x *app)
{
	static const char query[] =
		"INSERT INTO package_app_app_category (app_id, category) "
		"VALUES (?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	const char *category;

	if (app->category == NULL)
		return 0;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = app->category; tmp; tmp = tmp->next) {
		category = (const char *)tmp->data;
		if (category == NULL)
			continue;
		idx = 1;
		__BIND_TEXT(db, stmt, idx++, app->appid);
		__BIND_TEXT(db, stmt, idx++, category);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}

		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_metadata_info(sqlite3 *db, application_x *app)
{
	static const char query[] =
		"INSERT INTO package_app_app_metadata (app_id,"
		"  md_key, md_value) VALUES (?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	metadata_x *md;

	if (app->metadata == NULL)
		return 0;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = app->metadata; tmp; tmp = tmp->next) {
		md = (metadata_x *)tmp->data;
		if (md == NULL)
			continue;
		idx = 1;
		__BIND_TEXT(db, stmt, idx++, app->appid);
		__BIND_TEXT(db, stmt, idx++, md->key);
		__BIND_TEXT(db, stmt, idx++, md->value);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}

		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_app_data_control_privilege_info(sqlite3 *db,
		datacontrol_x *datacontrol)
{
	static const char query[] =
		"INSERT INTO package_app_data_control_privilege (providerid,"
		"  privilege, type) VALUES (?, ?, ?)";

	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *privileges;
	char *priv;

	if (datacontrol == NULL)
		return 0;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (privileges = datacontrol->privileges; privileges;
			privileges = privileges->next) {
		priv = (char *)privileges->data;
		if (priv == NULL)
			continue;

		idx = 1;
		__BIND_TEXT(db, stmt, idx++, datacontrol->providerid);
		__BIND_TEXT(db, stmt, idx++, priv);
		__BIND_TEXT(db, stmt, idx++, datacontrol->type);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}

		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);
	return 0;
}

static int __insert_datacontrol_info(sqlite3 *db, application_x *app)
{
	static const char query[] =
		"INSERT INTO package_app_data_control (app_id, providerid,"
		"  access, type, trusted) VALUES (?, ?, ?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	datacontrol_x *dc;

	if (app->datacontrol == NULL)
		return 0;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = app->datacontrol; tmp; tmp = tmp->next) {
		dc = (datacontrol_x *)tmp->data;
		if (dc == NULL)
			continue;
		idx = 1;
		__BIND_TEXT(db, stmt, idx++, app->appid);
		__BIND_TEXT(db, stmt, idx++, dc->providerid);
		__BIND_TEXT(db, stmt, idx++, dc->access);
		__BIND_TEXT(db, stmt, idx++, dc->type);
		__BIND_TEXT(db, stmt, idx++, dc->trusted);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}

		if (dc->privileges &&
				__insert_app_data_control_privilege_info(db, dc)) {
			sqlite3_finalize(stmt);
			return -1;
		}

		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	return 0;
}

/* TODO: move to installer */
static int __check_dpi(const char *dpi_char, int dpi_int)
{
	if (dpi_char == NULL)
		return -1;

	if (strcasecmp(dpi_char, LDPI) == 0) {
		if (dpi_int >= LDPI_MIN && dpi_int <= LDPI_MAX)
			return 0;
		else
			return -1;
	} else if (strcasecmp(dpi_char, MDPI) == 0) {
		if (dpi_int >= MDPI_MIN && dpi_int <= MDPI_MAX)
			return 0;
		else
			return -1;
	} else if (strcasecmp(dpi_char, HDPI) == 0) {
		if (dpi_int >= HDPI_MIN && dpi_int <= HDPI_MAX)
			return 0;
		else
			return -1;
	} else if (strcasecmp(dpi_char, XHDPI) == 0) {
		if (dpi_int >= XHDPI_MIN && dpi_int <= XHDPI_MAX)
			return 0;
		else
			return -1;
	} else if (strcasecmp(dpi_char, XXHDPI) == 0) {
		if (dpi_int >= XXHDPI_MIN && dpi_int <= XXHDPI_MAX)
			return 0;
		else
			return -1;
	} else
		return -1;
}

static gint __compare_splashscreen_with_orientation_dpi(gconstpointer a,
		gconstpointer b)
{
	splashscreen_x *ss = (splashscreen_x *)a;
	const char *orientation = (const char *)b;
	int dpi = -1;
	int ret;

	if (ss->operation || ss->dpi == NULL)
		return -1;

	ret = system_info_get_platform_int(
			"http://tizen.org/feature/screen.dpi", &dpi);
	if (ret != SYSTEM_INFO_ERROR_NONE)
		return -1;

	if (strcasecmp(ss->orientation, orientation) == 0 &&
			__check_dpi(ss->dpi, dpi) == 0)
		return 0;

	return -1;
}

static gint __compare_splashscreen_with_orientation(gconstpointer a,
		gconstpointer b)
{
	splashscreen_x *ss = (splashscreen_x *)a;
	const char *orientation = (const char *)b;

	if (ss->operation || ss->dpi)
		return -1;

	if (strcasecmp(ss->orientation, orientation) == 0)
		return 0;

	return -1;
}

static splashscreen_x *__find_default_splashscreen(GList *splashscreens,
		const char *orientation)
{
	GList *tmp;

	tmp = g_list_find_custom(splashscreens, orientation,
			(GCompareFunc)
			__compare_splashscreen_with_orientation_dpi);
	if (tmp)
		return (splashscreen_x *)tmp->data;

	tmp = g_list_find_custom(splashscreens, orientation,
			(GCompareFunc)__compare_splashscreen_with_orientation);
	if (tmp)
		return (splashscreen_x *)tmp->data;

	return NULL;
}

static void __find_appcontrol_splashscreen_with_dpi(gpointer data,
		gpointer user_data)
{
	splashscreen_x *ss = (splashscreen_x *)data;
	GList **list = (GList **)user_data;
	int dpi = -1;
	int ret;

	if (ss->operation == NULL || ss->dpi == NULL)
		return;

	ret = system_info_get_platform_int(
			"http://tizen.org/feature/screen.dpi", &dpi);
	if (ret != SYSTEM_INFO_ERROR_NONE)
		return;

	if (__check_dpi(ss->dpi, dpi) != 0)
		return;

	*list = g_list_append(*list, ss);
}

static void __find_appcontrol_splashscreen(gpointer data, gpointer user_data)
{
	splashscreen_x *ss = (splashscreen_x *)data;
	GList **list = (GList **)user_data;
	splashscreen_x *ss_tmp;
	GList *tmp;

	if (ss->operation == NULL || ss->dpi)
		return;

	for (tmp = *list; tmp; tmp = tmp->next) {
		ss_tmp = (splashscreen_x *)tmp->data;
		if (ss_tmp->operation
			&& strcmp(ss_tmp->operation, ss->operation) == 0
			&& strcmp(ss_tmp->orientation, ss->orientation) == 0)
			return;
	}

	*list = g_list_append(*list, ss);
}

static GList *__find_splashscreens(GList *splashscreens)
{
	GList *list = NULL;
	splashscreen_x *ss;

	if (splashscreens == NULL)
		return NULL;

	g_list_foreach(splashscreens,
			__find_appcontrol_splashscreen_with_dpi, &list);
	g_list_foreach(splashscreens,
			__find_appcontrol_splashscreen, &list);

	ss = __find_default_splashscreen(splashscreens, "portrait");
	if (ss)
		list = g_list_append(list, ss);
	ss = __find_default_splashscreen(splashscreens, "landscape");
	if (ss)
		list = g_list_append(list, ss);

	return list;
}

static int __insert_splashscreen_info(sqlite3 *db, application_x *app,
		GList *ss_list)
{
	static const char query[] =
		"INSERT INTO package_app_splash_screen (app_id, src, type,"
		"  orientation, indicatordisplay, operation, color_depth) "
		"VALUES (?, ?, ?, ?, ?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	splashscreen_x *ss;

	if (app->splashscreens == NULL)
		return 0;

	if (ss_list == NULL)
		return 0;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = ss_list; tmp; tmp = tmp->next) {
		ss = (splashscreen_x *)tmp->data;
		if (ss == NULL)
			continue;
		idx = 1;
		__BIND_TEXT(db, stmt, idx++, app->appid);
		__BIND_TEXT(db, stmt, idx++, ss->src);
		__BIND_TEXT(db, stmt, idx++, ss->type);
		__BIND_TEXT(db, stmt, idx++, ss->orientation);
		__BIND_TEXT(db, stmt, idx++, ss->indicatordisplay);
		__BIND_TEXT(db, stmt, idx++, ss->operation);
		__BIND_TEXT(db, stmt, idx++, ss->color_depth);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}

		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	return 0;
}

static void __trimfunc(GList *trim_list)
{
	char *trim_data;
	char *prev = NULL;
	GList *list = g_list_first(trim_list);

	while (list) {
		trim_data = (char *)list->data;
		if (trim_data) {
			if (prev) {
				if (strcmp(trim_data, prev) == 0) {
					trim_list = g_list_remove(trim_list,
							trim_data);
					list = g_list_first(trim_list);
					prev = NULL;
					continue;
				} else
					prev = trim_data;
			} else {
				prev = trim_data;
			}
		}
		list = g_list_next(list);
	}
}

static gint __comparefunc(gconstpointer a, gconstpointer b, gpointer userdata)
{
	if (a == NULL || b == NULL)
		return 0;
	if (strcmp((char *)a, (char *)b) == 0)
		return 0;
	if (strcmp((char *)a, (char *)b) < 0)
		return -1;
	if (strcmp((char *)a, (char *)b) > 0)
		return 1;
	return 0;
}

/* TODO: refactor inserting localized info */
static GList *__create_locale_list(GList *lbls, GList *lcns, GList *icns,
		GList *dcns, GList *aths)
{
	GList *locale = NULL;
	GList *tmp;
	label_x *lbl;
	license_x *lcn;
	icon_x *icn;
	description_x *dcn;
	author_x *ath;

	for (tmp = lbls; tmp; tmp = tmp->next) {
		lbl = (label_x *)tmp->data;
		if (lbl == NULL)
			continue;
		if (lbl->lang)
			locale = g_list_insert_sorted_with_data(
					locale, (gpointer)lbl->lang,
					__comparefunc, NULL);
	}
	for (tmp = lcns; tmp; tmp = tmp->next) {
		lcn = (license_x *)tmp->data;
		if (lcn == NULL)
			continue;
		if (lcn->lang)
			locale = g_list_insert_sorted_with_data(
					locale, (gpointer)lcn->lang,
					__comparefunc, NULL);
	}
	for (tmp = icns; tmp; tmp = tmp->next) {
		icn = (icon_x *)tmp->data;
		if (icn == NULL)
			continue;
		if (icn->lang)
			locale = g_list_insert_sorted_with_data(
					locale, (gpointer)icn->lang,
					__comparefunc, NULL);
	}
	for (tmp = dcns; tmp; tmp = tmp->next) {
		dcn = (description_x *)tmp->data;
		if (dcn == NULL)
			continue;
		if (dcn->lang)
			locale = g_list_insert_sorted_with_data(
					locale, (gpointer)dcn->lang,
					__comparefunc, NULL);
	}
	for (tmp = aths; tmp; tmp = tmp->next) {
		ath = (author_x *)tmp->data;
		if (ath == NULL)
			continue;
		if (ath->lang)
			locale = g_list_insert_sorted_with_data(
					locale, (gpointer)ath->lang,
					__comparefunc, NULL);
	}
	__trimfunc(locale);
	return locale;
}

static gint __check_icon_resolution(const char *orig_icon_path,
		char **new_icon_path)
{
	int ret;
	char *dpi_path[2];
	char *icon_filename;
	char modified_iconpath[BUFSIZE];
	char icon_path[BUFSIZE];
	int i;
	int dpi = -1;

	if (orig_icon_path == NULL)
		return -1;

	ret = system_info_get_platform_int(
			"http://tizen.org/feature/screen.dpi", &dpi);
	if (ret != SYSTEM_INFO_ERROR_NONE)
		return -1;

	if (dpi >= LDPI_MIN && dpi <= LDPI_MAX) {
		dpi_path[0] = "LDPI";
		dpi_path[1] = "ldpi";
	} else if (dpi >= MDPI_MIN && dpi <= MDPI_MAX) {
		dpi_path[0] = "MDPI";
		dpi_path[1] = "mdpi";
	} else if (dpi >= HDPI_MIN && dpi <= HDPI_MAX) {
		dpi_path[0] = "HDPI";
		dpi_path[1] = "hdpi";
	} else if (dpi >= XHDPI_MIN && dpi <= XHDPI_MAX) {
		dpi_path[0] = "XHDPI";
		dpi_path[1] = "xhdpi";
	} else if (dpi >= XXHDPI_MIN && dpi <= XXHDPI_MAX) {
		dpi_path[0] = "XXHDPI";
		dpi_path[1] = "xxhdpi";
	} else {
		_LOGE("Unidentified dpi[%d]", dpi);
		return -1;
	}

	icon_filename = strrchr(orig_icon_path, '/');
	if (icon_filename == NULL)
		return -1;

	snprintf(icon_path,
			strlen(orig_icon_path) - (strlen(icon_filename) - 1),
			"%s", orig_icon_path);
	for (i = 0; i < 2; i++) {
		snprintf(modified_iconpath, BUFSIZE - 1, "%s/%s%s",
				icon_path, dpi_path[i], icon_filename);
		if (access(modified_iconpath, F_OK) != -1) {
			/* if exists, return modified icon path */
			*new_icon_path = strdup(modified_iconpath);
			return 0;
		}
	}

	return -1;
}

static gint __compare_icon(gconstpointer a, gconstpointer b)
{
	icon_x *icon = (icon_x *)a;
	char *icon_path;

	if (icon->lang != NULL && strcasecmp(icon->lang, DEFAULT_LOCALE) != 0)
		return -1;

	if (icon->dpi != NULL)
		return -1;

	if (__check_icon_resolution(icon->text, &icon_path) == 0) {
		free(icon->text);
		icon->text = icon_path;
	}

	return 0;
}

static gint __compare_icon_with_dpi(gconstpointer a, gconstpointer b)
{
	icon_x *icon = (icon_x *)a;
	int dpi = GPOINTER_TO_INT(b);

	if (icon->lang != NULL && strcasecmp(icon->lang, DEFAULT_LOCALE) != 0)
		return -1;

	if (icon->dpi == NULL)
		return -1;

	if (__check_dpi(icon->dpi, dpi) == 0)
		return 0;

	return -1;
}

static gint __compare_icon_with_lang(gconstpointer a, gconstpointer b)
{
	icon_x *icon = (icon_x *)a;
	char *lang = (char *)b;
	char *icon_path;

	if (icon->dpi != NULL)
		return -1;

	if (strcasecmp(icon->lang, lang) == 0) {
		if (strcasecmp(icon->lang, DEFAULT_LOCALE) == 0) {
			/* icon for no locale. check existance of
			 * folder-hierachied default icons
			 */
			if (__check_icon_resolution(icon->text,
						&icon_path) == 0) {
				free(icon->text);
				icon->text = icon_path;
			}
		}
		return 0;
	}

	return -1;
}

static gint __compare_icon_with_lang_dpi(gconstpointer a, gconstpointer b)
{
	int ret;
	icon_x *icon = (icon_x *)a;
	char *lang = (char *)b;
	int dpi = -1;

	ret = system_info_get_platform_int(
			"http://tizen.org/feature/screen.dpi", &dpi);
	if (ret != SYSTEM_INFO_ERROR_NONE)
		return -1;

	if (strcasecmp(icon->lang, lang) == 0 &&
			__check_dpi(icon->dpi, dpi) == 0)
		return 0;

	return -1;
}

static char *__find_icon(GList *icons, const char *lang)
{
	GList *tmp;
	icon_x *icon;
	int dpi = 0;
	int ret;

	/* first, find icon whose locale and dpi with given lang and
	 * system's dpi has matched
	 */
	tmp = g_list_find_custom(icons, lang,
			(GCompareFunc)__compare_icon_with_lang_dpi);
	if (tmp != NULL) {
		icon = (icon_x *)tmp->data;
		return (char *)icon->text;
	}

	/* if first has failed, find icon whose locale has matched */
	tmp = g_list_find_custom(icons, lang,
			(GCompareFunc)__compare_icon_with_lang);
	if (tmp != NULL) {
		icon = (icon_x *)tmp->data;
		return (char *)icon->text;
	}

	/* if second has failed, find icon whose dpi has matched with
	 * system's dpi
	 */
	ret = system_info_get_platform_int(
			"http://tizen.org/feature/screen.dpi", &dpi);
	if (ret == SYSTEM_INFO_ERROR_NONE) {
		tmp = g_list_find_custom(icons, GINT_TO_POINTER(dpi),
				(GCompareFunc)__compare_icon_with_dpi);
		if (tmp != NULL) {
			icon = (icon_x *)tmp->data;
			return (char *)icon->text;
		}
	}

	/* last, find default icon marked as "No Locale" */
	tmp = g_list_find_custom(icons, NULL, (GCompareFunc)__compare_icon);
	if (tmp != NULL) {
		icon = (icon_x *)tmp->data;
		return (char *)icon->text;
	}

	return NULL;
}

static void __extract_data(const char *locale, GList *lbls, GList *lcns,
		GList *icns, GList *dcns, GList *aths, char **label,
		char **license, char **icon, char **description, char **author)
{
	GList *tmp;
	label_x *lbl;
	license_x *lcn;
	description_x *dcn;
	author_x *ath;

	for (tmp = lbls; tmp; tmp = tmp->next) {
		lbl = (label_x *)tmp->data;
		if (lbl == NULL)
			continue;
		if (lbl->lang) {
			if (strcmp(lbl->lang, locale) == 0) {
				*label = (char *)lbl->text;
				break;
			}
		}
	}
	for (tmp = lcns; tmp; tmp = tmp->next) {
		lcn = (license_x *)tmp->data;
		if (lcn == NULL)
			continue;
		if (lcn->lang) {
			if (strcmp(lcn->lang, locale) == 0) {
				*license = (char *)lcn->text;
				break;
			}
		}
	}

	*icon = __find_icon(icns, locale);

	for (tmp = dcns; tmp; tmp = tmp->next) {
		dcn = (description_x *)tmp->data;
		if (dcn == NULL)
			continue;
		if (dcn->lang) {
			if (strcmp(dcn->lang, locale) == 0) {
				*description = (char *)dcn->text;
				break;
			}
		}
	}
	for (tmp = aths; tmp; tmp = tmp->next) {
		ath = (author_x *)tmp->data;
		if (ath == NULL)
			continue;
		if (ath->lang) {
			if (strcmp(ath->lang, locale) == 0) {
				*author = (char *)ath->text;
				break;
			}
		}
	}
}

static int __insert_mainapp_localized_info(sqlite3 *db, application_x *app,
		const char *locale, const char *label, const char *icon)
{
	static const char query[] =
		"INSERT OR REPLACE INTO package_localized_info ("
		"  package, package_locale, package_label, package_icon,"
		"  package_description, package_license, package_author) "
		"VALUES (?, ?,"
		"  COALESCE((SELECT package_label FROM package_localized_info"
		"            WHERE package=? AND package_locale=?), ?),"
		"  COALESCE((SELECT package_icon FROM package_localized_info"
		"            WHERE package=? AND package_icon=?), ?),"
		"  (SELECT package_description FROM package_localized_info"
		"   WHERE package=? AND package_locale=?),"
		"  (SELECT package_description FROM package_localized_info"
		"   WHERE package=? AND package_locale=?),"
		"  (SELECT package_description FROM package_localized_info"
		"   WHERE package=? AND package_locale=?))";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, app->package);
	__BIND_TEXT(db, stmt, idx++, locale);
	__BIND_TEXT(db, stmt, idx++, app->package);
	__BIND_TEXT(db, stmt, idx++, locale);
	__BIND_TEXT(db, stmt, idx++, label);
	__BIND_TEXT(db, stmt, idx++, app->package);
	__BIND_TEXT(db, stmt, idx++, locale);
	__BIND_TEXT(db, stmt, idx++, icon);
	__BIND_TEXT(db, stmt, idx++, app->package);
	__BIND_TEXT(db, stmt, idx++, locale);
	__BIND_TEXT(db, stmt, idx++, app->package);
	__BIND_TEXT(db, stmt, idx++, locale);
	__BIND_TEXT(db, stmt, idx++, app->package);
	__BIND_TEXT(db, stmt, idx++, locale);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_app_localized_info(sqlite3 *db, application_x *app)
{
	static const char query[] =
		"INSERT INTO package_app_localized_info (app_id, app_locale,"
		"  app_label, app_icon) "
		"VALUES (?, ?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	GList *locales;
	const char *locale;
	char *label;
	char *icon;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	locales = __create_locale_list(app->label, NULL, app->icon, NULL, NULL);
	for (tmp = locales; tmp; tmp = tmp->next) {
		locale = (const char *)tmp->data;
		label = NULL;
		icon = NULL;
		__extract_data(locale, app->label, NULL, app->icon, NULL, NULL,
				&label, NULL, &icon, NULL, NULL);
		if (!label && !icon)
			continue;

		idx = 1;
		__BIND_TEXT(db, stmt, idx++, app->appid);
		__BIND_TEXT(db, stmt, idx++, locale);
		__BIND_TEXT(db, stmt, idx++, label);
		__BIND_TEXT(db, stmt, idx++, icon);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			g_list_free(locales);
			sqlite3_finalize(stmt);
			return -1;
		}

		sqlite3_reset(stmt);

		if (strcasecmp(app->mainapp, "true") == 0) {
			if (__insert_mainapp_localized_info(db, app, locale,
						label, icon))
				_LOGE("insert mainapp localized info failed");
		}
	}

	g_list_free(locales);
	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_package_privilege_info(sqlite3 *db, manifest_x *mfx)
{
	static const char query[] =
		"INSERT INTO package_privilege_info (package, privilege, type) "
		"VALUES (?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	privilege_x *priv;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = mfx->privileges; tmp; tmp = tmp->next) {
		priv = (privilege_x *)tmp->data;
		if (priv == NULL)
			continue;

		idx = 1;
		__BIND_TEXT(db, stmt, idx++, mfx->package);
		__BIND_TEXT(db, stmt, idx++, priv->value);
		__BIND_TEXT(db, stmt, idx++, priv->type);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}
		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_package_plugin_execution_info(sqlite3 *db,
		manifest_x *mfx)
{
	static const char query[] =
		"INSERT INTO package_plugin_info "
		"(pkgid, appid, plugin_type, plugin_name) "
		"VALUES (?, ?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	plugin_x *plugin;

	if (!mfx->plugin)
		return 0;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = mfx->plugin; tmp; tmp = tmp->next) {
		plugin = (plugin_x *)tmp->data;
		if (plugin == NULL)
			continue;

		idx = 1;
		__BIND_TEXT(db, stmt, idx++, plugin->pkgid);
		__BIND_TEXT(db, stmt, idx++, plugin->appid);
		__BIND_TEXT(db, stmt, idx++, plugin->plugin_type);
		__BIND_TEXT(db, stmt, idx++, plugin->plugin_name);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}
		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __delete_package_plugin_execution_info(sqlite3 *db,
		const char *pkgid)
{
	static const char query[] =
		"DELETE FROM package_plugin_info WHERE pkgid=?";
	int ret;
	sqlite3_stmt *stmt;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, 1, pkgid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_package_appdefined_privilege_info(sqlite3 *db,
		manifest_x *mfx)
{
	static const char query[] =
		"INSERT INTO package_appdefined_privilege_info "
		"(package, privilege, license, type) "
		"VALUES (?, ?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	appdefined_privilege_x *priv;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = mfx->appdefined_privileges; tmp; tmp = tmp->next) {
		priv = (appdefined_privilege_x *)tmp->data;
		if (priv == NULL)
			continue;

		idx = 1;
		__BIND_TEXT(db, stmt, idx++, mfx->package);
		__BIND_TEXT(db, stmt, idx++, priv->value);
		__BIND_TEXT(db, stmt, idx++, priv->license);
		__BIND_TEXT(db, stmt, idx++, priv->type);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}
		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_package_dependency_info(sqlite3 *db, manifest_x *mfx)
{
	static const char query[] =
		"INSERT INTO package_dependency_info"
		"  (package, depends_on, type, required_version) "
		"VALUES (?, ?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	dependency_x *dep;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = mfx->dependencies; tmp; tmp = tmp->next) {
		dep = (dependency_x *)tmp->data;
		if (dep == NULL)
			continue;

		idx = 1;
		__BIND_TEXT(db, stmt, idx++, mfx->package);
		__BIND_TEXT(db, stmt, idx++, dep->depends_on);
		__BIND_TEXT(db, stmt, idx++, dep->type);
		__BIND_TEXT(db, stmt, idx++, dep->required_version);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}
		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	return 0;
}

/* _PRODUCT_LAUNCHING_ENHANCED_
 *  app->indicatordisplay, app->portraitimg, app->landscapeimg,
 *  app->guestmode_appstatus
 */
static int __insert_application_info(sqlite3 *db, manifest_x *mfx)
{
	static const char query[] =
		"INSERT INTO package_app_info (app_id, app_component,"
		"  app_exec, app_nodisplay, app_type, app_onboot, app_multiple,"
		"  app_autorestart, app_taskmanage, app_hwacceleration,"
		"  app_screenreader, app_mainapp, app_recentimage,"
		"  app_launchcondition, app_indicatordisplay, app_portraitimg,"
		"  app_landscapeimg, app_guestmodevisibility,"
		"  app_permissiontype, app_preload, app_submode,"
		"  app_submode_mainid, app_installed_storage, app_process_pool,"
		"  app_launch_mode, app_ui_gadget, app_support_mode,"
		"  app_support_disable, component_type, package, app_tep_name,"
		"  app_zip_mount_file, app_background_category,"
		"  app_package_type, app_root_path, app_api_version,"
		"  app_effective_appid, app_splash_screen_display,"
		"  app_package_system, app_removable,"
		"  app_package_installed_time, app_support_ambient,"
		"  app_external_path, app_setup_appid) "
		"VALUES (?, ?, "
		"  ?, LOWER(?), ?, LOWER(?), LOWER(?),"
		"  LOWER(?), LOWER(?), ?,"
		"  ?, LOWER(?), ?,"
		"  ?, LOWER(?), ?,"
		"  ?, LOWER(?),"
		"  ?, LOWER(?), LOWER(?),"
		"  ?, ?, LOWER(?),"
		"  COALESCE(?, 'single'), LOWER(?), ?,"
		"  LOWER(?), ?, ?, ?,"
		"  ?, ?,"
		"  ?, ?, ?,"
		"  ?, LOWER(?),"
		"  LOWER(?), LOWER(?),"
		"  ?, LOWER(?),"
		"  ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	application_x *app;
	int bg_category;
	const char *effective_appid;
	GList *ss_list;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	for (tmp = mfx->application; tmp; tmp = tmp->next) {
		app = (application_x *)tmp->data;
		if (app == NULL)
			continue;

		bg_category = __convert_background_category(
				app->background_category);
		effective_appid = __find_effective_appid(app->metadata);

		idx = 1;
		__BIND_TEXT(db, stmt, idx++, app->appid);
		__BIND_TEXT(db, stmt, idx++, app->component_type);
		__BIND_TEXT(db, stmt, idx++, app->exec);
		__BIND_TEXT(db, stmt, idx++, __get_bool(app->nodisplay, false));
		__BIND_TEXT(db, stmt, idx++, app->type);
		__BIND_TEXT(db, stmt, idx++, __get_bool(app->onboot, false));
		__BIND_TEXT(db, stmt, idx++, __get_bool(app->multiple, false));
		__BIND_TEXT(db, stmt, idx++,
				__get_bool(app->autorestart, false));
		__BIND_TEXT(db, stmt, idx++,
				__get_bool(app->taskmanage, false));
		__BIND_TEXT(db, stmt, idx++, app->hwacceleration);
		__BIND_TEXT(db, stmt, idx++, app->screenreader);
		__BIND_TEXT(db, stmt, idx++, __get_bool(app->mainapp, false));
		__BIND_TEXT(db, stmt, idx++, app->recentimage);
		__BIND_TEXT(db, stmt, idx++, app->launchcondition);
		__BIND_TEXT(db, stmt, idx++,
				__get_bool(app->indicatordisplay, true));
		__BIND_TEXT(db, stmt, idx++, app->portraitimg);
		__BIND_TEXT(db, stmt, idx++, app->landscapeimg);
		__BIND_TEXT(db, stmt, idx++,
				__get_bool(app->guestmode_visibility, true));
		__BIND_TEXT(db, stmt, idx++, app->permission_type);
		__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->preload, false));
		__BIND_TEXT(db, stmt, idx++, __get_bool(app->submode, false));
		__BIND_TEXT(db, stmt, idx++, app->submode_mainid);
		__BIND_TEXT(db, stmt, idx++, mfx->installed_storage);
		__BIND_TEXT(db, stmt, idx++,
				__get_bool(app->process_pool, false));
		__BIND_TEXT(db, stmt, idx++, app->launch_mode);
		__BIND_TEXT(db, stmt, idx++, __get_bool(app->ui_gadget, false));
		__BIND_TEXT(db, stmt, idx++,
				app->support_mode ? app->support_mode : "0");
		__BIND_TEXT(db, stmt, idx++,
				__get_bool(mfx->support_disable, false));
		__BIND_TEXT(db, stmt, idx++, app->component_type);
		__BIND_TEXT(db, stmt, idx++, mfx->package);
		__BIND_TEXT(db, stmt, idx++, mfx->tep_name);
		__BIND_TEXT(db, stmt, idx++, mfx->zip_mount_file);
		__BIND_INT(db, stmt, idx++, bg_category);
		__BIND_TEXT(db, stmt, idx++, mfx->type ? mfx->type : "tpk");
		__BIND_TEXT(db, stmt, idx++, mfx->root_path);
		__BIND_TEXT(db, stmt, idx++, app->api_version);
		__BIND_TEXT(db, stmt, idx++, effective_appid);
		__BIND_TEXT(db, stmt, idx++,
				__get_bool(app->splash_screen_display, true));
		__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->system, false));
		__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->removable, false));
		__BIND_TEXT(db, stmt, idx++, mfx->installed_time);
		__BIND_TEXT(db, stmt, idx++,
				__get_bool(app->support_ambient, false));
		__BIND_TEXT(db, stmt, idx++, mfx->external_path);
		__BIND_TEXT(db, stmt, idx++, app->setup_appid);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return -1;
		}

		sqlite3_reset(stmt);

		if (__insert_appcontrol_info(db, app)) {
			sqlite3_finalize(stmt);
			return -1;
		}
		if (__insert_category_info(db, app)) {
			sqlite3_finalize(stmt);
			return -1;
		}
		if (__insert_metadata_info(db, app)) {
			sqlite3_finalize(stmt);
			return -1;
		}
		if (__insert_datacontrol_info(db, app)) {
			sqlite3_finalize(stmt);
			return -1;
		}
		ss_list = __find_splashscreens(app->splashscreens);
		if (__insert_splashscreen_info(db, app, ss_list)) {
			g_list_free(ss_list);
			sqlite3_finalize(stmt);
			return -1;
		}
		g_list_free(ss_list);
		if (__insert_app_localized_info(db, app)) {
			sqlite3_finalize(stmt);
			return -1;
		}
	}

	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_package_update_info(sqlite3 *db, manifest_x *mfx)
{
	static const char query[] =
		"INSERT INTO package_update_info (package, update_version) "
		"VALUES (?, ?)";
	int ret;
	int idx;
	sqlite3_stmt *stmt;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	idx = 1;
	__BIND_TEXT(db, stmt, idx++, mfx->package);
	__BIND_TEXT(db, stmt, idx, mfx->version);
	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}
	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_package_localized_info(sqlite3 *db, manifest_x *mfx)
{
	static const char query[] =
		"INSERT INTO package_localized_info (package, package_locale,"
		"  package_label, package_icon, package_description,"
		"  package_license, package_author) "
		"VALUES (?, ?, ?, ?, ?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx;
	GList *tmp;
	GList *locales;
	const char *locale;
	char *label;
	char *icon;
	char *description;
	char *license;
	char *author;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	locales = __create_locale_list(mfx->label, mfx->license, mfx->icon,
			mfx->description, mfx->author);
	for (tmp = locales; tmp; tmp = tmp->next) {
		locale = (const char *)tmp->data;
		label = NULL;
		icon = NULL;
		description = NULL;
		license = NULL;
		author = NULL;
		__extract_data(locale, mfx->label, mfx->license, mfx->icon,
				mfx->description, mfx->author,
				&label, &license, &icon, &description, &author);
		if (!label && !license && !icon && !description && !author)
			continue;

		idx = 1;
		__BIND_TEXT(db, stmt, idx++, mfx->package);
		__BIND_TEXT(db, stmt, idx++, locale);
		__BIND_TEXT(db, stmt, idx++, label);
		__BIND_TEXT(db, stmt, idx++, icon);
		__BIND_TEXT(db, stmt, idx++, description);
		__BIND_TEXT(db, stmt, idx++, license);
		__BIND_TEXT(db, stmt, idx++, author);

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			g_list_free(locales);
			sqlite3_finalize(stmt);
			return -1;
		}

		sqlite3_reset(stmt);
	}

	g_list_free(locales);
	sqlite3_finalize(stmt);

	return 0;
}

static int __insert_package_info(sqlite3 *db, manifest_x *mfx)
{
	static const char query[] =
		"INSERT INTO package_info (package, package_type,"
		"  package_version, package_api_version, package_tep_name,"
		"  package_zip_mount_file, install_location, package_size,"
		"  package_removable, package_preload, package_readonly,"
		"  package_update, package_appsetting, package_nodisplay,"
		"  package_system, author_name, author_email, author_href,"
		"  installed_time, installed_storage, storeclient_id,"
		"  mainapp_id, package_url, root_path, external_path,"
		"  csc_path, package_support_mode, package_support_disable) "
		"VALUES (?, ?,"
		"  ?, ?, ?,"
		"  ?, ?, ?,"
		"  LOWER(?), LOWER(?), LOWER(?),"
		"  LOWER(?), LOWER(?), LOWER(?),"
		"  LOWER(?), ?, ?, ?,"
		"  ?, ?, ?,"
		"  ?, ?, ?, ?,"
		"  ?, ?, LOWER(?))";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;
	const char *author_name = NULL;
	const char *author_email = NULL;
	const char *author_href = NULL;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	if (mfx->author && mfx->author->data) {
		author_name = ((author_x *)mfx->author->data)->text;
		author_email = ((author_x *)mfx->author->data)->email;
		author_href = ((author_x *)mfx->author->data)->href;
	}

	__BIND_TEXT(db, stmt, idx++, mfx->package);
	__BIND_TEXT(db, stmt, idx++, mfx->type);
	__BIND_TEXT(db, stmt, idx++, mfx->version);
	__BIND_TEXT(db, stmt, idx++, mfx->api_version);
	__BIND_TEXT(db, stmt, idx++, mfx->tep_name);
	__BIND_TEXT(db, stmt, idx++, mfx->zip_mount_file);
	__BIND_TEXT(db, stmt, idx++, mfx->installlocation);
	__BIND_TEXT(db, stmt, idx++, mfx->package_size);
	__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->removable, true));
	__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->preload, false));
	__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->readonly, false));
	__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->update, false));
	__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->appsetting, false));
	__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->nodisplay_setting, false));
	__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->system, false));
	__BIND_TEXT(db, stmt, idx++, author_name);
	__BIND_TEXT(db, stmt, idx++, author_email);
	__BIND_TEXT(db, stmt, idx++, author_href);
	__BIND_TEXT(db, stmt, idx++, mfx->installed_time);
	__BIND_TEXT(db, stmt, idx++, mfx->installed_storage);
	__BIND_TEXT(db, stmt, idx++, mfx->storeclient_id);
	__BIND_TEXT(db, stmt, idx++, mfx->mainapp_id);
	__BIND_TEXT(db, stmt, idx++, mfx->package_url);
	__BIND_TEXT(db, stmt, idx++, mfx->root_path);
	__BIND_TEXT(db, stmt, idx++, mfx->external_path);
	__BIND_TEXT(db, stmt, idx++, mfx->csc_path);
	__BIND_TEXT(db, stmt, idx++,
			mfx->support_mode ? mfx->support_mode : "0");
	__BIND_TEXT(db, stmt, idx++, __get_bool(mfx->support_disable, false));

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	if (__insert_package_update_info(db, mfx))
		return -1;
	if (__insert_package_localized_info(db, mfx))
		return -1;
	if (__insert_application_info(db, mfx))
		return -1;
	if (__insert_package_privilege_info(db, mfx))
		return -1;
	if (__insert_package_appdefined_privilege_info(db, mfx))
		return -1;
	if (__insert_package_dependency_info(db, mfx))
		return -1;

	return 0;
}

API int pkgmgr_parser_insert_manifest_info_in_usr_db(manifest_x *mfx, uid_t uid)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (mfx == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __insert_package_info(db, mfx));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_insert_manifest_info_in_db(manifest_x *mfx)
{
	return pkgmgr_parser_insert_manifest_info_in_usr_db(mfx, __getuid());
}

static int __delete_package_info(sqlite3 *db, const char *pkgid)
{
	static const char query[] =
		"DELETE FROM package_info WHERE package=?";
	int ret;
	sqlite3_stmt *stmt;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, 1, pkgid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_delete_manifest_info_from_usr_db(manifest_x *mfx,
	uid_t uid)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (mfx == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __delete_package_info(db, mfx->package));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_delete_manifest_info_from_db(manifest_x *mfx)
{
	return pkgmgr_parser_delete_manifest_info_from_usr_db(mfx, __getuid());
}

API int pkgmgr_parser_update_manifest_info_in_usr_db(manifest_x *mfx, uid_t uid)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (mfx == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __delete_package_info(db, mfx->package));
	__DO_TRANSACTION(db, __insert_package_info(db, mfx));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_manifest_info_in_db(manifest_x *mfx)
{
	return pkgmgr_parser_update_manifest_info_in_usr_db(mfx, __getuid());
}

static int __set_global_app_disable_for_uid(sqlite3 *db, const char *appid,
		uid_t uid, bool is_disable)
{
	static const char query[] =
		"INSERT OR REPLACE INTO package_app_info_for_uid ("
		"  app_id, uid, is_disabled, is_splash_screen_enabled) "
		"VALUES (?, ?, ?,"
		"  (SELECT app_splash_screen_display FROM package_app_info"
		"   WHERE app_id=?))";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, appid);
	__BIND_INT(db, stmt, idx++, uid);
	__BIND_TEXT(db, stmt, idx++, is_disable ? "true" : "false");
	__BIND_TEXT(db, stmt, idx++, appid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_update_global_app_disable_for_uid_info_in_db(
		const char *appid, uid_t uid, int is_disable)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (appid == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(GLOBAL_USER);

	ret = __open_db(GLOBAL_USER, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __set_global_app_disable_for_uid(db, appid,
				uid, (bool)is_disable));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

static int __set_app_disable(sqlite3 *db, const char *appid, uid_t uid,
		bool is_disable)
{
	static const char query[] =
		"UPDATE package_app_info SET app_disable=? "
		"WHERE app_id=?";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, is_disable ? "true" : "false");
	__BIND_TEXT(db, stmt, idx++, appid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_update_app_disable_info_in_usr_db(const char *appid,
		uid_t uid, int is_disable)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (appid == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __set_app_disable(db, appid, uid,
				(bool)is_disable));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_app_disable_info_in_db(const char *appid,
		int is_disable)
{
	return pkgmgr_parser_update_app_disable_info_in_usr_db(appid,
			__getuid(), is_disable);
}

static int __set_pkg_disable(sqlite3 *db, const char *pkgid, uid_t uid,
		bool is_disable)
{
	static const char query[] =
		"UPDATE package_info SET package_disable=? "
		"WHERE package=?";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, is_disable ? "true" : "false");
	__BIND_TEXT(db, stmt, idx++, pkgid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_update_pkg_disable_info_in_usr_db(const char *pkgid,
		uid_t uid, int is_disable)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (pkgid == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __set_pkg_disable(db, pkgid, uid,
				(bool)is_disable));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_pkg_disable_info_in_db(const char *pkgid,
		int is_disable)
{
	return pkgmgr_parser_update_pkg_disable_info_in_usr_db(pkgid,
			__getuid(), is_disable);
}

static int __set_global_app_splash_screen_for_uid(sqlite3 *db,
		const char *appid, uid_t uid, bool is_enabled)
{
	static const char query[] =
		"INSERT OR REPLACE INTO package_app_info_for_uid("
		"  appid, uid, is_splash_screen_enabled) "
		"VALUES (?, ?, ?)";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, appid);
	__BIND_INT(db, stmt, idx++, uid);
	__BIND_TEXT(db, stmt, idx++, is_enabled ? "true" : "false");

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_update_global_app_splash_screen_display_info_in_usr_db(
		const char *appid, uid_t uid, int flag)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (appid == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(GLOBAL_USER);

	ret = __open_db(GLOBAL_USER, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __set_global_app_splash_screen_for_uid(db,
				appid, uid, (bool)flag));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

static int __set_app_splash_screen(sqlite3 *db, const char *appid,
		bool is_enabled)
{
	static const char query[] =
		"UPDATE package_app_info SET app_splash_screen_display=? "
		"WHERE app_id=?";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, is_enabled ? "true" : "false");
	__BIND_TEXT(db, stmt, idx++, appid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_update_app_splash_screen_display_info_in_usr_db(
		const char *appid, uid_t uid, int flag)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (appid == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __set_app_splash_screen(db, appid, (bool)flag));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_app_splash_screen_display_info_in_db(
		const char *appid, int flag)
{
	return pkgmgr_parser_update_app_splash_screen_display_info_in_usr_db(
			appid, __getuid(), flag);
}

static int __set_app_label(sqlite3 *db, const char *appid, const char *label)
{
	static const char query[] =
		"UPDATE package_app_localized_info SET app_label=? "
		"WHERE app_id=? AND app_label IS NOT NULL";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, label);
	__BIND_TEXT(db, stmt, idx++, appid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_update_app_label_info_in_usr_db(const char *appid,
		uid_t uid, const char *label)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (appid == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __set_app_label(db, appid, label));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_app_label_info_in_db(const char *appid,
		const char *label)
{
	return pkgmgr_parser_update_app_label_info_in_usr_db(appid, __getuid(),
			label);
}

static int __set_app_icon(sqlite3 *db, const char *appid, const char *icon_path)
{
	static const char query[] =
		"UPDATE package_app_localized_info SET app_icon=? "
		"WHERE app_id=? AND app_icon IS NOT NULL";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, icon_path);
	__BIND_TEXT(db, stmt, idx++, appid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_update_app_icon_info_in_usr_db(const char *appid,
		uid_t uid, const char *icon_path)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (appid == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __set_app_icon(db, appid, icon_path));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_app_icon_info_in_db(const char *appid,
		const char *icon_path)
{
	return pkgmgr_parser_update_app_icon_info_in_usr_db(appid, __getuid(),
			icon_path);
}

static int __set_tep_path(sqlite3 *db, const char *pkgid, const char *tep_path)
{
	static const char query[] =
		"UPDATE package_info SET package_tep_name=? "
		"WHERE package=?";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, tep_path);
	__BIND_TEXT(db, stmt, idx++, pkgid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_update_tep_info_in_usr_db(const char *pkgid,
		const char *tep_path, uid_t uid)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (pkgid == NULL) {
		_LOGE("invalid parameter");
		return PM_PARSER_R_EINVAL;
	}

	dbpath = __get_parser_db_path(uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __set_tep_path(db, pkgid, tep_path));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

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

static int __register_pkg_update_info(sqlite3 *db, updateinfo_x *info,
		const char *update_type)
{
	static const char query[] =
		"UPDATE package_update_info "
		"SET update_version=?, update_type=? "
		"WHERE package=?";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, info->version);
	__BIND_TEXT(db, stmt, idx++, update_type);
	__BIND_TEXT(db, stmt, idx++, info->pkgid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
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
	const char *dbpath;
	sqlite3 *db;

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

	dbpath = __get_parser_db_path(is_global_pkg ? GLOBAL_USER : uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __register_pkg_update_info(db, update_info,
				update_type));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_register_pkg_update_info_in_db(
		pkgmgrinfo_updateinfo_h handle)
{
	return pkgmgr_parser_register_pkg_update_info_in_usr_db(handle,
			__getuid());
}

static int __unregister_pkg_update_info(sqlite3 *db, const char *pkgid)
{
	static const char query[] =
		"UPDATE package_update_info SET update_type='none' "
		"WHERE package=?";
	int ret;
	sqlite3_stmt *stmt;
	int idx = 1;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	__BIND_TEXT(db, stmt, idx++, pkgid);

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_unregister_pkg_update_info_in_usr_db(const char *pkgid,
		uid_t uid)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;
	pkgmgrinfo_pkginfo_h pkginfo;
	bool is_global_pkg;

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

	dbpath = __get_parser_db_path(is_global_pkg ? GLOBAL_USER : uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __unregister_pkg_update_info(db, pkgid));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_unregister_pkg_update_info_in_db(const char *pkgid)
{
	return pkgmgr_parser_unregister_pkg_update_info_in_usr_db(pkgid,
			__getuid());
}

static int __unregister_all_pkg_update_info(sqlite3 *db)
{
	static const char query[] =
		"UPDATE package_update_info SET update_type='none'";
	int ret;
	sqlite3_stmt *stmt;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int pkgmgr_parser_unregister_all_pkg_update_info_in_usr_db(uid_t uid)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	dbpath = __get_parser_db_path(uid);

	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __unregister_all_pkg_update_info(db));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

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
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (!mfx)
		return PM_PARSER_R_EINVAL;
	dbpath = __get_parser_db_path(uid);
	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __insert_package_plugin_execution_info(db, mfx));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_register_pkg_plugin_info_in_db(manifest_x *mfx)
{
	return pkgmgr_parser_register_pkg_plugin_info_in_usr_db(mfx, __getuid());
}

API int pkgmgr_parser_update_pkg_plugin_info_in_usr_db(
		manifest_x *mfx, uid_t uid)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	if (!mfx)
		return PM_PARSER_R_EINVAL;
	dbpath = __get_parser_db_path(uid);
	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __delete_package_plugin_execution_info(db, mfx->package));
	__DO_TRANSACTION(db, __insert_package_plugin_execution_info(db, mfx));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_update_pkg_plugin_info_in_db(manifest_x *mfx)
{
	return pkgmgr_parser_update_pkg_plugin_info_in_usr_db(mfx, __getuid());
}

API int pkgmgr_parser_unregister_pkg_plugin_info_in_usr_db(
		const char *pkgid, uid_t uid)
{
	int ret;
	const char *dbpath;
	sqlite3 *db;

	dbpath = __get_parser_db_path(uid);
	ret = __open_db(uid, dbpath, &db, SQLITE_OPEN_READWRITE);
	if (ret != SQLITE_OK) {
		_LOGE("open db failed: %d", ret);
		return PM_PARSER_R_ERROR;
	}

	__BEGIN_TRANSACTION(db);
	__DO_TRANSACTION(db, __delete_package_plugin_execution_info(db, pkgid));
	__END_TRANSACTION(db);

	sqlite3_close_v2(db);

	return PM_PARSER_R_OK;
}

API int pkgmgr_parser_unregister_pkg_plugin_info_in_db(const char *pkgid)
{
	return pkgmgr_parser_unregister_pkg_plugin_info_in_usr_db(pkgid, __getuid());
}
