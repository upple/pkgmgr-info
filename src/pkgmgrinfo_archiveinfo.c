/*
 * Copyright (c) 2017 Samsung Electronics Co., Ltd. All rights reserved.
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

#include <stdlib.h>
#include <string.h>

#include "pkgmgrinfo_type.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_debug.h"

API int pkgmgrinfo_archiveinfo_get_archiveinfo(const char *path,
		pkgmgrinfo_archiveinfo_h *handle)
{
	char *pkg_type;
	pkg_plugin_set *plugin_set;
	package_manager_pkg_detail_info_t *info;

	if (path == NULL || handle == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	pkg_type = __get_type_from_path(path);
	if (pkg_type == NULL) {
		_LOGE("cannot get pkg type");
		return PMINFO_R_ERROR;
	}

	plugin_set = __load_library(pkg_type);
	if (plugin_set == NULL) {
		_LOGE("failed to load library for %s", pkg_type);
		free(pkg_type);
		return PMINFO_R_ERROR;
	}

	info = calloc(1, sizeof(package_manager_pkg_detail_info_t));
	if (info == NULL) {
		_LOGE("out of memory");
		__unload_library(pkg_type);
		free(pkg_type);
		return PMINFO_R_ERROR;
	}

	if (plugin_set->get_pkg_detail_info_from_package(path, info)) {
		_LOGE("failed to get archive info of %s", path);
		free(info);
		__unload_library(pkg_type);
		free(pkg_type);
		return PMINFO_R_ERROR;
	}

	free(pkg_type);
	*handle = info;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_archiveinfo_destroy_archiveinfo(
		pkgmgrinfo_archiveinfo_h handle)
{
	package_manager_pkg_detail_info_t *info =
		(package_manager_pkg_detail_info_t *)handle;

	if (info == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	free(info->icon_buf);
	g_list_free_full(info->privilege_list, free);
	g_list_free_full(info->dependency_list, free);
	free(info);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_archiveinfo_get_pkgid(pkgmgrinfo_archiveinfo_h handle,
		const char **pkgid)
{
	package_manager_pkg_detail_info_t *info =
		(package_manager_pkg_detail_info_t *)handle;

	if (info == NULL || strlen(info->pkgid) == 0 || pkgid == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	*pkgid = info->pkgid;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_archiveinfo_get_type(pkgmgrinfo_archiveinfo_h handle,
		const char **type)
{
	package_manager_pkg_detail_info_t *info =
		(package_manager_pkg_detail_info_t *)handle;

	if (info == NULL || strlen(info->pkg_type) == 0 || type == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	*type = info->pkg_type;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_archiveinfo_get_version(pkgmgrinfo_archiveinfo_h handle,
		const char **version)
{
	package_manager_pkg_detail_info_t *info =
		(package_manager_pkg_detail_info_t *)handle;

	if (info == NULL || strlen(info->version) == 0 || version == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	*version = info->version;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_archiveinfo_get_api_version(pkgmgrinfo_archiveinfo_h handle,
		const char **api_version)
{
	package_manager_pkg_detail_info_t *info =
		(package_manager_pkg_detail_info_t *)handle;

	if (info == NULL || strlen(info->api_version) == 0 ||
			api_version == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	*api_version = info->api_version;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_archiveinfo_get_description(pkgmgrinfo_archiveinfo_h handle,
		const char **description)
{
	package_manager_pkg_detail_info_t *info =
		(package_manager_pkg_detail_info_t *)handle;

	if (info == NULL || description == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (strlen(info->pkg_description) == 0)
		return PMINFO_R_ENOENT;

	*description = info->pkg_description;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_archiveinfo_get_label(pkgmgrinfo_archiveinfo_h handle,
		const char **label)
{
	package_manager_pkg_detail_info_t *info =
		(package_manager_pkg_detail_info_t *)handle;

	if (info == NULL || label == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (strlen(info->label) == 0)
		return PMINFO_R_ENOENT;

	*label = info->label;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_archiveinfo_get_author(pkgmgrinfo_archiveinfo_h handle,
		const char **author)
{
	package_manager_pkg_detail_info_t *info =
		(package_manager_pkg_detail_info_t *)handle;

	if (info == NULL || author == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (strlen(info->author) == 0)
		return PMINFO_R_ENOENT;

	*author = info->author;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_archiveinfo_get_icon(pkgmgrinfo_archiveinfo_h handle,
		const unsigned char **icon, size_t *size)
{
	package_manager_pkg_detail_info_t *info =
		(package_manager_pkg_detail_info_t *)handle;

	if (info == NULL || icon == NULL || size == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->icon_buf == NULL)
		return PMINFO_R_ENOENT;

	*icon = (unsigned char *)info->icon_buf;
	*size = info->icon_size;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_archiveinfo_foreach_dependency(
		pkgmgrinfo_archiveinfo_h handle,
		pkgmgrinfo_pkg_dependency_list_cb callback, void *user_data)
{
	GList *tmp;
	pkg_dependency_info_t *dependency_info;
	package_manager_pkg_detail_info_t *info =
		(package_manager_pkg_detail_info_t *)handle;

	if (info == NULL || callback == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	for (tmp = info->dependency_list; tmp != NULL;
			tmp = g_list_next(tmp)) {
		dependency_info = (pkg_dependency_info_t *)tmp->data;
		if (callback(info->pkgid,
				dependency_info->pkgid,
				dependency_info->type,
				dependency_info->required_version,
				user_data) != 0)
			return PMINFO_R_ERROR;
	}
	return PMINFO_R_OK;
}
