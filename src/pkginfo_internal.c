// copyright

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

#define __BEGIN_TRANSACTION(db)                                                \
do {                                                                           \
	if (sqlite3_exec(db, "BEGIN DEFERRED", NULL, NULL, NULL) !=            \
			SQLITE_OK) {                                           \
		_LOGE("begin transaction failed: %s", sqlite3_errmsg(db));     \
		return -1;                                                     \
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
		return -1;                                                     \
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
		return -1;                                                     \
	}                                                                      \
} while (0)                                                                    \

static int __free_packages(gpointer key, gpointer value,
		gpointer user_data)
{
	pkgmgrinfo_basic_free_package((package_x *)value);

	return 0;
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

static int _pkginfo_get_packages(sqlite3 *db, uid_t uid, const char *locale,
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
	//char *dbpath;
	char *tmp_record = NULL;
	char *constraints = NULL;
	char query[MAX_QUERY_LEN] = { '\0' };
	package_x *info = NULL;
	author_x *author = NULL;
	GList *bind_params = NULL;
	//sqlite3 *db;
	sqlite3_stmt *stmt = NULL;
	bool is_check_storage = true;
	const uid_t global_user_uid = GLOBAL_USER;
#if 0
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
#endif
	is_check_storage = __check_package_storage_status(filter);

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

	ret = _get_filtered_query(filter, locale, uid, &constraints, &bind_params);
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
		info->locale = strdup(locale);
		if (info->locale == NULL) {
			LOGE("Out of memory");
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

	if (constraints)
		free(constraints);

	if (ret != PMINFO_R_OK && info != NULL)
		pkgmgrinfo_basic_free_package(info);

	g_list_free_full(bind_params, free);

	return ret;
}

API int pkginfo_internal_filter_get_list(
		sqlite3 *db, pkgmgrinfo_pkginfo_filter_h filter,
		uid_t uid, const char *locale, GHashTable **pkginfo_list) {
	GHashTable *list;
	int ret;

	if (filter == NULL || pkginfo_list == NULL) {
		// TODO: print error log
		return PMINFO_R_EINVAL;
	}

	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			NULL);
	if (list == NULL)
		return PMINFO_R_ERROR;

	ret = _pkginfo_get_packages(db, uid, locale, filter,
			PMINFO_PKGINFO_GET_ALL, list);
	if (ret == PMINFO_R_OK && uid != GLOBAL_USER)
		ret = _pkginfo_get_packages(db, GLOBAL_USER, locale, filter,
				PMINFO_PKGINFO_GET_ALL, list);

	if (ret != PMINFO_R_OK) {
		g_hash_table_foreach_remove(list, __free_packages, NULL);
		g_hash_table_destroy(list);
		return ret;
	}

	*pkginfo_list = list;
	return PMINFO_R_OK;
}

API int get_query_result(sqlite3 *db, const char *query,
		GList **list, int *row, int *col) {
	int ret = 0;
	int col_cnt = 0;
	int row_cnt = 0;
	int idx = 0;
	sqlite3_stmt *stmt = NULL;
	char *result = NULL;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	col_cnt = sqlite3_column_count(stmt);

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		row_cnt++;
		for (idx = 0; idx < col_cnt; ++idx) {
			_save_column_str(stmt, idx, &result);
			*list = g_list_append(*list, result);
			result = NULL;
		}
	}

	*row = row_cnt;
	*col = col_cnt;

	sqlite3_finalize(stmt);

	return PMINFO_R_OK;
}

static int _get_depends_on(sqlite3 *db, const char *pkgid, GQueue **queue,
		GHashTable **table, GList **pkg_list)
{
	static const char query[] =
		"SELECT package, depends_on, type, required_version "
		"FROM package_dependency_info WHERE depends_on=?";
	int ret;
	sqlite3_stmt *stmt;
	dependency_x *req;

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
		req = calloc(1, sizeof(dependency_x));
		if (req == NULL) {
			LOGE("out of memory");
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}
		_save_column_str(stmt, 0, &req->pkgid);
		_save_column_str(stmt, 1, &req->depends_on);
		_save_column_str(stmt, 2, &req->type);
		_save_column_str(stmt, 3, &req->required_version);

		*pkg_list = g_list_prepend(*pkg_list, req);
		g_queue_push_tail(*queue, strdup(req->pkgid));
	}

	sqlite3_finalize(stmt);

	return PMINFO_R_OK;
}

static void __free_depends_on(gpointer data)
{
	struct dependency_x *dep = (struct dependency_x *)data;
	free(dep->pkgid);
	free(dep->depends_on);
	free(dep->type);
	free(dep->required_version);
	free(dep);
}

API int pkginfo_internal_filter_get_depends_on(sqlite3 *db, const char *pkgid,
		GList **list) {
	GQueue *queue;
	GHashTable *table;
	char *item;
	int ret;

	queue = g_queue_new();
	if (queue == NULL) {
		LOGE("out of memory");
		return PMINFO_R_ERROR;
	}
	table = g_hash_table_new_full(g_str_hash, g_str_equal, free, NULL);

	g_queue_push_tail(queue, strdup(pkgid));
	while (!g_queue_is_empty(queue)) {
		item = g_queue_pop_head(queue);
		ret = _get_depends_on(db, item, &queue, &table, list);
		free(item);
		if (ret != PMINFO_R_OK) {
			LOGE("failed to get pkgs depends on %s", pkgid);
			g_hash_table_destroy(table);
			g_list_free_full(*list, __free_depends_on);
			g_queue_free_full(queue, free);
			return PMINFO_R_ERROR;
		}
	}

	g_hash_table_destroy(table);
	g_queue_free_full(queue, free);
	return PMINFO_R_OK;
}

static int __execute_query(sqlite3 *db, const char *query) {
	int ret = 0;
	sqlite3_stmt *stmt = NULL;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return -1;
	}

	ret = sqlite3_step(stmt);
	if (ret != SQLITE_DONE) {
		LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return -1;
	}

	sqlite3_finalize(stmt);

	return 0;
}

API int execute_write_queries(sqlite3 *db, const char **queries, int len) {
	int ret = 0;
	int col_cnt = 0;
	int row_cnt = 0;
	int i = 0;
	sqlite3_stmt *stmt = NULL;
	char *result = NULL;

	__BEGIN_TRANSACTION(db);
	for (i = 0; i < len; ++i) {
		__DO_TRANSACTION(db, __execute_query(db, queries[i]));
	}
	__END_TRANSACTION(db);

	// Is db handel freed by AbstractDBHandler?
	// sqlite3_close_v2(db);

	return 0;
}