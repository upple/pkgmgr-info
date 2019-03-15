/*
 * Copyright (c) 2019 Samsung Electronics Co., Ltd. All rights reserved.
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
#include <stdio.h>

#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

API int pkgmgrinfo_compinfo_get_appid(pkgmgrinfo_compinfo_h handle,
		const char **appid)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "compinfo handle is NULL");
	retvm_if(appid == NULL, PMINFO_R_EINVAL, "appid is NULL");
	pkgmgr_compinfo_x *info = (pkgmgr_compinfo_x *)handle;

	if (info->comp_info == NULL || info->appid == NULL)
		return PMINFO_R_ERROR;

	*appid = info->appid;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_compinfo_get_compid(pkgmgrinfo_compinfo_h handle,
		const char **compid)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "compinfo handle is NULL");
	retvm_if(compid == NULL, PMINFO_R_EINVAL, "compid is NULL");
	pkgmgr_compinfo_x *info = (pkgmgr_compinfo_x *)handle;

	if (info->comp_info == NULL || info->comp_info->id == NULL)
		return PMINFO_R_ERROR;

	*compid = info->comp_info->id;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_compinfo_get_type(pkgmgrinfo_compinfo_h handle,
		const char **type)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "compinfo handle is NULL");
	retvm_if(type == NULL, PMINFO_R_EINVAL, "type is NULL");
	pkgmgr_compinfo_x *info = (pkgmgr_compinfo_x *)handle;

	if (info->comp_info == NULL || info->comp_info->type == NULL)
		return PMINFO_R_ERROR;

	*type = info->comp_info->type;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_compinfo_get_launch_mode(pkgmgrinfo_compinfo_h handle,
		const char **launch_mode)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "compinfo handle is NULL");
	retvm_if(launch_mode == NULL, PMINFO_R_EINVAL, "type is NULL");
	pkgmgr_compinfo_x *info = (pkgmgr_compinfo_x *)handle;

	if (info->comp_info == NULL || info->comp_info->launch_mode == NULL)
		return PMINFO_R_ERROR;

	*launch_mode = info->comp_info->launch_mode;

	return PMINFO_R_OK;
}
