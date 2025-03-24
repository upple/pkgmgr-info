/*
 * pkgmgr-info
 *
 * Copyright (c) 2000 - 2011 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact: Jayoun Lee <airjany@samsung.com>, Sewook Park <sewook7.park@samsung.com>,
 * Jaeho Lee <jaeho81.lee@samsung.com>, Shobhit Srivastava <shobhit.s@samsung.com>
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


#ifndef __PKGMGRINFO_PRIVATE_H__
#define __PKGMGRINFO_PRIVATE_H__

#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>

#include <glib.h>
#include <tzplatform_config.h>

#include "pkgmgrinfo_type.h"
#include "pkgmgrinfo_basic.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef DEPRECATED
#define DEPRECATED	__attribute__ ((__deprecated__))
#endif

#ifndef API
#define API __attribute__ ((visibility("default")))
#endif

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

#define ASC_CHAR(s) (const char *)s
#define XML_CHAR(s) (const xmlChar *)s

#define MANIFEST_DB	tzplatform_mkpath(TZ_SYS_DB, ".pkgmgr_parser.db")
#define MAX_QUERY_LEN	4096
#define MAX_CERT_TYPE	9
#define CERT_DB		tzplatform_mkpath(TZ_SYS_DB, ".pkgmgr_cert.db")
#define PKG_STRING_LEN_MAX 1024
#define PKG_TYPE_STRING_LEN_MAX		128
#define PKG_VERSION_STRING_LEN_MAX	128
#define PKG_VALUE_STRING_LEN_MAX		512
#define PKG_RW_PATH tzplatform_mkpath(TZ_USER_APP, "")
#define PKG_RO_PATH tzplatform_mkpath(TZ_SYS_RO_APP, "")
#define BLOCK_SIZE      4096 /*in bytes*/
#define BUFSIZE 4096
#define ROOT_UID 0
#define APPFW_UID 301

#define PKG_SD_PATH tzplatform_mkpath3(TZ_SYS_STORAGE, "sdcard", "app2sd/")
#define PKG_INSTALLATION_PATH tzplatform_mkpath(TZ_USER_APP, "")

#define SERVICE_NAME "org.tizen.system.deviced"
#define PATH_NAME "/Org/Tizen/System/DeviceD/Mmc"
#define INTERFACE_NAME "org.tizen.system.deviced.Mmc"
#define METHOD_NAME "RequestMountApp2ext"

/*String properties for filtering based on package info*/
typedef enum _pkgmgrinfo_pkginfo_filter_prop_str {
	E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_STR = 101,
	E_PMINFO_PKGINFO_PROP_PACKAGE_ID = E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_STR,
	E_PMINFO_PKGINFO_PROP_PACKAGE_TYPE,
	E_PMINFO_PKGINFO_PROP_PACKAGE_VERSION,
	E_PMINFO_PKGINFO_PROP_PACKAGE_INSTALL_LOCATION,
	E_PMINFO_PKGINFO_PROP_PACKAGE_INSTALLED_STORAGE,
	E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_NAME,
	E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_EMAIL,
	E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_HREF,
	E_PMINFO_PKGINFO_PROP_PACKAGE_PRIVILEGE,
	E_PMINFO_PKGINFO_PROP_PACKAGE_RES_TYPE,
	E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_STR = E_PMINFO_PKGINFO_PROP_PACKAGE_RES_TYPE
} pkgmgrinfo_pkginfo_filter_prop_str;

/*Boolean properties for filtering based on package info*/
typedef enum _pkgmgrinfo_pkginfo_filter_prop_bool {
	E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_BOOL = 201,
	E_PMINFO_PKGINFO_PROP_PACKAGE_REMOVABLE = E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_BOOL,
	E_PMINFO_PKGINFO_PROP_PACKAGE_PRELOAD,
	E_PMINFO_PKGINFO_PROP_PACKAGE_READONLY,
	E_PMINFO_PKGINFO_PROP_PACKAGE_UPDATE,
	E_PMINFO_PKGINFO_PROP_PACKAGE_APPSETTING,
	E_PMINFO_PKGINFO_PROP_PACKAGE_NODISPLAY_SETTING,
	E_PMINFO_PKGINFO_PROP_PACKAGE_SUPPORT_DISABLE,
	E_PMINFO_PKGINFO_PROP_PACKAGE_DISABLE,
	E_PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE,
	E_PMINFO_PKGINFO_PROP_PACKAGE_SYSTEM,
	E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_BOOL = E_PMINFO_PKGINFO_PROP_PACKAGE_SYSTEM
} pkgmgrinfo_pkginfo_filter_prop_bool;

