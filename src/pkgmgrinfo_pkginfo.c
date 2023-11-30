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
#include <sys/stat.h>

#include <glib.h>

#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_extension.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgr-info.h"
#include "manager/pkginfo_manager.h"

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

static int _pkginfo_get_filtered_foreach_pkginfo(uid_t uid,
		pkgmgrinfo_filter_x *filter, int flag,
		pkgmgrinfo_pkg_list_cb pkg_list_cb, void *user_data)
{
	int ret;
	package_x *pkg;
	pkgmgr_pkginfo_x info;
	GHashTable *list;
	GHashTableIter iter;
	gpointer value;

	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			__free_packages);
	if (list == NULL)
		return PMINFO_R_ERROR;

	if (__check_disable_filter_exist(filter) == false) {
		ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
				PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
		if (ret != PMINFO_R_OK) {
			_LOGE("Failed to add filter");
			g_hash_table_destroy(list);
			return PMINFO_R_ERROR;
		}
	}

	ret = _pkginfo_get_packages(uid, filter, flag, list);
	if (ret == PMINFO_R_ERROR) {
		g_hash_table_destroy(list);
		return ret;
	}

	g_hash_table_iter_init(&iter, list);
	while (g_hash_table_iter_next(&iter, NULL, &value)) {
		pkg = (package_x *)value;
		info.uid = uid;
		info.pkg_info = pkg;
		info.locale = pkg->locale;
		if (pkg_list_cb(&info, user_data) < 0)
			break;
	}

	g_hash_table_destroy(list);

	return PMINFO_R_OK;
}

