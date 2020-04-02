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

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/smack.h>
#include <linux/limits.h>
#include <libgen.h>
#include <sys/stat.h>

#include <sqlite3.h>
#include <glib.h>

#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgr-info.h"

static bool _get_bool_value(const char *str)
{
	if (str && !strcmp(str, "true"))
		return true;
	else
		return false;
}

static gint __compare_func(gconstpointer data1, gconstpointer data2)
{
	pkgmgrinfo_node_x *node1 = (pkgmgrinfo_node_x *)data1;
	pkgmgrinfo_node_x *node2 = (pkgmgrinfo_node_x *)data2;
	if (node1->prop == node2->prop)
		return 0;
	else if (node1->prop > node2->prop)
		return 1;
	else
		return -1;
}

static gint __pkg_disable_chk_func(gconstpointer data1, gconstpointer data2)
{
	pkgmgrinfo_node_x *node = (pkgmgrinfo_node_x *)data1;

	if (node->prop == E_PMINFO_PKGINFO_PROP_PACKAGE_DISABLE)
		return 0;
	else
		return 1;
}

static void __destroy_each_node(gpointer data, gpointer user_data)
{
	ret_if(data == NULL);
	pkgmgrinfo_node_x *node = (pkgmgrinfo_node_x *)data;
	if (node->value) {
		free(node->value);
		node->value = NULL;
	}
	if (node->key) {
		free(node->key);
		node->key = NULL;
	}
	free(node);
	node = NULL;
}

static void __destroy_metadata_node(gpointer data)
{
	pkgmgrinfo_metadata_node_x *node = (pkgmgrinfo_metadata_node_x *)data;
	if (node->key)
		free(node->key);
	if (node->value)
		free(node->value);
	free(node);
}

static void __cleanup_pkginfo(pkgmgr_pkginfo_x *data)
{
	ret_if(data == NULL);
	if (data->locale) {
		free((void *)data->locale);
		data->locale = NULL;
	}

	pkgmgrinfo_basic_free_package(data->pkg_info);
	free((void *)data);
	data = NULL;
	return;
}

long long _pkgmgr_calculate_dir_size(char *dirname)
{
	long long total = 0;
	long long ret = 0;
	int q = 0; /*quotient*/
	int r = 0; /*remainder*/
	DIR *dp = NULL;
	struct dirent *ep;
	struct stat fileinfo;
	char abs_filename[FILENAME_MAX] = { 0, };
	retvm_if(dirname == NULL, PMINFO_R_ERROR, "dirname is NULL");

	dp = opendir(dirname);
	if (dp == NULL) {
		_LOGE("Couldn't open the directory\n");
		return -1;
	}

	for (ep = readdir(dp); ep != NULL; ep = readdir(dp)) {
		if (!strcmp(ep->d_name, ".") ||
			!strcmp(ep->d_name, "..")) {
			continue;
		}
		snprintf(abs_filename, FILENAME_MAX, "%s/%s", dirname,
			 ep->d_name);
		if (lstat(abs_filename, &fileinfo) < 0)
			perror(abs_filename);
		else {
			if (S_ISDIR(fileinfo.st_mode)) {
				total += fileinfo.st_size;
				if (strcmp(ep->d_name, ".")
				    && strcmp(ep->d_name, "..")) {
					ret = _pkgmgr_calculate_dir_size
					    (abs_filename);
					total = total + ret;
				}
			} else if (S_ISLNK(fileinfo.st_mode)) {
				continue;
			} else {
				/*It is a file. Calculate the actual
				size occupied (in terms of 4096 blocks)*/
			q = (fileinfo.st_size / BLOCK_SIZE);
			r = (fileinfo.st_size % BLOCK_SIZE);
			if (r)
				q = q + 1;
			total += q * BLOCK_SIZE;
			}
		}
	}
	(void)closedir(dp);
	return total;

}

static int _pkginfo_add_description_info_into_list(const char *locale,
		char *record, GList **description)
{
	description_x *info;

	info = calloc(1, sizeof(description_x));
	if (info == NULL) {
		LOGE("out of memory");
		return PMINFO_R_ERROR;
	}
	info->lang = strdup(locale);
	info->text = record;
	*description = g_list_prepend(*description, info);

	return PMINFO_R_OK;
}

static int _pkginfo_get_plugin_execution_info(sqlite3 *db, const char *pkgid,
		GList **plugins)
{
	static const char query_raw[] =
		"SELECT appid, plugin_type, plugin_name FROM package_plugin_info "
		"WHERE pkgid=%Q";
	int ret;
	char *query;
	sqlite3_stmt *stmt;
	plugin_x *plugin;

	query = sqlite3_mprintf(query_raw, pkgid);
	if (query == NULL) {
		LOGE("out of memory");
		return PMINFO_R_ERROR;
	}

	ret = sqlite3_prepare_v2(db, query, strlen(query),
			&stmt, NULL);
	sqlite3_free(query);
	if (ret != SQLITE_OK) {
		LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		plugin = calloc(1, sizeof(plugin_x));
		if (!plugin) {
			LOGE("out of memory");
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}
		plugin->pkgid = strdup(pkgid);
		_save_column_str(stmt, 0, &plugin->appid);
		_save_column_str(stmt, 1, &plugin->plugin_type);
		_save_column_str(stmt, 2, &plugin->plugin_name);
		*plugins = g_list_prepend(*plugins,
				(gpointer)plugin);
	}

	sqlite3_finalize(stmt);

	return PMINFO_R_OK;
}

static int _pkginfo_get_privilege(sqlite3 *db, const char *pkgid,
		GList **privileges)
{
	static const char query_raw[] =
		"SELECT DISTINCT privilege, type FROM package_privilege_info "
		"WHERE package=%Q";
	int ret;
	char *query;
	sqlite3_stmt *stmt;
	privilege_x *privilege;

	query = sqlite3_mprintf(query_raw, pkgid);
	if (query == NULL) {
		LOGE("out of memory");
		return PMINFO_R_ERROR;
	}

	ret = sqlite3_prepare_v2(db, query, strlen(query),
			&stmt, NULL);
	sqlite3_free(query);
	if (ret != SQLITE_OK) {
		LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		privilege = calloc(1, sizeof(privilege_x));
		if (!privilege) {
			LOGE("failed to alloc memory");
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}
		_save_column_str(stmt, 0, &privilege->value);
		_save_column_str(stmt, 1, &privilege->type);
		*privileges = g_list_prepend(*privileges,
				(gpointer)privilege);
	}

	sqlite3_finalize(stmt);

	return PMINFO_R_OK;
}

static int _pkginfo_get_appdefined_privilege(sqlite3 *db, const char *pkgid,
		GList **privileges)
{
	static const char query_raw[] =
		"SELECT DISTINCT privilege, license, type FROM "
		"package_appdefined_privilege_info WHERE package=%Q";
	int ret;
	char *query;
	sqlite3_stmt *stmt;
	appdefined_privilege_x *privilege;

	query = sqlite3_mprintf(query_raw, pkgid);
	if (query == NULL) {
		LOGE("out of memory");
		return PMINFO_R_ERROR;
	}

	ret = sqlite3_prepare_v2(db, query, strlen(query),
			&stmt, NULL);
	sqlite3_free(query);
	if (ret != SQLITE_OK) {
		LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		privilege = calloc(1, sizeof(appdefined_privilege_x));
		if (!privilege) {
			LOGE("failed to alloc memory");
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}
		_save_column_str(stmt, 0, &privilege->value);
		_save_column_str(stmt, 1, &privilege->license);
		_save_column_str(stmt, 2, &privilege->type);
		*privileges = g_list_prepend(*privileges,
				(gpointer)privilege);
	}

	sqlite3_finalize(stmt);

	return PMINFO_R_OK;
}

static int _pkginfo_get_dependency(sqlite3 *db, const char *pkgid,
		GList **dependencies)
{
	static const char query_raw[] =
		"SELECT DISTINCT depends_on, type, required_version "
		"FROM package_dependency_info WHERE package=%Q";
	int ret;
	char *query;
	sqlite3_stmt *stmt;
	dependency_x *dependency;

	query = sqlite3_mprintf(query_raw, pkgid);
	if (query == NULL) {
		LOGE("out of memory");
		return PMINFO_R_ERROR;
	}

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	sqlite3_free(query);
	if (ret != SQLITE_OK) {
		LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		dependency = calloc(1, sizeof(dependency_x));
		if (!dependency) {
			LOGE("failed to alloc memory");
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}
		_save_column_str(stmt, 0, &dependency->depends_on);
		_save_column_str(stmt, 1, &dependency->type);
		_save_column_str(stmt, 2, &dependency->required_version);
		*dependencies = g_list_prepend(*dependencies,
				(gpointer)dependency);
	}

	sqlite3_finalize(stmt);

	return PMINFO_R_OK;
}