/*Integer properties for filtering based on package info*/
typedef enum _pkgmgrinfo_pkginfo_filter_prop_int {
	E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_INT = 301,
	E_PMINFO_PKGINFO_PROP_PACKAGE_SIZE = E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_INT,
	E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_INT = E_PMINFO_PKGINFO_PROP_PACKAGE_SIZE
} pkgmgrinfo_pkginfo_filter_prop_int;

/*String properties for filtering based on app info*/
typedef enum _pkgmgrinfo_appinfo_filter_prop_str {
	E_PMINFO_APPINFO_PROP_APP_MIN_STR = 401,
	E_PMINFO_APPINFO_PROP_APP_ID = E_PMINFO_APPINFO_PROP_APP_MIN_STR,
	E_PMINFO_APPINFO_PROP_APP_COMPONENT,
	E_PMINFO_APPINFO_PROP_APP_EXEC,
	E_PMINFO_APPINFO_PROP_APP_ICON,
	E_PMINFO_APPINFO_PROP_APP_TYPE,
	E_PMINFO_APPINFO_PROP_APP_OPERATION,
	E_PMINFO_APPINFO_PROP_APP_URI,
	E_PMINFO_APPINFO_PROP_APP_MIME,
	E_PMINFO_APPINFO_PROP_APP_HWACCELERATION,
	E_PMINFO_APPINFO_PROP_APP_CATEGORY,
	E_PMINFO_APPINFO_PROP_APP_SCREENREADER,
	E_PMINFO_APPINFO_PROP_APP_PACKAGE,
	E_PMINFO_APPINFO_PROP_APP_INSTALLED_STORAGE,
	E_PMINFO_APPINFO_PROP_PRIVILEGE,
	E_PMINFO_APPINFO_PROP_APP_MAX_STR = E_PMINFO_APPINFO_PROP_PRIVILEGE
} pkgmgrinfo_appinfo_filter_prop_str;

/*Boolean properties for filtering based on app info*/
typedef enum _pkgmgrinfo_appinfo_filter_prop_bool {
	E_PMINFO_APPINFO_PROP_APP_MIN_BOOL = 501,
	E_PMINFO_APPINFO_PROP_APP_NODISPLAY = E_PMINFO_APPINFO_PROP_APP_MIN_BOOL,
	E_PMINFO_APPINFO_PROP_APP_MULTIPLE,
	E_PMINFO_APPINFO_PROP_APP_ONBOOT,
	E_PMINFO_APPINFO_PROP_APP_AUTORESTART,
	E_PMINFO_APPINFO_PROP_APP_TASKMANAGE,
	E_PMINFO_APPINFO_PROP_APP_LAUNCHCONDITION,
	E_PMINFO_APPINFO_PROP_APP_UI_GADGET,
	E_PMINFO_APPINFO_PROP_APP_DISABLE,
	E_PMINFO_APPINFO_PROP_APP_SUPPORT_DISABLE,
	E_PMINFO_APPINFO_PROP_APP_CHECK_STORAGE,
	E_PMINFO_APPINFO_PROP_PKG_DISABLE,
	E_PMINFO_APPINFO_PROP_APP_MAX_BOOL = E_PMINFO_APPINFO_PROP_PKG_DISABLE
} pkgmgrinfo_appinfo_filter_prop_bool;

/*Integer properties for filtering based on app info*/
typedef enum _pkgmgrinfo_appinfo_filter_prop_int {
	/*Currently No Fields*/
	E_PMINFO_APPINFO_PROP_APP_MIN_INT = 601,
	E_PMINFO_APPINFO_PROP_APP_SUPPORT_MODE = E_PMINFO_APPINFO_PROP_APP_MIN_INT,
	E_PMINFO_APPINFO_PROP_APP_MAX_INT = E_PMINFO_APPINFO_PROP_APP_SUPPORT_MODE
} pkgmgrinfo_appinfo_filter_prop_int;

/*Integer properties for filtering based on app info*/
typedef enum _pkgmgrinfo_pkginfo_filter_prop_range {
	/*Currently No Fields*/
	E_PMINFO_PKGINFO_PROP_RANGE_MIN_INT = 701,
	E_PMINFO_PKGINFO_PROP_RANGE_BASIC,
	E_PMINFO_PKGINFO_PROP_RANGE_MAX_INT = E_PMINFO_PKGINFO_PROP_RANGE_BASIC
} pkgmgrinfo_pkginfo_filter_prop_range;

