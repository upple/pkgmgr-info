/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd.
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

#ifndef MANAGER_PKGINFO_MANAGER_H_
#define __MANAGER_PKGINFO_MANAGER__

#include <sys/types.h>

#include <glib.h>
#include <parcel.h>

#include "pkgmgrinfo_private.h"

#ifdef __cplusplus
extern "C" {
#endif

int _pkginfo_get_packages(uid_t uid,
		pkgmgrinfo_filter_x *filter, int flag, GHashTable *packages);

int _pkginfo_get_depends_on(uid_t uid,
		const char *pkgid, GList **dependencies);

int _appinfo_get_applications(uid_t uid,
		pkgmgrinfo_filter_x *filter, int flag, GHashTable *packages);

char *_appinfo_get_localed_label(const char *appid, const char *locale,
		uid_t uid);

int _appinfo_get_datacontrol_info(const char *providerid,
		const char *type, uid_t uid, char **appid, char **access);

int _appinfo_get_datacontrol_appid(const char *providerid, uid_t uid,
		char **appid);

int _appinfo_get_datacontrol_trusted_info(const char *providerid,
		const char *type, uid_t uid, char **appid, char **trusted);

int _appinfo_get_datacontrol_privileges(
		const char *providerid, const char *type, uid_t uid,
		GList **privileges);

int _appinfo_get_appcontrol_privileges(
		const char *appid, const char *operation, uid_t uid,
		GList **privileges);

int _plugininfo_get_appids(
		const char *pkgid, const char *plugin_type,
		const char *plugin_name, GList **list);

int _get_pkg_updateinfo(const char *pkgid,
		GSList **update_info_list, uid_t uid);

int _pkginfo_set_usr_installed_storage(const char *pkgid,
		INSTALL_LOCATION location, const char *external_pkg_path,
		uid_t uid);

int _certinfo_compare_pkg_certinfo(const char *l_pkgid, const char *r_pkgid,
		pkgmgrinfo_cert_compare_result_type_e *result);

int _certinfo_compare_app_certinfo(uid_t uid, const char *l_appid,
		const char *r_appid, pkgmgrinfo_cert_compare_result_type_e *result);

int _parser_execute_write_query(int query_index, const char** query_args,
		unsigned int arg_cnt, uid_t uid);

int _parser_execute_write_queries(int query_index, const char*** query_args,
		unsigned int arg_cnt, unsigned int query_cnt, uid_t uid);

int _parser_insert_manifest_info(manifest_x *mfx, uid_t uid);

int _parser_update_manifest_info(manifest_x *mfx, uid_t uid);

int _parser_delete_manifest_info(manifest_x *mfx, uid_t uid);

int _pkginfo_insert_certinfo(const char *pkgid, pkgmgr_certinfo_x* cert,
		uid_t uid);

int _pkginfo_get_certinfo(const char *pkgid, pkgmgr_certinfo_x* cert,
		uid_t uid);

int _pkginfo_delete_certinfo(const char *pkgid);

int _parser_update_pending_cache(const char *pkgid);

int _parser_create_and_initialize_db(uid_t uid);

int _write_package_to_parcel(package_x *info, parcel_h parcel);

int _read_package_from_parcel(parcel_h parcel, package_x **info);

int _write_application_to_parcel(application_x *info, parcel_h parcel);

int _read_application_from_parcel(parcel_h parcel, application_x **info);

#ifdef __cplusplus
}
#endif
#endif  /* __MANAGER_PKGINFO_MANAGER__ */
