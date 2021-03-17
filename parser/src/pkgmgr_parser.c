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
#include <dlfcn.h>
#include <string.h>
#include <unistd.h>
#include <string.h>
#include <libxml/parser.h>
#include <libxml/xmlschemas.h>
#include <glib.h>

#include "pkgmgr-info.h"
#include "pkgmgrinfo_basic.h"

#include "pkgmgr_parser.h"
#include "pkgmgr_parser_internal.h"
#include "pkgmgr_parser_db.h"
#include "pkgmgr_parser_debug.h"

#define LIBAPPSVC_PATH LIB_PATH "/libappsvc.so.0"

static int __ps_remove_appsvc_db(manifest_x *mfx, uid_t uid)
{
	void *lib_handle = NULL;
	int (*appsvc_operation) (const char *, uid_t);
	int ret = 0;
	GList *tmp;
	application_x *application;

	lib_handle = dlopen(LIBAPPSVC_PATH, RTLD_LAZY);
	if (lib_handle == NULL) {
		_LOGE("dlopen is failed LIBAPPSVC_PATH[%s]\n", LIBAPPSVC_PATH);
		goto END;
	}

	appsvc_operation = dlsym(lib_handle, "appsvc_unset_defapp");
	if (appsvc_operation == NULL || dlerror() != NULL) {
		_LOGE("can not find symbol \n");
		goto END;
	}

	for (tmp = mfx->application; tmp; tmp = tmp->next) {
		application = (application_x *)tmp->data;
		if (application == NULL)
			continue;
		ret = appsvc_operation(application->appid, uid);
		if (ret < 0)
			_LOGE("can not operation  symbol \n");
	}

END:
	if (lib_handle)
		dlclose(lib_handle);

	return ret;
}

API void pkgmgr_parser_free_manifest_xml(manifest_x *mfx)
{
	pkgmgrinfo_basic_free_package((package_x *)mfx);
}

API int pkgmgr_parser_usr_update_tep(const char *pkgid, const char *tep_path, uid_t uid)
{
	return pkgmgr_parser_update_tep_info_in_usr_db(pkgid, tep_path, uid);
}

API int pkgmgr_parser_update_tep(const char *pkgid, const char *tep_path)
{
	return pkgmgr_parser_update_tep_info_in_db(pkgid, tep_path);
}

API int pkgmgr_parser_process_manifest_x_for_installation(manifest_x *mfx)
{
	retvm_if(mfx == NULL, PMINFO_R_ERROR, "argument supplied is NULL");
	int ret = -1;

	ret = pkgmgr_parser_insert_manifest_info_in_db(mfx);
	retvm_if(ret == PMINFO_R_ERROR, PMINFO_R_ERROR, "DB Insert failed");
	_LOGD("DB Insert Success\n");

	return PMINFO_R_OK;
}

API int pkgmgr_parser_process_usr_manifest_x_for_installation(manifest_x *mfx, uid_t uid)
{
	retvm_if(mfx == NULL, PMINFO_R_ERROR, "argument supplied is NULL");
	int ret = -1;

	ret = pkgmgr_parser_insert_manifest_info_in_usr_db(mfx, uid);
	retvm_if(ret == PMINFO_R_ERROR, PMINFO_R_ERROR, "DB Insert failed");
	_LOGD("DB Insert Success\n");

	return PMINFO_R_OK;
}

API int pkgmgr_parser_process_manifest_x_for_upgrade(manifest_x *mfx)
{
	retvm_if(mfx == NULL, PMINFO_R_ERROR, "argument supplied is NULL");
	int ret = -1;

	ret = pkgmgr_parser_update_manifest_info_in_db(mfx);
	retvm_if(ret == PMINFO_R_ERROR, PMINFO_R_ERROR, "DB Insert failed");
	_LOGD("DB Update Success\n");

	return PMINFO_R_OK;
}

API int pkgmgr_parser_process_usr_manifest_x_for_upgrade(manifest_x *mfx, uid_t uid)
{
	retvm_if(mfx == NULL, PMINFO_R_ERROR, "argument supplied is NULL");
	int ret = -1;

	ret = pkgmgr_parser_update_manifest_info_in_usr_db(mfx, uid);
	retvm_if(ret == PMINFO_R_ERROR, PMINFO_R_ERROR, "DB Insert failed");
	_LOGD("DB Update Success\n");

	return PMINFO_R_OK;
}

API int pkgmgr_parser_process_manifest_x_for_uninstallation(manifest_x *mfx)
{
	retvm_if(mfx == NULL, PMINFO_R_ERROR, "argument supplied is NULL");
	int ret = -1;

	ret = pkgmgr_parser_delete_manifest_info_from_db(mfx);
	if (ret == -1)
		_LOGD("DB Delete failed\n");
	else
		_LOGD("DB Delete Success\n");

	return PMINFO_R_OK;
}

API int pkgmgr_parser_process_usr_manifest_x_for_uninstallation(manifest_x *mfx, uid_t uid)
{
	retvm_if(mfx == NULL, PMINFO_R_ERROR, "argument supplied is NULL");
	int ret = -1;

	ret = pkgmgr_parser_delete_manifest_info_from_usr_db(mfx, uid);
	if (ret == -1)
		_LOGD("DB Delete failed\n");
	else
		_LOGD("DB Delete Success\n");

	ret = __ps_remove_appsvc_db(mfx, uid);
	if (ret == -1)
		_LOGD("Removing appsvc_db failed\n");
	else
		_LOGD("Removing appsvc_db Success\n");

	return PMINFO_R_OK;
}

#define SCHEMA_FILE SYSCONFDIR "/package-manager/preload/manifest.xsd"
API int pkgmgr_parser_check_manifest_validation(const char *manifest)
{
	if (manifest == NULL) {
		_LOGE("manifest file is NULL\n");
		return PMINFO_R_EINVAL;
	}
	int ret = -1;
	xmlSchemaParserCtxtPtr ctx;
	xmlSchemaValidCtxtPtr vctx;
	xmlSchemaPtr xschema;
	ctx = xmlSchemaNewParserCtxt(SCHEMA_FILE);
	if (ctx == NULL) {
		_LOGE("xmlSchemaNewParserCtxt() Failed\n");
		return PMINFO_R_ERROR;
	}
	xschema = xmlSchemaParse(ctx);
	if (xschema == NULL) {
		_LOGE("xmlSchemaParse() Failed\n");
		xmlSchemaFreeParserCtxt(ctx);
		return PMINFO_R_ERROR;
	}
	vctx = xmlSchemaNewValidCtxt(xschema);
	if (vctx == NULL) {
		_LOGE("xmlSchemaNewValidCtxt() Failed\n");
		xmlSchemaFree(xschema);
		xmlSchemaFreeParserCtxt(ctx);
		return PMINFO_R_ERROR;
	}
	xmlSchemaSetValidErrors(vctx, (xmlSchemaValidityErrorFunc) fprintf, (xmlSchemaValidityWarningFunc) fprintf, stderr);
	ret = xmlSchemaValidateFile(vctx, manifest, 0);
	if (ret == -1) {
		_LOGE("xmlSchemaValidateFile() failed\n");
		ret = PMINFO_R_ERROR;
	} else if (ret == 0) {
		_LOGD("Manifest is Valid\n");
		ret = PMINFO_R_OK;
	} else {
		_LOGE("Manifest Validation Failed with error code %d\n", ret);
		ret = PMINFO_R_ERROR;
	}
	xmlSchemaFreeValidCtxt(vctx);
	xmlSchemaFree(xschema);
	xmlSchemaFreeParserCtxt(ctx);
	return ret;
}