typedef enum _pkgmgrinfo_pkginfo_join_flag {
	E_PMINFO_PKGINFO_JOIN_LOCALIZED_INFO = 0x0001,
	E_PMINFO_PKGINFO_JOIN_PRIVILEGE_INFO = 0x0002,
	E_PMINFO_PKGINFO_JOIN_RES_INFO = 0x0004,
	E_PMINFO_PKGINFO_JOIN_METADATA = 0x0008,
} pkgmgrinfo_pkginfo_join_flag;

typedef enum _pkgmgrinfo_appinfo_join_flag {
	E_PMINFO_APPINFO_JOIN_LOCALIZED_INFO = 0x0001,
	E_PMINFO_APPINFO_JOIN_CATEGORY = 0x0002,
	E_PMINFO_APPINFO_JOIN_APP_CONTROL = 0x0004,
	E_PMINFO_APPINFO_JOIN_METADATA = 0x0008,
	E_PMINFO_APPINFO_JOIN_PRIVILEGE = 0x0010,
} pkgmgrinfo_appinfo_join_flag;

typedef enum _pkgmgrinfo_appinfo_disable_type {
	E_APPINFO_DISABLE_TYPE_PKG = 0,
	E_APPINFO_DISABLE_TYPE_APP
} pkgmgrinfo_appinfo_disable_type;

typedef struct _pkgmgr_pkginfo_x {
	uid_t uid;
	package_x *pkg_info;
	char *locale;
} pkgmgr_pkginfo_x;

typedef struct _pkgmgr_appinfo_x {
	const char *package;
	char *locale;
	pkgmgrinfo_app_component app_component;
	application_x *app_info;
} pkgmgr_appinfo_x;

/*For filter APIs*/
typedef struct _pkgmgrinfo_filter_x {
	uid_t uid;
	GSList *list;
	GSList *list_metadata;
	GSList *list_pkg_metadata;
	bool cache_flag;	/* flag for pkginfo-server used to make cache */
} pkgmgrinfo_filter_x;

typedef struct _pkgmgrinfo_node_x {
	int prop;
	char *key;
	char *value;
} pkgmgrinfo_node_x;

typedef struct _pkgmgrinfo_metadata_node_x {
	char *key;
	char *value;
} pkgmgrinfo_metadata_node_x;

typedef struct _pkgmgrinfo_appcontrol_x {
	int operation_count;
	int uri_count;
	int mime_count;
	int subapp_count;
	char **operation;
	char **uri;
	char **mime;
	char **subapp;
} pkgmgrinfo_appcontrol_x;

typedef struct _pkgmgr_certinfo_x {
	int for_all_users;
	char *pkgid;
	char *cert_value;
	char *cert_info[MAX_CERT_TYPE];	/*certificate info*/
	int cert_id[MAX_CERT_TYPE];		/*certificate ID in index table*/
} pkgmgr_certinfo_x;

/* TODO: refine below structures */
#define PKG_TYPE_STRING_LEN_MAX	128
#define PKG_NAME_STRING_LEN_MAX	128
#define PKG_VERSION_STRING_LEN_MAX	128
#define PKG_VALUE_STRING_LEN_MAX 512
#define PKG_URL_STRING_LEN_MAX 1024
#define PKG_LABEL_STRING_LEN_MAX 128
#define PKG_PATH_STRING_LEN_MAX 512
#define PKG_DEP_TYPE_STRING_LEN_MAX 128

typedef struct _package_manager_pkg_info_t {
	char pkg_type[PKG_TYPE_STRING_LEN_MAX];
	char pkg_name[PKG_NAME_STRING_LEN_MAX];
	char pkgid[PKG_NAME_STRING_LEN_MAX];
	char version[PKG_VERSION_STRING_LEN_MAX];
	struct _package_manager_pkg_info_t *next;
} package_manager_pkg_info_t;

typedef struct _package_manager_pkg_dependency_info_t {
	char pkgid[PKG_NAME_STRING_LEN_MAX];
	char type[PKG_DEP_TYPE_STRING_LEN_MAX];
	char required_version[PKG_VERSION_STRING_LEN_MAX];
} pkg_dependency_info_t;