static const char join_localized_info[] =
	" LEFT OUTER JOIN package_localized_info"
	"  ON pi.package=package_localized_info.package"
	"  AND package_localized_info.package_locale=?";
static const char join_privilege_info[] =
	" LEFT OUTER JOIN package_privilege_info"
	"  ON pi.package=package_privilege_info.package";

static int _get_filtered_query(pkgmgrinfo_filter_x *filter,
		const char *locale, uid_t uid, char **query, GList **bind_params)
{
	int joined = 0;
	int size;
	char buf[MAX_QUERY_LEN] = { '\0' };
	char buf2[MAX_QUERY_LEN] = { '\0' };
	char *condition = NULL;
	GSList *list = NULL;

	if (filter == NULL)
		return PMINFO_R_OK;

	snprintf(buf, sizeof(buf), "%s", " WHERE 1=1 ");
	for (list = filter->list; list; list = list->next) {
		joined |= __get_filter_condition(list->data, uid, &condition,
				bind_params);
		if (condition == NULL)
			continue;

		strncat(buf, " AND ", sizeof(buf) - strlen(buf) - 1);

		strncat(buf, condition, sizeof(buf) - strlen(buf) - 1);
		free(condition);
		condition = NULL;
	}

	if (joined & E_PMINFO_PKGINFO_JOIN_LOCALIZED_INFO) {
		strncat(buf2, join_localized_info, sizeof(buf2) - strlen(buf2) - 1);
		*bind_params = g_list_append(*bind_params, strdup(locale));
	}
	if (joined & E_PMINFO_PKGINFO_JOIN_PRIVILEGE_INFO)
		strncat(buf2, join_privilege_info, sizeof(buf2) - strlen(buf2) - 1);

	size = strlen(buf2) + strlen(buf) + 1;
	*query = (char *)calloc(1, size);
	if (*query == NULL)
		return PMINFO_R_ERROR;
	snprintf(*query, size, "%s%s", buf2, buf);

	return PMINFO_R_OK;
}

static void __free_packages(gpointer data)
{
	pkgmgrinfo_basic_free_package((package_x *)data);
}

static bool __check_disable_filter_exist(pkgmgrinfo_filter_x *filter)
{
	GSList *link;

	if (filter == NULL)
		return false;

	link = g_slist_find_custom(filter->list, NULL, __pkg_disable_chk_func);
	if (link)
		return true;

	return false;
}

static int __bind_params(sqlite3_stmt *stmt, GList *params)
{
	GList *tmp_list = NULL;
	int idx = 0;
	int ret;

	if (stmt == NULL || params == NULL)
		return PMINFO_R_EINVAL;

	tmp_list = params;
	while (tmp_list) {
		ret = sqlite3_bind_text(stmt, ++idx, (char *)tmp_list->data, -1, SQLITE_STATIC);
		if (ret != SQLITE_OK)
			return PMINFO_R_ERROR;
		tmp_list = tmp_list->next;
	}

	return PMINFO_R_OK;
}

static bool __check_package_storage_status(pkgmgrinfo_filter_x *tmp_filter)
{
	GSList *tmp_list = NULL;
	pkgmgrinfo_node_x *tmp_node = NULL;
	int property = -1;

	property = _pminfo_pkginfo_convert_to_prop_bool(PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE);
	for (tmp_list = tmp_filter->list; tmp_list != NULL;
			tmp_list = g_slist_next(tmp_list)) {
		tmp_node = (pkgmgrinfo_node_x *)tmp_list->data;
		if (property == tmp_node->prop) {
			if (strcmp(tmp_node->value, "true") == 0)
				return true;
			else
				return false;
		}
	}
	return true;
}