static int _pkgmgrinfo_get_pkginfo(const char *pkgid, uid_t uid,
	pkgmgrinfo_pkginfo_filter_h filter, pkgmgrinfo_pkginfo_h *handle)
{
	int ret;
	GHashTable *list;
	pkgmgr_pkginfo_x *info;

	if (pkgid == NULL || filter == NULL || handle == NULL) {
			LOGE("invalid parameter");
			return PMINFO_R_EINVAL;
	}

	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			__free_packages);
	if (list == NULL)
		return PMINFO_R_ERROR;

	ret = _pkginfo_get_packages(uid, filter, PMINFO_PKGINFO_GET_ALL, list);
	if (ret != PMINFO_R_OK) {
		g_hash_table_destroy(list);
		return ret;
	}

	if (!g_hash_table_size(list) || !g_hash_table_lookup(list, pkgid)) {
		_LOGD("pkginfo for [%s] is not existed for user [%d]",
				pkgid, uid);
		g_hash_table_destroy(list);
		return PMINFO_R_ENOENT;
	}

	info = calloc(1, sizeof(pkgmgr_pkginfo_x));
	if (info == NULL) {
		_LOGE("out of memory");
		g_hash_table_destroy(list);
		return PMINFO_R_ERROR;
	}

	info->uid = uid;
	info->pkg_info = (package_x *)g_hash_table_lookup(list, pkgid);
	info->locale = strdup(info->pkg_info->locale);
	if (info->locale == NULL) {
		_LOGE("Out of memory");
		g_hash_table_destroy(list);
		free(info);
		return PMINFO_R_ERROR;
	}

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
	pkgmgrinfo_pkginfo_filter_h filter;

	if (pkgid == NULL || handle == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = pkgmgrinfo_pkginfo_filter_create(&filter);
	if (ret != PMINFO_R_OK) {
		return ret;
	}

	ret = pkgmgrinfo_pkginfo_filter_add_string(filter,
			PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_pkginfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
			PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, true);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_pkginfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = _pkgmgrinfo_get_pkginfo(pkgid, uid, filter, handle);
	if (ret == PMINFO_R_ENOENT)
		LOGE("disabled pkginfo for [%s] is not existed for user [%d]",
				pkgid, uid);
	pkgmgrinfo_pkginfo_filter_destroy(filter);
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

API int pkgmgrinfo_pkginfo_get_res_type(pkgmgrinfo_pkginfo_h handle,
		char **res_type)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(res_type == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->res_type == NULL)
		return PMINFO_R_ENOENT;

	*res_type = (char *)info->pkg_info->res_type;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_res_version(pkgmgrinfo_pkginfo_h handle,
		char **res_version)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(res_version == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->res_version == NULL)
		return PMINFO_R_ENOENT;

	*res_version = (char *)info->pkg_info->res_version;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_light_user_switch_mode(pkgmgrinfo_pkginfo_h handle, char **mode)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(mode == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	if (info->pkg_info->light_user_switch_mode == NULL)
		return PMINFO_R_ERROR;

	*mode = (char *)info->pkg_info->light_user_switch_mode;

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

API int pkgmgrinfo_pkginfo_is_lib(pkgmgrinfo_pkginfo_h handle, bool *lib)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL\n");
	retvm_if(lib == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");

	if (info->pkg_info == NULL || info->pkg_info->lib == NULL)
		return PMINFO_R_ERROR;

	*lib = _get_bool_value(info->pkg_info->lib);

	return PMINFO_R_OK;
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

	if (filter->list)
		g_slist_free_full(filter->list,
				(GDestroyNotify)_pkgmgrinfo_node_destroy);

	if (filter->list_metadata)
		g_slist_free_full(filter->list_metadata,
				__destroy_metadata_node);
	if (filter->list_pkg_metadata)
		g_slist_free_full(filter->list_pkg_metadata,
				__destroy_metadata_node);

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
	if (link) {
		_pkgmgrinfo_node_destroy(link->data);
		filter->list = g_slist_delete_link(filter->list, link);
	}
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
	if (link) {
		_pkgmgrinfo_node_destroy(link->data);
		filter->list = g_slist_delete_link(filter->list, link);
	}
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
	if (link) {
		_pkgmgrinfo_node_destroy(link->data);
		filter->list = g_slist_delete_link(filter->list, link);
	}
	filter->list = g_slist_append(filter->list, (gpointer)node);
	return PMINFO_R_OK;

}

API int pkgmgrinfo_pkginfo_usr_filter_count(pkgmgrinfo_pkginfo_filter_h handle, int *count, uid_t uid)
{
	int ret;
	int query_count;
	GHashTable *list = NULL;

	if (handle == NULL || count == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			__free_packages);
	if (list == NULL)
		return PMINFO_R_ERROR;

	if (__check_disable_filter_exist((pkgmgrinfo_filter_x *)handle) == false) {
		ret = pkgmgrinfo_pkginfo_filter_add_bool(handle,
				PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
		if (ret != PMINFO_R_OK) {
			g_hash_table_destroy(list);
			return PMINFO_R_ERROR;
		}
	}

	ret = _pkginfo_get_packages(uid, handle, PMINFO_PKGINFO_GET_BASICINFO, list);
	query_count = g_hash_table_size(list);
	g_hash_table_destroy(list);
	if (ret == PMINFO_R_ERROR)
		return ret;
	*count = query_count;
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

API int pkgmgrinfo_pkginfo_foreach_privilege_v2(pkgmgrinfo_pkginfo_h handle,
		pkgmgrinfo_pkg_privilege_list_cb_v2 privilege_func,
		void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL");
	retvm_if(privilege_func == NULL, PMINFO_R_EINVAL, "Callback function is NULL");
	int ret;
	privilege_x *privilege;
	appdefined_privilege_x *appdefined_privilege;
	pkgmgrinfo_privilege_x privilege_handle;
	GList *tmp;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->pkg_info->privileges; tmp; tmp = tmp->next) {

		privilege = (privilege_x *)tmp->data;
		if (privilege == NULL)
			continue;
		privilege_handle.category = PMINFO_PRIVILEGE_NORMAL;
		privilege_handle.priv = (void *)privilege;
		ret = privilege_func((pkgmgrinfo_pkginfo_privilege_h)&privilege_handle, user_data);
		if (ret < 0)
			return PMINFO_R_OK;
	}

	for (tmp = info->pkg_info->appdefined_privileges; tmp;
			tmp = tmp->next) {
		appdefined_privilege = (appdefined_privilege_x *)tmp->data;
		if (appdefined_privilege == NULL)
			continue;
		privilege_handle.category = PMINFO_PRIVILEGE_APPDEFINES;
		privilege_handle.priv = (void *)appdefined_privilege;
		ret = privilege_func((pkgmgrinfo_pkginfo_privilege_h)&privilege_handle, user_data);
		if (ret < 0)
			return PMINFO_R_OK;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_get_privilege_category(pkgmgrinfo_pkginfo_privilege_h handle, pkgmgrinfo_privilege_category *category)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "privilege handle is NULL");
	retvm_if(category == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	*category = ((pkgmgrinfo_privilege_x *)handle)->category;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_get_privilege_name(pkgmgrinfo_pkginfo_privilege_h handle, char **name)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "privilege handle is NULL");
	retvm_if(name == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	int ret = PMINFO_R_OK;
	pkgmgrinfo_privilege_x *privilege_handle = (pkgmgrinfo_privilege_x *)handle;
	switch (privilege_handle->category) {
	case PMINFO_PRIVILEGE_NORMAL:
		*name = ((privilege_x *)privilege_handle->priv)->value;
		break;
	case PMINFO_PRIVILEGE_APPDEFINES:
		*name = ((appdefined_privilege_x *)privilege_handle->priv)->value;
		break;
	default:
		LOGE("Invalid privilege category : %d",
				privilege_handle->category);
		ret = PMINFO_R_ERROR;
		break;
	}

	return ret;
}

API int pkgmgrinfo_get_privilege_type(pkgmgrinfo_pkginfo_privilege_h handle, char **type)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "privilege handle is NULL");
	retvm_if(type == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	int ret = PMINFO_R_OK;
	pkgmgrinfo_privilege_x *privilege_handle = (pkgmgrinfo_privilege_x *)handle;
	switch (privilege_handle->category) {
	case PMINFO_PRIVILEGE_NORMAL:
		*type = ((privilege_x *)privilege_handle->priv)->type;
		break;
	case PMINFO_PRIVILEGE_APPDEFINES:
		*type = ((appdefined_privilege_x *)privilege_handle->priv)->type;
		break;
	default:
		LOGE("Invalid privilege category : %d",
				privilege_handle->category);
		ret = PMINFO_R_ERROR;
		break;
	}

	return ret;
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

static void __free_depends_on(gpointer data)
{
	dependency_x *dep = (dependency_x *)data;
	pkgmgrinfo_basic_free_dependency(dep);
}

/* This API is not exported at the header file */
API int pkgmgrinfo_pkginfo_foreach_depends_on_by_pkgid(const char *pkgid,
		pkgmgrinfo_pkg_dependency_list_cb dependency_cb,
		void *user_data, uid_t uid)
{
	int ret;
	GList *pkg_list = NULL;
	GList *l;
	dependency_x *dep;

	if (pkgid == NULL || dependency_cb == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = _pkginfo_get_depends_on(uid, pkgid, &pkg_list);
	if (ret != PMINFO_R_OK)
		return PMINFO_R_ERROR;

	for (l = pkg_list; l != NULL; l = g_list_next(l)) {
		dep = (dependency_x *)l->data;
		ret = dependency_cb(dep->pkgid, dep->depends_on,
				dep->type, dep->required_version, user_data);
		if (ret < 0)
			break;
	}
	g_list_free_full(pkg_list, __free_depends_on);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_depends_on(pkgmgrinfo_pkginfo_h handle,
		pkgmgrinfo_pkg_dependency_list_cb dependency_cb,
		void *user_data)
{
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	if (handle == NULL || dependency_cb == NULL || info->pkg_info == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	return pkgmgrinfo_pkginfo_foreach_depends_on_by_pkgid(
                        info->pkg_info->package, dependency_cb, user_data,
                        info->uid);
}

API int pkgmgrinfo_pkginfo_foreach_res_allowed_package(
		pkgmgrinfo_pkginfo_h handle,
		pkgmgrinfo_res_allowed_package_list_cb res_allowed_package_cb,
		void *user_data)
{
	int ret;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
	GList *res_pkgs;
	res_allowed_package_x *res_allowed_package;

	if (handle == NULL || res_allowed_package_cb == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	for (res_pkgs = info->pkg_info->res_allowed_packages; res_pkgs;
			res_pkgs = res_pkgs->next) {
		res_allowed_package = (res_allowed_package_x *)res_pkgs->data;
		if (res_allowed_package == NULL)
			continue;

		ret = res_allowed_package_cb(
				res_allowed_package->allowed_package,
				res_allowed_package->required_privileges,
				user_data);
		if (ret < 0)
			return PMINFO_R_OK;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_required_privilege(
		required_privilege_h handle,
		pkgmgrinfo_pkg_privilege_list_cb privilege_func,
		void *user_data)
{
	int ret;
	GList *privs;

	if (privilege_func == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	for (privs = (GList *)handle; privs; privs = privs->next) {
		ret = privilege_func((char *)privs->data, user_data);
		if (ret < 0)
			return PMINFO_R_OK;
	}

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

API int pkgmgrinfo_pkginfo_foreach_metadata(pkgmgrinfo_pkginfo_h handle,
		pkgmgrinfo_pkg_metadata_list_cb metadata_func, void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL");
	retvm_if(metadata_func == NULL, PMINFO_R_EINVAL,
			"Callback function is NULL");
	int ret = -1;
	metadata_x *ptr;
	GList *tmp;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	if (info->pkg_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->pkg_info->metadata; tmp; tmp = tmp->next) {
		ptr = (metadata_x *)tmp->data;
		if (ptr == NULL)
			continue;
		if (ptr->key) {
			ret = metadata_func(ptr->key, ptr->value ?
					ptr->value : "", user_data);
			if (ret < 0)
				break;
		}
	}
	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_metadata_filter_create(
		pkgmgrinfo_pkginfo_metadata_filter_h *handle)
{
	return pkgmgrinfo_pkginfo_filter_create(handle);
}

API int pkgmgrinfo_pkginfo_metadata_filter_destroy(
		pkgmgrinfo_pkginfo_metadata_filter_h handle)
{
	return pkgmgrinfo_pkginfo_filter_destroy(handle);
}

API int pkgmgrinfo_pkginfo_metadata_filter_add(
		pkgmgrinfo_pkginfo_metadata_filter_h handle,
		const char *key, const char *value)
{
	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
	pkgmgrinfo_metadata_node_x *node;

	/* value can be NULL.
	 * In that case all pkgs with specified key should be displayed
	 */
	if (handle == NULL || key == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	node = calloc(1, sizeof(pkgmgrinfo_metadata_node_x));
	if (node == NULL) {
		LOGE("out of memory");
		return PMINFO_R_ERROR;
	}

	node->key = strdup(key);
	if (value && strlen(value))
		node->value = strdup(value);

	filter->list_pkg_metadata = g_slist_append(filter->list_pkg_metadata,
			(gpointer)node);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_usr_metadata_filter_foreach(
		pkgmgrinfo_pkginfo_metadata_filter_h handle,
		pkgmgrinfo_pkg_list_cb pkg_cb, void *user_data, uid_t uid)
{
	if (handle == NULL || pkg_cb == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;

	if (pkgmgrinfo_pkginfo_filter_add_bool(filter,
			PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false))
		return PMINFO_R_ERROR;

	return _pkginfo_get_filtered_foreach_pkginfo(uid, handle,
			PMINFO_PKGINFO_GET_ALL, pkg_cb,
			user_data);
}

API int pkgmgrinfo_pkginfo_metadata_filter_foreach(
		pkgmgrinfo_pkginfo_metadata_filter_h handle,
		pkgmgrinfo_pkg_list_cb pkg_cb, void *user_data)
{
	return pkgmgrinfo_pkginfo_usr_metadata_filter_foreach(handle, pkg_cb,
			user_data, _getuid());
}

API int pkgmgrinfo_pkginfo_get_metadata_value(
		pkgmgrinfo_pkginfo_h handle, const char *metadata_key,
		char **metadata_value)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "pkginfo handle is NULL");
	retvm_if(metadata_key == NULL, PMINFO_R_EINVAL, "metadata_key is NULL");
	retvm_if(metadata_value == NULL, PMINFO_R_EINVAL,
			"metadata_value is NULL");

	GList *list_md = NULL;
	metadata_x *metadata = NULL;
	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

	list_md = info->pkg_info->metadata;

	for (; list_md; list_md = list_md->next) {
		metadata = (metadata_x *)list_md->data;
		if (metadata && metadata->key) {
			if (strcasecmp(metadata->key, metadata_key) == 0) {
				if (metadata->value == NULL)
					*metadata_value = "";
				else
					*metadata_value =
							(char *)metadata->value;
				return PMINFO_R_OK;
			}
		}
	}

	return PMINFO_R_EINVAL;
}

API int pkgmgrinfo_pkginfo_to_parcel(pkgmgrinfo_pkginfo_h handle, parcel_h* parcel)
{
	parcel_h result = NULL;
	int ret;

	if (parcel_create(&result) != PARCEL_ERROR_NONE) {
		_LOGE("parcel_create fail");
		return PMINFO_R_ERROR;
	}

	pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
	ret = _write_package_to_parcel(info->pkg_info, result);
	if (ret != PMINFO_R_OK) {
		_LOGE("_write_package_to_parcel fail, %d", ret);
		parcel_destroy(result);
		return ret;
	}

	ret = parcel_write_uint32(result, info->uid);
	if (ret != PARCEL_ERROR_NONE) {
		_LOGE("Failed to write uid");
		parcel_destroy(result);
		return PMINFO_R_ERROR;
	}

	*parcel = result;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_from_parcel(parcel_h parcel, pkgmgrinfo_pkginfo_h* handle)
{
	pkgmgr_pkginfo_x *info;
	package_x* pkg;
	int ret;

	info = calloc(1, sizeof(pkgmgr_pkginfo_x));
	if (info == NULL) {
		_LOGE("out of memory");
		return PMINFO_R_ERROR;
	}

	ret = _read_package_from_parcel(parcel, &info->pkg_info);
	if (ret != PMINFO_R_OK) {
		_LOGE("_read_package_from_parcel fail, %d", ret);
		__cleanup_pkginfo(info);
		return ret;
	}

	ret = parcel_read_uint32(parcel, &info->uid);
	if (ret != PARCEL_ERROR_NONE) {
		_LOGE("Failed to read uid");
		__cleanup_pkginfo(info);
		return PMINFO_R_ERROR;
	}

	info->locale = strdup(info->pkg_info->locale);
	if (info->locale == NULL) {
		_LOGE("Out of memory");
		__cleanup_pkginfo(info);
		return PMINFO_R_ERROR;
	}

	*handle = info;

	return PMINFO_R_OK;
}