typedef struct _package_manager_pkg_detail_info_t {
	char pkg_type[PKG_TYPE_STRING_LEN_MAX];
	char pkg_name[PKG_NAME_STRING_LEN_MAX];
	char pkgid[PKG_NAME_STRING_LEN_MAX];
	char version[PKG_VERSION_STRING_LEN_MAX];
	char api_version[PKG_VERSION_STRING_LEN_MAX];
	char pkg_description[PKG_VALUE_STRING_LEN_MAX];
	char min_platform_version[PKG_VERSION_STRING_LEN_MAX];
	time_t installed_time;	/* installed time it must be GMT+0 time */
	size_t installed_size;		/* installed total size */
	size_t app_size;			/* installed app size */
	size_t data_size;			/* data size which is made on run time */
	char optional_id[PKG_NAME_STRING_LEN_MAX]; /*package ID if exists */
	void *pkg_optional_info;
	char label[PKG_LABEL_STRING_LEN_MAX];
	char author[PKG_VALUE_STRING_LEN_MAX];
	char *icon_buf;
	size_t icon_size;
	GList *privilege_list;
	GList *dependency_list;
} package_manager_pkg_detail_info_t;

typedef void (*_pkg_plugin_unload)(void);
typedef int (*_pkg_plugin_pkg_is_installed) (const char *pkgid);
typedef int (*_pkg_plugin_get_installed_pkg_list)(
		const char *category, const char *option,
		package_manager_pkg_info_t **list, int *count);
typedef int (*_pkg_plugin_get_pkg_detail_info)(const char *pkgid,
		package_manager_pkg_detail_info_t *pkg_detail_info);
typedef int (*_pkg_plugin_get_pkg_detail_info_from_package)(
		const char *pkg_path,
		package_manager_pkg_detail_info_t *pkg_detail_info);

typedef struct _pkg_plugin_set {
	char pkg_type[PKG_TYPE_STRING_LEN_MAX];
	void *plugin_handle;
	_pkg_plugin_unload plugin_on_unload;
	_pkg_plugin_pkg_is_installed pkg_is_installed;
	_pkg_plugin_get_installed_pkg_list get_installed_pkg_list;
	_pkg_plugin_get_pkg_detail_info get_pkg_detail_info;
	_pkg_plugin_get_pkg_detail_info_from_package
	get_pkg_detail_info_from_package;
} pkg_plugin_set;

typedef struct _pkgmgrinfo_privilege_x {
	pkgmgrinfo_privilege_category category;
	void *priv;
} pkgmgrinfo_privilege_x;

pkgmgrinfo_pkginfo_filter_prop_str _pminfo_pkginfo_convert_to_prop_str(const char *property);
pkgmgrinfo_pkginfo_filter_prop_int _pminfo_pkginfo_convert_to_prop_int(const char *property);
pkgmgrinfo_pkginfo_filter_prop_bool _pminfo_pkginfo_convert_to_prop_bool(const char *property);

pkgmgrinfo_appinfo_filter_prop_str _pminfo_appinfo_convert_to_prop_str(const char *property);
pkgmgrinfo_appinfo_filter_prop_int _pminfo_appinfo_convert_to_prop_int(const char *property);
pkgmgrinfo_appinfo_filter_prop_bool _pminfo_appinfo_convert_to_prop_bool(const char *property);

pkgmgrinfo_pkginfo_filter_prop_range _pminfo_pkginfo_convert_to_prop_range(const char *property);

void _pkgmgrinfo_node_destroy(pkgmgrinfo_node_x *node);

int _check_create_cert_db(void);
int __get_filter_condition(gpointer data, uid_t uid, char **condition, GList **param);
int __get_pkg_metadata_filter_condition(gpointer data, char **condition, GList **param);
int __get_metadata_filter_condition(gpointer data, char **condition, GList **param);
int _add_icon_info_into_list(const char *locale, char *value, GList **icon);
int _add_label_info_into_list(const char *locale, char *value, GList **label);
int __pkginfo_check_installed_storage(package_x *pkginfo);
int __appinfo_check_installed_storage(application_x *appinfo);
char *__get_type_from_path(const char *pkg_path);
pkg_plugin_set *__load_library(const char *pkg_type);
void __unload_library(const char *pkg_type);

#define GLOBAL_USER tzplatform_getuid(TZ_SYS_GLOBALAPP_USER)
#define REGULAR_USER 5000
static inline uid_t _getuid(void)
{
	uid_t uid = getuid();

	if (uid < REGULAR_USER)
		return tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
	else
		return uid;
}

#ifdef __cplusplus
}
#endif

#endif  /* __PKGMGRINFO_PRIVATE_H__ */