static int _pkginfo_get_packages(uid_t uid, const char *locale,
		pkgmgrinfo_filter_x *filter, int flag, GHashTable *packages)
{
	static const char query_raw[] =
		"SELECT DISTINCT pi.package, pi.installed_storage, pi.external_path";
	static const char query_basic[] =
		", pi.package_version, pi.install_location, "
		"pi.package_removable, pi.package_preload, pi.package_readonly, "
		"pi.package_update, pi.package_appsetting, pi.package_system, "
		"pi.package_type, pi.package_size, pi.installed_time, "
		"pi.storeclient_id, pi.mainapp_id, pi.package_url, pi.root_path, "
		"pi.csc_path, pi.package_nodisplay, pi.package_api_version, "
		"pi.package_support_disable, pi.package_tep_name, "
		"pi.package_zip_mount_file, pi.package_support_mode";
	static const char query_author[] =
		", pi.author_name, pi.author_email, pi.author_href";
	static const char query_label[] =
		", COALESCE("
		"(SELECT package_label FROM package_localized_info WHERE pi.package=package AND package_locale=?), "
		"(SELECT package_label FROM package_localized_info WHERE pi.package=package AND package_locale='No Locale'))";
	static const char query_icon[] =
		", COALESCE("
		"(SELECT package_icon FROM package_localized_info WHERE pi.package=package AND package_locale=?), "
		"(SELECT package_icon FROM package_localized_info WHERE pi.package=package AND package_locale='No Locale'))";
	static const char query_description[] =
		", COALESCE("
		"(SELECT package_description FROM package_localized_info WHERE pi.package=package AND package_locale=?), "
		"(SELECT package_description FROM package_localized_info WHERE pi.package=package AND package_locale='No Locale'))";
	static const char query_from_clause[] = " FROM package_info as pi";
	int ret = PMINFO_R_ERROR;
	int idx = 0;
	char *dbpath;
	char *tmp_record = NULL;
	char *constraints = NULL;
	char query[MAX_QUERY_LEN] = { '\0' };
	package_x *info = NULL;
	author_x *author = NULL;
	GList *bind_params = NULL;
	sqlite3 *db;
	sqlite3_stmt *stmt = NULL;
	pkgmgrinfo_filter_x *tmp_filter = NULL;
	bool is_check_storage = true;
	const uid_t global_user_uid = GLOBAL_USER;

	dbpath = getUserPkgParserDBPathUID(uid);
	if (dbpath == NULL)
		return PMINFO_R_ERROR;

	ret = __open_db(dbpath, &db, SQLITE_OPEN_READONLY);
	if (ret != SQLITE_OK) {
		_LOGD("failed to open db(%s): %d", dbpath, ret);
		free(dbpath);
		return PMINFO_R_ERROR;
	}
	free(dbpath);

	if (filter != NULL) {
		tmp_filter = filter;
	} else {
		ret = pkgmgrinfo_pkginfo_filter_create((void *)&tmp_filter);
		if (ret != PMINFO_R_OK) {
			_LOGE("Failed to create filter");
			return PMINFO_R_ERROR;
		}
	}

	is_check_storage = __check_package_storage_status(tmp_filter);

	snprintf(query, MAX_QUERY_LEN - 1, "%s", query_raw);
	if (flag & PMINFO_APPINFO_GET_BASICINFO)
		strncat(query, query_basic, sizeof(query) - strlen(query) - 1);
	if (flag & PMINFO_PKGINFO_GET_AUTHOR)
		strncat(query, query_author, sizeof(query) - strlen(query) - 1);
	if (flag & PMINFO_PKGINFO_GET_LABEL) {
		strncat(query, query_label, sizeof(query) - strlen(query) - 1);
		bind_params = g_list_append(bind_params, strdup(locale));
	}
	if (flag & PMINFO_PKGINFO_GET_ICON) {
		strncat(query, query_icon, sizeof(query) - strlen(query) - 1);
		bind_params = g_list_append(bind_params, strdup(locale));
	}
	if (flag & PMINFO_PKGINFO_GET_DESCRIPTION) {
		strncat(query, query_description, sizeof(query) - strlen(query) - 1);
		bind_params = g_list_append(bind_params, strdup(locale));
	}

	strncat(query, query_from_clause, sizeof(query) - strlen(query) - 1);

	ret = _get_filtered_query(tmp_filter, locale, uid, &constraints, &bind_params);
	if (ret != PMINFO_R_OK) {
		LOGE("Failed to get WHERE clause");
		goto catch;
	}

	if (constraints)
		strncat(query, constraints, sizeof(query) - strlen(query) - 1);

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		LOGE("prepare failed: %s", sqlite3_errmsg(db));
		ret = PMINFO_R_ERROR;
		goto catch;
	}

	ret = __bind_params(stmt, bind_params);
	if (ret != SQLITE_OK) {
		LOGE("Failed to bind parameters");
		goto catch;
	}

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		info = calloc(1, sizeof(package_x));
		if (info == NULL) {
			LOGE("out of memory");
			ret = PMINFO_R_ERROR;
			goto catch;
		}
		idx = 0;
		_save_column_str(stmt, idx++, &info->package);
		_save_column_str(stmt, idx++, &info->installed_storage);
		_save_column_str(stmt, idx++, &info->external_path);

		if (flag & PMINFO_APPINFO_GET_BASICINFO) {
			_save_column_str(stmt, idx++, &info->version);
			_save_column_str(stmt, idx++, &info->installlocation);
			_save_column_str(stmt, idx++, &info->removable);
			_save_column_str(stmt, idx++, &info->preload);
			_save_column_str(stmt, idx++, &info->readonly);
			_save_column_str(stmt, idx++, &info->update);
			_save_column_str(stmt, idx++, &info->appsetting);
			_save_column_str(stmt, idx++, &info->system);
			_save_column_str(stmt, idx++, &info->type);
			_save_column_str(stmt, idx++, &info->package_size);
			_save_column_str(stmt, idx++, &info->installed_time);
			_save_column_str(stmt, idx++, &info->storeclient_id);
			_save_column_str(stmt, idx++, &info->mainapp_id);
			_save_column_str(stmt, idx++, &info->package_url);
			_save_column_str(stmt, idx++, &info->root_path);
			_save_column_str(stmt, idx++, &info->csc_path);
			_save_column_str(stmt, idx++, &info->nodisplay_setting);
			_save_column_str(stmt, idx++, &info->api_version);
			_save_column_str(stmt, idx++, &info->support_disable);
			_save_column_str(stmt, idx++, &info->tep_name);
			_save_column_str(stmt, idx++, &info->zip_mount_file);
			_save_column_str(stmt, idx++, &info->support_mode);
		}

		info->for_all_users =
			strdup((uid != global_user_uid) ? "false" : "true");

		if (_pkginfo_get_plugin_execution_info(db, info->package, &info->plugin)) {
			ret = PMINFO_R_ERROR;
			goto catch;
		}

		if (flag & PMINFO_PKGINFO_GET_AUTHOR) {
			/* TODO : author should be retrieved at package_localized_info */
			author = calloc(1, sizeof(author_x));
			if (author == NULL) {
				ret = PMINFO_R_ERROR;
				goto catch;
			}
			_save_column_str(stmt, idx++, &author->text);
			_save_column_str(stmt, idx++, &author->email);
			_save_column_str(stmt, idx++, &author->href);
			info->author = g_list_prepend(info->author, author);
		}

		if (flag & PMINFO_PKGINFO_GET_LABEL) {
			tmp_record = NULL;
			_save_column_str(stmt, idx++, &tmp_record);

			if (_add_label_info_into_list(locale, tmp_record, &info->label)) {
				ret = PMINFO_R_ERROR;
				goto catch;
			}
		}

		if (flag & PMINFO_PKGINFO_GET_ICON) {
			tmp_record = NULL;
			_save_column_str(stmt, idx++, &tmp_record);
			if (_add_icon_info_into_list(locale, tmp_record, &info->icon)) {
				ret = PMINFO_R_ERROR;
				goto catch;
			}
		}

		if (flag & PMINFO_PKGINFO_GET_DESCRIPTION) {
			tmp_record = NULL;
			_save_column_str(stmt, idx++, &tmp_record);
			if (_pkginfo_add_description_info_into_list(locale, tmp_record,
					&info->description)) {
				ret = PMINFO_R_ERROR;
				goto catch;
			}
		}

		if (flag & PMINFO_PKGINFO_GET_PRIVILEGE) {
			if (_pkginfo_get_privilege(db, info->package,
						&info->privileges)) {
				ret = PMINFO_R_ERROR;
				goto catch;
			}
		}

		if (flag & PMINFO_PKGINFO_GET_APPDEFINED_PRIVILEGE) {
			if (_pkginfo_get_appdefined_privilege(db, info->package,
						&info->appdefined_privileges)) {
				ret = PMINFO_R_ERROR;
				goto catch;
			}
		}

		if (flag & PMINFO_PKGINFO_GET_DEPENDENCY) {
			if (_pkginfo_get_dependency(db, info->package,
						&info->dependencies)) {
				ret = PMINFO_R_ERROR;
				goto catch;
			}
		}

		if (is_check_storage &&
				__pkginfo_check_installed_storage(info) != PMINFO_R_OK) {
			ret = PMINFO_R_ERROR;
			pkgmgrinfo_basic_free_package(info);
			info = NULL;
			continue;
		}

		g_hash_table_insert(packages, (gpointer)info->package,
				(gpointer)info);
	}

	ret = PMINFO_R_OK;

catch:
	sqlite3_finalize(stmt);
	sqlite3_close_v2(db);

	if (constraints)
		free(constraints);

	if (ret != PMINFO_R_OK && info != NULL)
		pkgmgrinfo_basic_free_package(info);

	if (filter == NULL)
		pkgmgrinfo_pkginfo_filter_destroy(tmp_filter);

	g_list_free_full(bind_params, free);

	return ret;
}

static int _pkginfo_get_filtered_foreach_pkginfo(uid_t uid,
		pkgmgrinfo_filter_x *filter, int flag,
		pkgmgrinfo_pkg_list_cb pkg_list_cb, void *user_data)
{
	int ret;
	char *locale;
	package_x *pkg;
	pkgmgr_pkginfo_x info;
	pkgmgrinfo_filter_x *tmp_filter = NULL;
	GHashTable *list;
	GHashTableIter iter;
	gpointer value;

	locale = _get_system_locale();
	if (locale == NULL)
		return PMINFO_R_ERROR;

	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			__free_packages);
	if (list == NULL) {
		free(locale);
		return PMINFO_R_ERROR;
	}

	if (filter != NULL) {
		tmp_filter = (pkgmgrinfo_filter_x *)filter;
	} else {
		ret = pkgmgrinfo_pkginfo_filter_create((void *)&tmp_filter);
		if (ret != PMINFO_R_OK) {
			_LOGE("Failed to create filter");
			g_hash_table_destroy(list);
			free(locale);
			return PMINFO_R_ERROR;
		}
	}

	if (__check_disable_filter_exist(tmp_filter) == false) {
		ret = pkgmgrinfo_pkginfo_filter_add_bool(tmp_filter,
				PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
		if (ret != PMINFO_R_OK) {
			_LOGE("Failed to add filter");
			g_hash_table_destroy(list);
			free(locale);
			if (filter == NULL)
				pkgmgrinfo_pkginfo_filter_destroy(tmp_filter);
			return PMINFO_R_ERROR;
		}
	}

	ret = _pkginfo_get_packages(uid, locale, tmp_filter,
			flag | PMINFO_PKGINFO_GET_BASICINFO, list);
	if (ret == PMINFO_R_OK && uid != GLOBAL_USER)
		ret = _pkginfo_get_packages(GLOBAL_USER, locale, tmp_filter,
				flag | PMINFO_PKGINFO_GET_BASICINFO, list);

	if (ret != PMINFO_R_OK) {
		g_hash_table_destroy(list);
		free(locale);
		if (filter == NULL)
			pkgmgrinfo_pkginfo_filter_destroy(tmp_filter);
		return PMINFO_R_ERROR;
	}

	g_hash_table_iter_init(&iter, list);
	while (g_hash_table_iter_next(&iter, NULL, &value)) {
		pkg = (package_x *)value;
		info.uid = uid;
		info.pkg_info = pkg;
		info.locale = locale;
		if (pkg_list_cb(&info, user_data) < 0)
			break;
	}

	g_hash_table_destroy(list);
	free(locale);

	if (filter == NULL)
		pkgmgrinfo_pkginfo_filter_destroy(tmp_filter);

	return PMINFO_R_OK;
}

static int _pkgmgrinfo_get_pkginfo(const char *pkgid, uid_t uid,
	pkgmgrinfo_pkginfo_filter_h filter, pkgmgrinfo_pkginfo_h *handle)
{
	int ret;
	char *locale;
	GHashTable *list;
	pkgmgr_pkginfo_x *info;

	if (pkgid == NULL || filter == NULL || handle == NULL) {
			LOGE("invalid parameter");
			return PMINFO_R_EINVAL;
	}

	locale = _get_system_locale();
	if (locale == NULL)
		return PMINFO_R_ERROR;

	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			__free_packages);
	if (list == NULL) {
		free(locale);
		return PMINFO_R_ERROR;
	}

	ret = _pkginfo_get_packages(uid, locale, filter,
			PMINFO_PKGINFO_GET_ALL, list);
	if (!g_hash_table_size(list) && uid != GLOBAL_USER)
		ret = _pkginfo_get_packages(GLOBAL_USER, locale, filter,
				PMINFO_PKGINFO_GET_ALL, list);

	if (ret != PMINFO_R_OK) {
		g_hash_table_destroy(list);
		free(locale);
		return ret;
	}

	if (!g_hash_table_size(list)) {
		_LOGD("pkginfo for [%s] is not existed for user [%d]",
				pkgid, uid);
		g_hash_table_destroy(list);
		free(locale);
		return PMINFO_R_ENOENT;
	}

	info = calloc(1, sizeof(pkgmgr_pkginfo_x));
	if (info == NULL) {
		_LOGE("out of memory");
		g_hash_table_destroy(list);
		free(locale);
		return PMINFO_R_ERROR;
	}

	info->uid = uid;
	info->pkg_info = (package_x *)g_hash_table_lookup(list, pkgid);
	info->locale = locale;

	/* just free list only */
	g_hash_table_steal(list, (gconstpointer)pkgid);
	g_hash_table_destroy(list);

	*handle = info;

	return ret;
}

API int pkgmgrinfo_pkginfo_get_usr_pkginfo(const char *pkgid, uid_t uid,
		pkgmgrinfo_pkginfo_h *handle)
{
	int ret;
	pkgmgrinfo_pkginfo_filter_h filter;

	if (pkgid == NULL || handle == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = pkgmgrinfo_pkginfo_filter_create(&filter);
	if (ret != PMINFO_R_OK)
		return ret;

	ret = pkgmgrinfo_pkginfo_filter_add_string(filter,
			PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_pkginfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
			PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_pkginfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = _pkgmgrinfo_get_pkginfo(pkgid, uid, filter, handle);
	pkgmgrinfo_pkginfo_filter_destroy(filter);

	return ret;
}

API int pkgmgrinfo_pkginfo_get_pkginfo(const char *pkgid,
		pkgmgrinfo_pkginfo_h *handle)
{
	return pkgmgrinfo_pkginfo_get_usr_pkginfo(pkgid, _getuid(), handle);
}

API int pkgmgrinfo_pkginfo_get_usr_disabled_pkginfo(const char *pkgid,
		uid_t uid, pkgmgrinfo_pkginfo_h *handle)
{
	int ret;
	char *locale;
	GHashTable *list;
	pkgmgrinfo_pkginfo_filter_h filter;
	pkgmgr_pkginfo_x *info;

	if (pkgid == NULL || handle == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	locale = _get_system_locale();
	if (locale == NULL)
		return PMINFO_R_ERROR;

	ret = pkgmgrinfo_pkginfo_filter_create(&filter);
	if (ret != PMINFO_R_OK) {
		free(locale);
		return ret;
	}

	ret = pkgmgrinfo_pkginfo_filter_add_string(filter,
			PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_pkginfo_filter_destroy(filter);
		free(locale);
		return PMINFO_R_ERROR;
	}

	ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
			PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, true);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_pkginfo_filter_destroy(filter);
		free(locale);
		return PMINFO_R_ERROR;
	}

	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			__free_packages);
	if (list == NULL) {
		pkgmgrinfo_pkginfo_filter_destroy(filter);
		free(locale);
		return PMINFO_R_ERROR;
	}

	ret = _pkginfo_get_packages(uid, locale, filter,
			PMINFO_PKGINFO_GET_ALL, list);
	if (!g_hash_table_size(list) && uid != GLOBAL_USER)
		ret = _pkginfo_get_packages(GLOBAL_USER, locale, filter,
				PMINFO_PKGINFO_GET_ALL, list);

	pkgmgrinfo_pkginfo_filter_destroy(filter);
	if (ret != PMINFO_R_OK) {
		g_hash_table_destroy(list);
		free(locale);
		return ret;
	}

	if (!g_hash_table_size(list)) {
		_LOGD("disabled pkginfo for [%s] is not existed for user [%d]",
				pkgid, uid);
		g_hash_table_destroy(list);
		free(locale);
		return PMINFO_R_ENOENT;
	}

	info = calloc(1, sizeof(pkgmgr_pkginfo_x));
	if (info == NULL) {
		_LOGE("out of memory");
		g_hash_table_destroy(list);
		free(locale);
		return PMINFO_R_ERROR;
	}

	info->uid = uid;
	info->pkg_info = (package_x *)g_hash_table_lookup(list, pkgid);
	info->locale = locale;

	/* just free list only */
	g_hash_table_steal(list, (gconstpointer)pkgid);
	g_hash_table_destroy(list);

	*handle = info;

	return ret;
}

API int pkgmgrinfo_pkginfo_get_usr_all_pkginfo(const char *pkgid, uid_t uid,
		pkgmgrinfo_pkginfo_h *handle)
{

	int ret;
	pkgmgrinfo_pkginfo_filter_h filter;

	if (pkgid == NULL || handle == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = pkgmgrinfo_pkginfo_filter_create(&filter);
	if (ret != PMINFO_R_OK)
		return ret;

	ret = pkgmgrinfo_pkginfo_filter_add_string(filter,
			PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_pkginfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
			PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE, false);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_pkginfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = _pkgmgrinfo_get_pkginfo(pkgid, uid, filter, handle);
	pkgmgrinfo_pkginfo_filter_destroy(filter);

	return ret;
}

API int pkgmgrinfo_pkginfo_get_disabled_pkginfo(const char *pkgid,
		pkgmgrinfo_pkginfo_h *handle)
{
	return pkgmgrinfo_pkginfo_get_usr_disabled_pkginfo(pkgid, _getuid(),
			handle);
}

API int pkgmgrinfo_pkginfo_get_all_pkginfo(const char *pkgid,
		pkgmgrinfo_pkginfo_h *handle)
{
	return pkgmgrinfo_pkginfo_get_usr_all_pkginfo(pkgid, _getuid(), handle);
}

API int pkgmgrinfo_pkginfo_get_usr_list_full(pkgmgrinfo_pkg_list_cb pkg_list_cb,
		int flag, void *user_data, uid_t uid)
{
	int ret;
	pkgmgrinfo_pkginfo_filter_h filter;

	if (pkg_list_cb == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	/* create an empty filter */
	ret = pkgmgrinfo_pkginfo_filter_create(&filter);
	if (ret != PMINFO_R_OK)
		return ret;

	ret = _pkginfo_get_filtered_foreach_pkginfo(uid, filter, flag,
			pkg_list_cb, user_data);

	pkgmgrinfo_pkginfo_filter_destroy(filter);

	return ret;
}

API int pkgmgrinfo_pkginfo_get_list_full(pkgmgrinfo_pkg_list_cb pkg_list_cb,
		int flag, void *user_data)
{
	return pkgmgrinfo_pkginfo_get_usr_list_full(pkg_list_cb, flag,
			user_data, _getuid());
}

API int pkgmgrinfo_pkginfo_get_usr_list(pkgmgrinfo_pkg_list_cb pkg_list_cb,
		void *user_data, uid_t uid)
{
	int ret;
	pkgmgrinfo_pkginfo_filter_h filter;

	if (pkg_list_cb == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	/* create an empty filter */
	ret = pkgmgrinfo_pkginfo_filter_create(&filter);
	if (ret != PMINFO_R_OK)
		return ret;

	ret = _pkginfo_get_filtered_foreach_pkginfo(uid, filter,
			PMINFO_PKGINFO_GET_ALL, pkg_list_cb, user_data);

	pkgmgrinfo_pkginfo_filter_destroy(filter);

	return ret;
}

API int pkgmgrinfo_pkginfo_get_list(pkgmgrinfo_pkg_list_cb pkg_list_cb,
		void *user_data)
{
	return pkgmgrinfo_pkginfo_get_usr_list(pkg_list_cb, user_data,
			_getuid());
}

API int pkgmgrinfo_pkginfo_get_usr_disabled_list(
		pkgmgrinfo_pkg_list_cb pkg_list_cb, void *user_data, uid_t uid)
{
	int ret;
	pkgmgrinfo_pkginfo_filter_h filter;

	if (pkg_list_cb == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = pkgmgrinfo_pkginfo_filter_create(&filter);
	if (ret != PMINFO_R_OK)
		return ret;

	ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
			PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, true);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_pkginfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = _pkginfo_get_filtered_foreach_pkginfo(uid, filter,
			PMINFO_PKGINFO_GET_ALL, pkg_list_cb, user_data);

	pkgmgrinfo_pkginfo_filter_destroy(filter);

	return ret;
}

API int pkgmgrinfo_pkginfo_get_disabled_list(pkgmgrinfo_pkg_list_cb pkg_list_cb,
		void *user_data)
{
	return pkgmgrinfo_pkginfo_get_usr_disabled_list(pkg_list_cb, user_data,
			_getuid());
}

API int pkgmgrinfo_pkginfo_get_pkgname(pkgmgrinfo_pkginfo_h handle, char **pkg_name)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(pkg_name == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->package == NULL)
		return PMINFO_R_ERROR;

	*pkg_name = (char *)info->pkg_info->package;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_pkgid(pkgmgrinfo_pkginfo_h handle, char **pkgid)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(pkgid == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->package == NULL)
		return PMINFO_R_ERROR;

	*pkgid = (char *)info->pkg_info->package;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_type(pkgmgrinfo_pkginfo_h handle, char **type)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(type == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->type == NULL)
		*type = "";
	else
		*type = (char *)info->pkg_info->type;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_version(pkgmgrinfo_pkginfo_h handle, char **version)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(version == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->version == NULL)
		*version = "";
	else
		*version = (char *)info->pkg_info->version;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_api_version(pkgmgrinfo_pkginfo_h handle, char **api_version)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(api_version == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->api_version == NULL)
		*api_version = "";
	else
		*api_version = (char *)info->pkg_info->api_version;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_tep_name(pkgmgrinfo_pkginfo_h handle, char **tep_name)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(tep_name == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->tep_name == NULL)
		return PMINFO_R_ERROR;

	*tep_name = (char *)info->pkg_info->tep_name;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_zip_mount_file(pkgmgrinfo_pkginfo_h handle, char **zip_mount_file)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(zip_mount_file == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->zip_mount_file == NULL)
		*zip_mount_file = "";
	else
		*zip_mount_file = (char *)info->pkg_info->zip_mount_file;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_external_image_path(pkgmgrinfo_pkginfo_h handle, char **ext_image_path)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(ext_image_path == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->external_path == NULL)
		return PMINFO_R_ENOENT;

	*ext_image_path = (char *)info->pkg_info->external_path;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_install_location(pkgmgrinfo_pkginfo_h handle, pkgmgrinfo_install_location *location)
{
	char *val;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(location == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->installlocation == NULL)
		return PMINFO_R_ERROR;

	val = (char *)info->pkg_info->installlocation;
	if (strcmp(val, "internal-only") == 0)
		*location = PMINFO_INSTALL_LOCATION_INTERNAL_ONLY;
	else if (strcmp(val, "prefer-external") == 0)
		*location = PMINFO_INSTALL_LOCATION_PREFER_EXTERNAL;
	else
		*location = PMINFO_INSTALL_LOCATION_AUTO;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_package_size(pkgmgrinfo_pkginfo_h handle, int *size)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
	char *temp = NULL;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(size == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->package_size == NULL) {
		temp = strdup("");
		if (temp == NULL) {
			_LOGE("out of memory");
			return PMINFO_R_ERROR;
		} else {
			info->pkg_info->package_size = temp;
		}
	}

	*size = atoi((char *)info->pkg_info->package_size);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_icon(pkgmgrinfo_pkginfo_h handle, char **icon)
{
	icon_x *ptr;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL");
	retvm_if(icon == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL");

	if (info->pkg_info == NULL || info->pkg_info->icon == NULL)
		return PMINFO_R_ERROR;

	ptr = (icon_x *)info->pkg_info->icon->data;
	if (ptr == NULL)
		return PMINFO_R_ERROR;

	/* TODO : should we return empty string if there was no icon? */
	if (ptr->text == NULL)
		*icon = "";
	else
		*icon = ptr->text;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_label(pkgmgrinfo_pkginfo_h handle, char **label)
{
	label_x *ptr;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL");
	retvm_if(label == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL");

	if (info->pkg_info == NULL || info->pkg_info->label == NULL)
		return PMINFO_R_ERROR;

	ptr = (label_x *)info->pkg_info->label->data;
	if (ptr == NULL)
		return PMINFO_R_ERROR;

	/* TODO : should we return empty string if there was no label? */
	if (ptr->text == NULL)
		*label = "";
	else
		*label = ptr->text;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_description(pkgmgrinfo_pkginfo_h handle, char **description)
{
	description_x *ptr;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(description == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->description == NULL)
		return PMINFO_R_ERROR;

	ptr = (description_x *)info->pkg_info->description->data;
	if (ptr == NULL)
		return PMINFO_R_ERROR;

	if (ptr->text == NULL)
		*description = "";
	else
		*description = (char *)ptr->text;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_author_name(pkgmgrinfo_pkginfo_h handle, char **author_name)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
	author_x *author;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(author_name == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->author == NULL)
		return PMINFO_R_ERROR;

	author = (author_x *)info->pkg_info->author->data;
	if (author == NULL)
		return PMINFO_R_ERROR;

	if (author->text == NULL)
		*author_name = "";
	else
		*author_name = (char *)author->text;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_author_email(pkgmgrinfo_pkginfo_h handle, char **author_email)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
	author_x *author;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(author_email == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->author == NULL)
		return PMINFO_R_ERROR;

	author = (author_x *)info->pkg_info->author->data;
	if (author == NULL)
		return PMINFO_R_ERROR;

	if (author->email == NULL)
		*author_email = "";
	else
		*author_email = (char *)author->email;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_author_href(pkgmgrinfo_pkginfo_h handle, char **author_href)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
	author_x *author;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(author_href == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->author == NULL)
		return PMINFO_R_ERROR;

	author = (author_x *)info->pkg_info->author->data;
	if (author == NULL)
		return PMINFO_R_ERROR;

	if (author->href == NULL)
		*author_href = "";
	else
		*author_href = (char *)author->href;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_installed_storage(pkgmgrinfo_pkginfo_h handle, pkgmgrinfo_installed_storage *storage)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(storage == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->installed_storage == NULL)
		return PMINFO_R_ERROR;

	if (strcmp(info->pkg_info->installed_storage, "installed_internal") == 0)
		*storage = PMINFO_INTERNAL_STORAGE;
	else if (strcmp(info->pkg_info->installed_storage, "installed_external") == 0)
		*storage = PMINFO_EXTERNAL_STORAGE;
	else if (strcmp(info->pkg_info->installed_storage, "installed_extended") == 0)
		*storage = PMINFO_EXTENDED_STORAGE;
	else
		return PMINFO_R_ERROR;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_installed_time(pkgmgrinfo_pkginfo_h handle, int *installed_time)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(installed_time == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->installed_time == NULL)
		return PMINFO_R_ERROR;

	*installed_time = atoi(info->pkg_info->installed_time);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_storeclientid(pkgmgrinfo_pkginfo_h handle, char **storeclientid)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(storeclientid == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->storeclient_id == NULL)
		*storeclientid = "";
	else
		*storeclientid = (char *)info->pkg_info->storeclient_id;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_mainappid(pkgmgrinfo_pkginfo_h handle, char **mainappid)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(mainappid == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->mainapp_id == NULL)
		return PMINFO_R_ERROR;

	*mainappid = (char *)info->pkg_info->mainapp_id;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_url(pkgmgrinfo_pkginfo_h handle, char **url)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(url == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->package_url == NULL)
		*url = "";
	else
		*url = (char *)info->pkg_info->package_url;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_root_path(pkgmgrinfo_pkginfo_h handle, char **path)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(path == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->root_path == NULL)
		return PMINFO_R_ERROR;

	*path = (char *)info->pkg_info->root_path;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_csc_path(pkgmgrinfo_pkginfo_h handle, char **path)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(path == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->csc_path == NULL)
		*path = "";
	else
		*path = (char *)info->pkg_info->csc_path;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_support_mode(pkgmgrinfo_pkginfo_h handle, int *support_mode)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(support_mode == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
	if (info->pkg_info->support_mode)
		*support_mode = atoi(info->pkg_info->support_mode);
	else
		*support_mode = 0;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_accessible(pkgmgrinfo_pkginfo_h handle, bool *accessible)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(accessible == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

#if 0 /* smack issue occured, check later */
	char *pkgid = NULL;
	pkgmgrinfo_pkginfo_get_pkgid(handle, &pkgid);
	if (pkgid == NULL) {
		 _LOGD("invalid func parameters\n");
		 return PMINFO_R_ERROR;
	}
	 _LOGD("pkgmgr_get_pkg_external_validation() called\n");

	FILE *fp = NULL;
	char app_mmc_path[FILENAME_MAX] = { 0, };
	char app_dir_path[FILENAME_MAX] = { 0, };
	char app_mmc_internal_path[FILENAME_MAX] = { 0, };
	snprintf(app_dir_path, FILENAME_MAX, "%s%s", PKG_INSTALLATION_PATH, pkgid);
	snprintf(app_mmc_path, FILENAME_MAX, "%s%s", PKG_SD_PATH, pkgid);
	snprintf(app_mmc_internal_path, FILENAME_MAX, "%s%s/.mmc", PKG_INSTALLATION_PATH, pkgid);

	/*check whether application is in external memory or not */
	fp = fopen(app_mmc_path, "r");
	if (fp == NULL) {
		_LOGD(" app path in external memory not accesible\n");
	} else {
		fclose(fp);
		fp = NULL;
		*accessible = 1;
		_LOGD("pkgmgr_get_pkg_external_validation() : SD_CARD \n");
		return PMINFO_R_OK;
	}

	/*check whether application is in internal or not */
	if (fp == NULL) {
		_LOGD(" app path in internal memory not accesible\n");
		*accessible = 0;
		return PMINFO_R_ERROR;
	} else {
		fclose(fp);
		/*check whether the application is installed in SD card
		but SD card is not present*/
		fp = fopen(app_mmc_internal_path, "r");
		if (fp == NULL) {
			*accessible = 1;
			_LOGD("pkgmgr_get_pkg_external_validation() : INTERNAL_MEM \n");
			return PMINFO_R_OK;
		} else {
			*accessible = 0;
			_LOGD("pkgmgr_get_pkg_external_validation() : ERROR_MMC_STATUS \n");
		}
		fclose(fp);
	}

	_LOGD("pkgmgr_get_pkg_external_validation() end\n");
#endif

	*accessible = 1;
	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_removable(pkgmgrinfo_pkginfo_h handle, bool *removable)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(removable == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->removable == NULL)
		return PMINFO_R_ERROR;

	*removable = _get_bool_value(info->pkg_info->removable);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_movable(pkgmgrinfo_pkginfo_h handle, bool *movable)
{
	char *val;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(movable == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->installlocation == NULL)
		return PMINFO_R_ERROR;

	val = (char *)info->pkg_info->installlocation;
	if (strcmp(val, "internal-only") == 0)
		*movable = 0;
	else
		*movable = 1;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_preload(pkgmgrinfo_pkginfo_h handle, bool *preload)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(preload == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->preload == NULL)
		return PMINFO_R_ERROR;

	*preload = _get_bool_value(info->pkg_info->preload);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_system(pkgmgrinfo_pkginfo_h handle, bool *system)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(system == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->system == NULL)
		return PMINFO_R_ERROR;

	*system = _get_bool_value(info->pkg_info->system);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_readonly(pkgmgrinfo_pkginfo_h handle, bool *readonly)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(readonly == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->readonly == NULL)
		return PMINFO_R_ERROR;

	*readonly = _get_bool_value(info->pkg_info->readonly);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_update(pkgmgrinfo_pkginfo_h handle, bool *update)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(update == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->update == NULL)
		return PMINFO_R_ERROR;

	*update = _get_bool_value(info->pkg_info->update);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_support_disable(pkgmgrinfo_pkginfo_h handle, bool *support_disable)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(support_disable == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->support_disable == NULL)
		return PMINFO_R_ERROR;

	*support_disable = _get_bool_value(info->pkg_info->support_disable);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_global(pkgmgrinfo_pkginfo_h handle, bool *global)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(global == NULL, PMINFO_R_EINVAL, "Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->for_all_users == NULL)
		return PMINFO_R_ERROR;

	*global = _get_bool_value(info->pkg_info->for_all_users);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_for_all_users(pkgmgrinfo_pkginfo_h handle, bool *for_all_users)
{
	return pkgmgrinfo_pkginfo_is_global(handle, for_all_users);
}

API int pkgmgrinfo_pkginfo_destroy_pkginfo(pkgmgrinfo_pkginfo_h handle)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");

	__cleanup_pkginfo(info);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_create(pkgmgrinfo_pkginfo_filter_h *handle)
{
	pkgmgrinfo_filter_x *filter;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "Filter handle output parameter is NULL\n");

	filter = (pkgmgrinfo_filter_x *)calloc(1, sizeof(pkgmgrinfo_filter_x));
	if (filter == NULL) {
		_LOGE("Out of Memory!!!");
		return PMINFO_R_ERROR;
	}

	*handle = filter;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_destroy(pkgmgrinfo_pkginfo_filter_h handle)
{
	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "Filter handle input parameter is NULL\n");

	if (filter->list) {
		g_slist_foreach(filter->list, __destroy_each_node, NULL);
		g_slist_free(filter->list);
	}

	g_slist_free_full(filter->list_metadata, __destroy_metadata_node);

	free(filter);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_add_int(pkgmgrinfo_pkginfo_filter_h handle,
				const char *property, const int value)
{
	char buf[PKG_VALUE_STRING_LEN_MAX] = {'\0'};
	char *val;
	GSList *link;
	int prop;
	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
	pkgmgrinfo_node_x *node;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "Filter handle input parameter is NULL\n");
	retvm_if(property == NULL, PMINFO_R_EINVAL, "Filter handle input parameter is NULL\n");

	prop = _pminfo_pkginfo_convert_to_prop_int(property);
	if (prop < E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_INT ||
		prop > E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_INT) {
		_LOGE("Invalid Integer Property\n");
		return PMINFO_R_EINVAL;
	}
	node = (pkgmgrinfo_node_x *)calloc(1, sizeof(pkgmgrinfo_node_x));
	if (node == NULL) {
		_LOGE("Out of Memory!!!\n");
		return PMINFO_R_ERROR;
	}
	snprintf(buf, PKG_VALUE_STRING_LEN_MAX - 1, "%d", value);
	val = strndup(buf, PKG_VALUE_STRING_LEN_MAX - 1);
	if (val == NULL) {
		_LOGE("Out of Memory\n");
		free(node);
		return PMINFO_R_ERROR;
	}
	node->prop = prop;
	node->value = val;
	/*If API is called multiple times for same property, we should override the previous values.
	Last value set will be used for filtering.*/
	link = g_slist_find_custom(filter->list, (gconstpointer)node, __compare_func);
	if (link)
		filter->list = g_slist_delete_link(filter->list, link);
	filter->list = g_slist_append(filter->list, (gpointer)node);
	return PMINFO_R_OK;

}

API int pkgmgrinfo_pkginfo_filter_add_bool(pkgmgrinfo_pkginfo_filter_h handle,
				const char *property, const bool value)
{
	char *val;
	GSList *link;
	int prop;
	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
	pkgmgrinfo_node_x *node;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "Filter handle input parameter is NULL\n");
	retvm_if(property == NULL, PMINFO_R_EINVAL, "Filter handle input parameter is NULL\n");

	prop = _pminfo_pkginfo_convert_to_prop_bool(property);
	if (prop < E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_BOOL ||
		prop > E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_BOOL) {
		_LOGE("Invalid Boolean Property\n");
		return PMINFO_R_EINVAL;
	}
	node = (pkgmgrinfo_node_x *)calloc(1, sizeof(pkgmgrinfo_node_x));
	if (node == NULL) {
		_LOGE("Out of Memory!!!\n");
		return PMINFO_R_ERROR;
	}
	if (value)
		val = strndup("true", 4);
	else
		val = strndup("false", 5);
	if (val == NULL) {
		_LOGE("Out of Memory\n");
		free(node);
		return PMINFO_R_ERROR;
	}
	node->prop = prop;
	node->value = val;
	/*If API is called multiple times for same property, we should override the previous values.
	Last value set will be used for filtering.*/
	link = g_slist_find_custom(filter->list, (gconstpointer)node, __compare_func);
	if (link)
		filter->list = g_slist_delete_link(filter->list, link);
	filter->list = g_slist_append(filter->list, (gpointer)node);
	return PMINFO_R_OK;

}

API int pkgmgrinfo_pkginfo_filter_add_string(pkgmgrinfo_pkginfo_filter_h handle,
				const char *property, const char *value)
{
	char *val;
	GSList *link;
	int prop;
	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
	pkgmgrinfo_node_x *node;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "Filter handle input parameter is NULL\n");
	retvm_if(property == NULL, PMINFO_R_EINVAL, "Filter handle input parameter is NULL\n");
	retvm_if(value == NULL, PMINFO_R_EINVAL, "Filter handle input parameter is NULL\n");

	prop = _pminfo_pkginfo_convert_to_prop_str(property);
	if (prop < E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_STR ||
		prop > E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_STR) {
		_LOGE("Invalid String Property\n");
		return PMINFO_R_EINVAL;
	}
	node = (pkgmgrinfo_node_x *)calloc(1, sizeof(pkgmgrinfo_node_x));
	if (node == NULL) {
		_LOGE("Out of Memory!!!\n");
		return PMINFO_R_ERROR;
	}
	if (strcmp(value, PMINFO_PKGINFO_INSTALL_LOCATION_AUTO) == 0)
		val = strndup("auto", PKG_STRING_LEN_MAX - 1);
	else if (strcmp(value, PMINFO_PKGINFO_INSTALL_LOCATION_INTERNAL) == 0)
		val = strndup("internal-only", PKG_STRING_LEN_MAX - 1);
	else if (strcmp(value, PMINFO_PKGINFO_INSTALL_LOCATION_EXTERNAL) == 0)
		val = strndup("prefer-external", PKG_STRING_LEN_MAX - 1);
	else if (strcmp(value, "installed_internal") == 0)
		val = strndup("installed_internal", PKG_STRING_LEN_MAX - 1);
	else if (strcmp(value, "installed_external") == 0)
		val = strndup("installed_external", PKG_STRING_LEN_MAX - 1);
	else
		val = strndup(value, PKG_STRING_LEN_MAX - 1);
	if (val == NULL) {
		_LOGE("Out of Memory\n");
		free(node);
		return PMINFO_R_ERROR;
	}
	node->prop = prop;
	node->value = val;
	/*If API is called multiple times for same property, we should override the previous values.
	Last value set will be used for filtering.*/
	link = g_slist_find_custom(filter->list, (gconstpointer)node, __compare_func);
	if (link)
		filter->list = g_slist_delete_link(filter->list, link);
	filter->list = g_slist_append(filter->list, (gpointer)node);
	return PMINFO_R_OK;

}

API int pkgmgrinfo_pkginfo_usr_filter_count(pkgmgrinfo_pkginfo_filter_h handle, int *count, uid_t uid)
{
	int ret;
	char *locale;
	GHashTable *list = NULL;

	if (handle == NULL || count == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	locale = _get_system_locale();
	if (locale == NULL)
		return PMINFO_R_ERROR;

	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			__free_packages);
	if (list == NULL) {
		free(locale);
		return PMINFO_R_ERROR;
	}

	if (__check_disable_filter_exist((pkgmgrinfo_filter_x *)handle) == false) {
		ret = pkgmgrinfo_pkginfo_filter_add_bool(handle,
				PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
		if (ret != PMINFO_R_OK) {
			free(locale);
			g_hash_table_destroy(list);
			return PMINFO_R_ERROR;
		}
	}

	ret = _pkginfo_get_packages(uid, locale,
			(pkgmgrinfo_filter_x *)handle, 0, list);
	if (ret == PMINFO_R_OK && uid != GLOBAL_USER)
		ret = _pkginfo_get_packages(GLOBAL_USER, locale, handle, 0,
				list);

	if (ret != PMINFO_R_OK) {
		g_hash_table_destroy(list);
		free(locale);
		return PMINFO_R_ERROR;
	}

	*count = g_hash_table_size(list);

	g_hash_table_destroy(list);
	free(locale);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_count(pkgmgrinfo_pkginfo_filter_h handle, int *count)
{
	return pkgmgrinfo_pkginfo_usr_filter_count(handle, count, _getuid());
}

API int pkgmgrinfo_pkginfo_usr_filter_foreach_pkginfo(
		pkgmgrinfo_pkginfo_filter_h handle,
		pkgmgrinfo_pkg_list_cb pkg_cb, void *user_data, uid_t uid)
{
	if (handle == NULL || pkg_cb == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	return _pkginfo_get_filtered_foreach_pkginfo(uid, handle,
			PMINFO_PKGINFO_GET_ALL, pkg_cb, user_data);
}

API int pkgmgrinfo_pkginfo_filter_foreach_pkginfo(pkgmgrinfo_pkginfo_filter_h handle,
				pkgmgrinfo_pkg_list_cb pkg_cb, void *user_data)
{
	return pkgmgrinfo_pkginfo_usr_filter_foreach_pkginfo(handle, pkg_cb, user_data, _getuid());
}

API int pkgmgrinfo_pkginfo_foreach_privilege(pkgmgrinfo_pkginfo_h handle,
			pkgmgrinfo_pkg_privilege_list_cb privilege_func, void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL");
	retvm_if(privilege_func == NULL, PMINFO_R_EINVAL, "Callback function is NULL");
	int ret;
	privilege_x *privilege;
	appdefined_privilege_x *appdefined_privilege;
	GList *tmp;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->pkg_info->privileges; tmp; tmp = tmp->next) {
		privilege = (privilege_x *)tmp->data;
		if (privilege == NULL)
			continue;
		ret = privilege_func(privilege->value, user_data);
		if (ret < 0)
			return PMINFO_R_OK;
	}

	for (tmp = info->pkg_info->appdefined_privileges; tmp;
			tmp = tmp->next) {
		appdefined_privilege = (appdefined_privilege_x *)tmp->data;
		if (appdefined_privilege == NULL)
			continue;
		ret = privilege_func(appdefined_privilege->value, user_data);
		if (ret < 0)
			return PMINFO_R_OK;
	}
	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_plugin(pkgmgrinfo_pkginfo_h handle,
			pkgmgrinfo_plugin_list_cb plugin_func, void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL");
	retvm_if(plugin_func == NULL, PMINFO_R_EINVAL,
			"Callback function is NULL");
	int ret;
	plugin_x *plugin;
	GList *tmp;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->pkg_info->plugin; tmp; tmp = tmp->next) {
		plugin = (plugin_x *)tmp->data;
		if (plugin == NULL)
			continue;
		ret = plugin_func(plugin->pkgid, plugin->appid,
				plugin->plugin_type, plugin->plugin_name, user_data);
		if (ret < 0)
			return PMINFO_R_OK;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_appdefined_privilege(
		pkgmgrinfo_pkginfo_h handle,
		pkgmgrinfo_pkg_appdefined_privilege_list_cb privilege_func,
		void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL");
	retvm_if(privilege_func == NULL, PMINFO_R_EINVAL,
			"Callback function is NULL");
	int ret;
	appdefined_privilege_x *privilege;
	GList *tmp;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->pkg_info->appdefined_privileges; tmp;
			tmp = tmp->next) {
		privilege = (appdefined_privilege_x *)tmp->data;
		if (privilege == NULL)
			continue;
		ret = privilege_func(privilege->value, privilege->license,
				user_data);
		if (ret < 0)
			break;
	}
	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_dependency(pkgmgrinfo_pkginfo_h handle,
		pkgmgrinfo_pkg_dependency_list_cb dependency_cb,
		void *user_data)
{
	int ret;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
	GList *tmp;
	dependency_x *dependency;

	if (handle == NULL || dependency_cb == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->pkg_info->dependencies; tmp; tmp = tmp->next) {
		dependency = (dependency_x *)tmp->data;
		if (dependency == NULL)
			continue;
		ret = dependency_cb(info->pkg_info->package,
				dependency->depends_on, dependency->type,
				dependency->required_version, user_data);
		if (ret < 0)
			break;
	}

	return PMINFO_R_OK;
}

struct depends_on {
	char *from;
	char *to;
	char *type;
	char *version;
};

static int _get_depends_on(sqlite3 *db, const char *pkgid, GQueue **queue,
		GHashTable **table, GList **pkg_list)
{
	static const char query[] =
		"SELECT package, depends_on, type, required_version "
		"FROM package_dependency_info WHERE depends_on=?";
	int ret;
	sqlite3_stmt *stmt;
	struct depends_on *req;

	/* already checked */
	if (!g_hash_table_insert(*table, strdup(pkgid), GINT_TO_POINTER(1)))
		return PMINFO_R_OK;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	ret = sqlite3_bind_text(stmt, 1, pkgid, -1, SQLITE_STATIC);
	if (ret != SQLITE_OK) {
		LOGE("bind failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return PMINFO_R_ERROR;
	}

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		req = calloc(1, sizeof(struct depends_on));
		if (req == NULL) {
			LOGE("out of memory");
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}
		_save_column_str(stmt, 0, &req->from);
		_save_column_str(stmt, 1, &req->to);
		_save_column_str(stmt, 2, &req->type);
		_save_column_str(stmt, 3, &req->version);

		*pkg_list = g_list_prepend(*pkg_list, req);
		g_queue_push_tail(*queue, strdup(req->from));
	}

	sqlite3_finalize(stmt);

	return PMINFO_R_OK;
}

static int _pkginfo_foreach_depends_on(uid_t uid, const char *pkgid,
		GList **pkg_list)
{
	int ret;
	char *dbpath;
	sqlite3 *db;
	GQueue *queue;
	GHashTable *table;
	char *item;

	dbpath = getUserPkgParserDBPathUID(uid);
	if (dbpath == NULL)
		return PMINFO_R_ERROR;

	ret = __open_db(dbpath, &db, SQLITE_OPEN_READONLY);
	if (ret != SQLITE_OK) {
		LOGD("failed to open db(%s): %d", dbpath, ret);
		free(dbpath);
		return PMINFO_R_ERROR;
	}
	free(dbpath);

	queue = g_queue_new();
	if (queue == NULL) {
		LOGE("out of memory");
		sqlite3_close_v2(db);
		return PMINFO_R_ERROR;
	}

	table = g_hash_table_new_full(g_str_hash, g_str_equal, free, NULL);

	g_queue_push_tail(queue, strdup(pkgid));
	while (!g_queue_is_empty(queue)) {
		item = g_queue_pop_head(queue);
		ret = _get_depends_on(db, item, &queue, &table, pkg_list);
		free(item);
		if (ret != PMINFO_R_OK) {
			LOGE("failed to get pkgs depends on %s", pkgid);
			g_hash_table_destroy(table);
			g_queue_free_full(queue, free);
			sqlite3_close_v2(db);
			return PMINFO_R_ERROR;
		}
	}

	g_hash_table_destroy(table);
	g_queue_free_full(queue, free);
	sqlite3_close_v2(db);

	return PMINFO_R_OK;
}

static void __free_depends_on(gpointer data)
{
	struct depends_on *dep = (struct depends_on *)data;

	free(dep->from);
	free(dep->to);
	free(dep->type);
	free(dep->version);
	free(dep);
}

API int pkgmgrinfo_pkginfo_foreach_depends_on(pkgmgrinfo_pkginfo_h handle,
		pkgmgrinfo_pkg_dependency_list_cb dependency_cb,
		void *user_data)
{
	int ret;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
	GList *pkg_list = NULL;
	GList *l;
	struct depends_on *dep;

	if (handle == NULL || dependency_cb == NULL || info->pkg_info == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = _pkginfo_foreach_depends_on(info->uid, info->pkg_info->package,
			&pkg_list);
	if (ret == PMINFO_R_OK && info->uid != GLOBAL_USER)
		ret = _pkginfo_foreach_depends_on(GLOBAL_USER,
				info->pkg_info->package, &pkg_list);

	if (ret != PMINFO_R_OK) {
		g_list_free_full(pkg_list, __free_depends_on);
		return ret;
	}

	for (l = pkg_list; l != NULL; l = l->next) {
		dep = (struct depends_on *)l->data;
		ret = dependency_cb(dep->from, dep->to, dep->type, dep->version,
				user_data);
		if (ret < 0)
			break;
	}

	g_list_free_full(pkg_list, __free_depends_on);

	return PMINFO_R_OK;
}

int __compare_package_version(const char *version, int *major,
		int *minor, int *macro, int *nano)
{
	char *version_temp = NULL;
	char *major_str = NULL;
	char *minor_str = NULL;
	char *macro_str = NULL;
	char *nano_str = NULL;
	char *save_str = NULL;

	if (version == NULL || major == NULL || minor == NULL ||
		macro == NULL || nano == NULL) {
		return PMINFO_R_EINVAL;
	}

	version_temp = strdup(version);
	if (version_temp == NULL) {
		LOGE("Out of memory");
		return PMINFO_R_ERROR;
	}

	major_str = strtok_r(version_temp, ".", &save_str);
	if (major_str == NULL) {
		_LOGE("major version is NULL");
		free(version_temp);
		return PMINFO_R_ERROR;
	}

	minor_str = strtok_r(NULL, ".", &save_str);
	if (minor_str == NULL) {
		_LOGE("minor version is NULL");
		free(version_temp);
		return PMINFO_R_ERROR;
	}

	*major = atoi(major_str);
	*minor = atoi(minor_str);
	*macro = 0;
	*nano = 0;
	macro_str = strtok_r(NULL, ".", &save_str);
	if (macro_str == NULL) {
		_LOGD("macro version is NULL");
	} else {
		*macro = atoi(macro_str);
		nano_str = strtok_r(NULL, ".", &save_str);
		if (nano_str) {
			*nano = atoi(nano_str);
			_LOGD("nano version exists");
		}
	}
	_LOGD("version = [%s] -> major = [%d], minor = [%d]," \
		" macro = [%d], nano = [%d]", version, *major,
		*minor, *macro, *nano);

	free(version_temp);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_compare_package_version(const char *current_version,
		const char *target_version,
		pkgmgrinfo_version_compare_type *res)
{
	int ret = 0;
	int current_version_major = 0;
	int current_version_minor = 0;
	int current_version_macro = 0;
	int current_version_nano = 0;
	int target_version_major = 0;
	int target_version_minor = 0;
	int target_version_macro = 0;
	int target_version_nano = 0;

	if (current_version == NULL || target_version == NULL ||
		res == NULL) {
		_LOGE("Invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = __compare_package_version(target_version,
		&target_version_major, &target_version_minor,
		&target_version_macro, &target_version_nano);
	if (ret < 0) {
		_LOGE("Failed to compare target version(%d)", ret);
		return PMINFO_R_ERROR;
	}

	ret = __compare_package_version(current_version,
		&current_version_major,	&current_version_minor,
		&current_version_macro, &current_version_nano);
	if (ret < 0) {
		_LOGE("Failed to compare current version(%d)", ret);
		return PMINFO_R_ERROR;
	}

	_LOGD("new[%d.%d.%d.%d] old[%d.%d.%d.%d]", target_version_major,
		target_version_minor, target_version_macro,
		target_version_nano, current_version_major,
		current_version_minor, current_version_macro,
		target_version_nano);

	if (target_version_major > current_version_major)
		*res = PMINFO_VERSION_NEW;
	else if (target_version_major < current_version_major)
		*res = PMINFO_VERSION_OLD;
	else if (target_version_minor > current_version_minor)
		*res = PMINFO_VERSION_NEW;
	else if (target_version_minor < current_version_minor)
		*res = PMINFO_VERSION_OLD;
	else if (target_version_macro > current_version_macro)
		*res = PMINFO_VERSION_NEW;
	else if (target_version_macro < current_version_macro)
		*res = PMINFO_VERSION_OLD;
	else if (target_version_nano > current_version_nano)
		*res = PMINFO_VERSION_NEW;
	else if (target_version_nano < current_version_nano)
		*res = PMINFO_VERSION_OLD;
	else
		*res = PMINFO_VERSION_SAME;

	return PMINFO_R_OK;
}
