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


/**
 * @file		pkgmgr_parser_db.h
 * @author	Shobhit Srivastava <shobhit.s@samsung.com>
 * @version	0.1
 * @brief		This file declares API to store/retrieve manifest data in DB
 *
 * @addtogroup APPLICATION_FRAMEWORK
 * @{
 *
  * @defgroup	PackageManagerParserDB
 * @section	Header Header file to include:
 * @code
 * #include <pkgmgr_parser_db.h>
 * @endcode
 *
 * @}
 */

#ifndef __PKGMGR_PARSER_DB_H__
#define __PKGMGR_PARSER_DB_H__

#include "pkgmgr_parser.h"
#include "pkgmgrinfo_type.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @fn int pkgmgr_parser_insert_manifest_info_in_usr_db(manifest_x *mfx, uid_t uid)
 * @fn int pkgmgr_parser_insert_manifest_info_in_db(manifest_x *mfx)
 * @brief	This API inserts the parsed manifest info in db
 *
 * @par		This API is for package-manager installer backends
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	mfx	pointer to manifest info
 * @param[in]	uid	the addressee user id of the instruction
 * @return	0 if success, error code(<0) if fail
 * @pre		None
 * @post		None
 * @see		pkgmgr_parser_update_manifest_info_in_db()
 * @see		pkgmgr_parser_delete_manifest_info_from_db()
 * @code
static int insert_manifest_data(manifest_x *mfx)
{
	int ret = 0;
	ret = pkgmgr_parser_insert_manifest_info_in_db(mfx);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_insert_manifest_info_in_db(manifest_x *mfx);
int pkgmgr_parser_insert_manifest_info_in_usr_db(manifest_x *mfx, uid_t uid);

/**
 * @fn int pkgmgr_parser_update_manifest_info_in_db(manifest_x *mfx)
 * @fn int pkgmgr_parser_update_manifest_info_in_db(manifest_x *mfx)
 * @brief	This API updates the manifest info in db
 *
 * @par		This API is for package-manager installer backends
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	mfx	pointer to manifest info
 * @param[in]	uid	the addressee user id of the instruction
 * @return	0 if success, error code(<0) if fail
 * @pre		None
 * @post		None
 * @see		pkgmgr_parser_insert_manifest_info_in_db()
 * @see		pkgmgr_parser_delete_manifest_info_from_db()
 * @code
static int update_manifest_data(manifest_x *mfx)
{
	int ret = 0;
	ret = pkgmgr_parser_update_manifest_info_in_db(mfx);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_update_manifest_info_in_db(manifest_x *mfx);
int pkgmgr_parser_update_manifest_info_in_usr_db(manifest_x *mfx, uid_t uid);

/**
 * @fn int pkgmgr_parser_update_tep_info_in_db(const char * pkgid, const char * tep_path)
 * @fn int pkgmgr_parser_update_tep_info_in_usr_db(const char * pkgid, const char * tep_path,uid_t uid)
 * @brief	This API updates the tep info in db
 *
 * @par		This API is for package-manager installer backends
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	pkgid	pointer to pkgid
 * @param[in]	tep_path	path of tep file
 * @return	0 if success, error code(<0) if fail
 * @pre		None
 * @post		None
 * @code
static int update_tep_data(const char *pkgid, *tep_path)
{
	int ret = 0;
	ret = pkgmgr_parser_update_tep_info_in_db(pkgid, tep_path);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_update_tep_info_in_db(const char *pkgid, const char *tep_path);
int pkgmgr_parser_update_tep_info_in_usr_db(const char *pkgid, const char *tep_path, uid_t uid);

/**
 * @fn int pkgmgr_parser_delete_manifest_info_from_usr_db(manifest_x *mfx, uid_t uid)
 * @fn int pkgmgr_parser_delete_manifest_info_from_db(manifest_x *mfx)
 * @brief	This API deletes the parsed manifest info from db
 *
 * @par		This API is for package-manager installer backends
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	mfx	pointer to manifest info
 * @param[in]	uid	the addressee user id of the instruction
 * @return	0 if success, error code(<0) if fail
 * @pre		None
 * @post		None
 * @see		pkgmgr_parser_update_manifest_info_in_db()
 * @see		pkgmgr_parser_insert_manifest_info_in_db()
 * @code
static int delete_manifest_data(manifest_x *mfx)
{
	int ret = 0;
	ret = pkgmgr_parser_delete_manifest_info_from_db(mfx);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_delete_manifest_info_from_db(manifest_x *mfx);
int pkgmgr_parser_delete_manifest_info_from_usr_db(manifest_x *mfx, uid_t uid);

/**
 * @fn int pkgmgr_parser_update_global_app_disable_for_uid_info_in_db(const char *appid, uid_t uid, int is_disable)
 * @brief	This API updates disable info about global app for user specified by uid
 *
 * @par		This API is for package-manager installer backends
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	appid	global application ID to be enabled or disabled
 * @param[in]	uid	the addressee user id of the instruction
 * @param[in]is_disable	determine enable or disable of app
 * @return	0 if success, error code(<0) if fail
 * @pre		None
 * @post		None
 * @code
static int disable_global_app_for_uid(const char *appid, uid_t uid)
{
	int ret = 0;
	ret = pkgmgr_parser_update_global_app_disable_for_uid_info_in_db(appid, uid, 1);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_update_global_app_disable_for_uid_info_in_db(const char *appid, uid_t uid, int is_disable);

/**
 * @fn int pkgmgr_parser_update_app_disable_info_in_db(const char *appid, int is_disable);
 * @brief	This API updates disable info about app
 *
 * @par		This API is for package-manager installer backends
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	appid	application ID to be enabled or disabled
 * @param[in]	is_disable	determine enable or disable of app
 * @return	0 if success, error code(<0) if fail
 * @pre		None
 * @post		None
 * @code
static int disable_app(const char *appid)
{
	int ret = 0;
	ret = pkgmgr_parser_update_app_disable_info_in_db(appid, 1);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_update_app_disable_info_in_db(const char *appid, int is_disable);
int pkgmgr_parser_update_app_disable_info_in_usr_db(const char *appid, uid_t uid, int is_disable);

/**
 * @fn int pkgmgr_parser_update_pkg_disable_info_in_db(const char *pkgid, int is_disable);
 * @brief	This API updates disable info about pkg
 *
 * @par		This API is for package-manager installer backends
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	pkgid	package ID to be enabled or disabled
 * @param[in]	is_disable	determine enable or disable of app
 * @return	0 if success, error code(<0) if fail
 * @pre		None
 * @post		None
 * @code
static int disable_pkg(const char *pkgid)
{
	int ret = 0;
	ret = pkgmgr_parser_update_pkg_disable_info_in_db(pkgid, 1);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_update_pkg_disable_info_in_db(const char *pkgid, int is_disable);
int pkgmgr_parser_update_pkg_disable_info_in_usr_db(const char *pkgid, uid_t uid, int is_disable);

/**
 * @fn int pkgmgr_parser_update_global_app_splash_screen_display_info_in_usr_db(const char *appid, uid_t uid, int flag)
 * @brief	This API updates splash screen display info about global app for user specified by uid
 *
 * @par		This API is for package-manager installer backends
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	appid	global application ID to be enabled or disabled
 * @param[in]	uid	user ID
 * @param[in]	flag	determine enable or disable of app
 * @return	0 if success, error code(<0) if fail
 * @pre		None
 * @post		None
 * @code
static int disable_global_app_splash_screen_for_uid(const char *appid, uid_t uid)
{
	int ret = 0;
	ret = pkgmgr_parser_update_global_app_splash_screen_info_in_usr_db(appid, uid, 1);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_update_global_app_splash_screen_display_info_in_usr_db(const char *appid, uid_t uid, int flag);

/**
 * @fn int pkgmgr_parser_update_app_splash_screen_display_info_in_db(const char *appid, int flag)
 * @brief	This API updates splash screen display info about app
 *
 * @par		This API is for package-manager installer backends
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	appid	application ID to be enabled or disabled
 * @param[in]	flag	determine enable or disable of app
 * @return	0 if success, error code(<0) if fail
 * @pre		None
 * @post		None
 * @code
static int disable_app_splash_screen(const char *appid)
{
	int ret = 0;
	ret = pkgmgr_parser_update_app_splash_screen_info_in_db(appid, 1);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_update_app_splash_screen_display_info_in_db(const char *appid, int flag);

/**
 * @fn int pkgmgr_parser_update_app_splash_screen_display_info_in_usr_db(const char *appid, uid_t uid, int flag)
 * @brief	This API updates splash screen display info about app for user specified by uid
 *
 * @par		This API is for package-manager installer backends
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	appid	application ID to be enabled or disabled
 * @param[in]	uid	user ID
 * @param[in]	flag	determine enable or disable of app
 * @return	0 if success, error code(<0) if fail
 */
int pkgmgr_parser_update_app_splash_screen_display_info_in_usr_db(const char *appid, uid_t uid, int flag);

/**
 * @fn int pkgmgr_parser_update_app_label_info_in_db(const char *appid, const char *label)
 * @brief	This API updates label info of application
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	appid	application ID to change label
 * @param[in]	label	label to change
 * @return	0 if success, error code(<0) if fail
 */
int pkgmgr_parser_update_app_label_info_in_db(const char *appid, const char *label);

/**
 * @fn int pkgmgr_parser_update_app_label_info_in_usr_db(const char *appid, uid_t uid, const char *label)
 * @brief	This API updates label info of application for user specified by uid
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	appid	application ID to change label
 * @param[in]	uid	user ID
 * @param[in]	label	label to change
 * @return	0 if success, error code(<0) if fail
 */
int pkgmgr_parser_update_app_label_info_in_usr_db(const char *appid, uid_t uid, const char *label);

/**
 * @fn int pkgmgr_parser_update_app_icon_info_in_db(const char *appid, const char *icon_path)
 * @brief	This API updates icon info of application
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	appid		application ID to change label
 * @param[in]	icon_path	icon path to change
 * @return	0 if success, error code(<0) if fail
 */
int pkgmgr_parser_update_app_icon_info_in_db(const char *appid, const char *icon_path);

/**
 * @fn int pkgmgr_parser_update_app_icon_info_in_usr_db(const char *appid, uid_t uid, const char *icon_path)
 * @brief	This API updates icon info of application for user specified by uid
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	appid		application ID to change label
 * @param[in]	uid		user ID
 * @param[in]	icon_path	icon path to change
 * @return	0 if success, error code(<0) if fail
 */
int pkgmgr_parser_update_app_icon_info_in_usr_db(const char *appid, uid_t uid, const char *icon_path);

/**
 * @fn int pkgmgr_parser_register_pkg_update_info_in_usr_db(pkgmgrinfo_updateinfo_h handle, uid_t uid)
 * @brief	This API registers update informations of given packages for user specified by uid
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	handle	update information handle
 * @param[in]	uid	user ID
 * @return	0 if success, error code(<0) if fail
 * @pre None
 * @post	 None
 * @code
static int register_pkg_update_info(pkgmgrinfo_updateinfo_h update_info, uid_t uid)
{
	int ret = 0;
	ret = pkgmgr_parser_register_pkg_update_info_in_usr_db(update_info, uid);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_register_pkg_update_info_in_usr_db(pkgmgrinfo_updateinfo_h handle, uid_t uid);

/**
 * @fn int pkgmgr_parser_register_pkg_update_info_in_db(pkgmgrinfo_updateinfo_h update_info)
 * @brief	This API registers update informations of given packages
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	update_info	update information handle
 * @return	0 if success, error code(<0) if fail
 * @pre	None
 * @post	None
 * @code
static int register_pkg_update_info(pkgmgrinfo_updateinfo_h update_info)
{
	int ret = 0;
	ret = pkgmgr_parser_register_pkg_update_info_in_db(update_info);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_register_pkg_update_info_in_db(pkgmgrinfo_updateinfo_h update_info);

/**
 * @fn int pkgmgr_parser_unregister_pkg_update_info_in_usr_db(const char *pkgid, uid_t uid)
 * @brief	This API unregister update information of certain package for user specified by uid.
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	pkgid	package ID
 * @param[in]	uid	user ID
 * @return	0 if success, error code(<0) if fail
 * @pre	None
 * @post	None
 * @code
static int register_pkg_update_info(pkgmgrinfo_updateinfo_h update_info, uid_t uid)
{
	int ret = 0;
	ret = pkgmgr_parser_register_pkg_update_info_in_db(update_info, uid);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_unregister_pkg_update_info_in_usr_db(const char *pkgid, uid_t uid);

/**
 * @fn int pkgmgr_parser_unregister_pkg_update_info_in_db(const char * pkgid)
 * @brief	This API unregister update information of certain package
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	pkgid	package ID
 * @return	0 if success, error code(<0) if fail
 * @pre	None
 * @post	None
 * @code
static int unregister_pkg_update_info(const char *pkgid)
{
	int ret = 0;
	ret = pkgmgr_parser_unregister_pkg_update_info_in_db(pkgid);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_unregister_pkg_update_info_in_db(const char *pkgid);

/**
 * @fn int pkgmgr_parser_unregister_all_pkg_update_info_in_usr_db(uid_t uid)
 * @brief	This API unregister update information of all packages
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	uid	user ID
 * @return	0 if success, error code(<0) if fail
 * @pre	None
 * @post	None
 * @code
static int unregister_all_pkg_update_info(uid_t uid)
{
	int ret = 0;
	ret = pkgmgr_parser_unregister_all_pkg_update_info_in_usr_db(uid);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_unregister_all_pkg_update_info_in_usr_db(uid_t uid);

/**
 * @fn int pkgmgr_parser_unregister_all_pkg_update_info_in_db(void)
 * @brief	This API unregisters update information of all packages
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @return	0 if success, error code(<0) if fail
 * @pre None
 * @post	 None
 * @code
static int unregister_all_pkg_update_info(void)
{
	int ret = 0;
	ret = pkgmgr_parser_unregister_all_pkg_update_info_in_db();
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_unregister_all_pkg_update_info_in_db(void);

/**
 * @fn int pkgmgr_parser_register_pkg_plugin_info_in_usr_db(manifest_x *mfx, uid_t uid)
 * @brief	This API registers package plugin execution information
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	mfx	manifest structure pointer which contains plugin execution info
 * @return	0 if success, error code(<0) if fail
 * @pre None
 * @post	 None
 * @code
static int register_pkg_plugin_info(manifest_x *mfx)
{
	int ret = 0;
	ret = pkgmgr_parser_register_pkg_plugin_info_in_db(mfx);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_register_pkg_plugin_info_in_db(manifest_x *mfx);
int pkgmgr_parser_register_pkg_plugin_info_in_usr_db(manifest_x *mfx, uid_t uid);

/**
 * @fn int pkgmgr_parser_update_pkg_plugin_info_in_usr_db(manifest_x *mfx, uid_t uid)
 * @brief	This API updates package plugin execution information
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	mfx	manifest structure pointer which contains plugin execution info
 * @return	0 if success, error code(<0) if fail
 * @pre None
 * @post	 None
 * @code
static int update_pkg_plugin_info(manifest_x *mfx)
{
	int ret = 0;
	ret = pkgmgr_parser_update_pkg_plugin_info_in_db(mfx);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_update_pkg_plugin_info_in_db(manifest_x *mfx);
int pkgmgr_parser_update_pkg_plugin_info_in_usr_db(manifest_x *mfx, uid_t uid);

/**
 * @fn int pkgmgr_parser_unregister_pkg_plugin_info_in_usr_db(const char *pkgid, uid_t uid)
 * @brief	This API unregisters package plugin execution information
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	pkgid	package ID
 * @return	0 if success, error code(<0) if fail
 * @pre None
 * @post	 None
 * @code
static int unregister_pkg_plugin_info(const char *pkgid)
{
	int ret = 0;
	ret = pkgmgr_parser_unregister_pkg_plugin_info_in_db(pkgid);
	if (ret < 0)
		return -1;
	return 0;
}
 * @endcode
 */
int pkgmgr_parser_unregister_pkg_plugin_info_in_db(const char *pkgid);
int pkgmgr_parser_unregister_pkg_plugin_info_in_usr_db(const char *pkgid, uid_t uid);

int pkgmgr_parser_create_and_initialize_db(uid_t uid);

int pkgmgr_parser_update_pending_cache(const char *pkgid);

/**
 * @fn int pkgmgr_parser_update_ro_to_rw_pkg_in_db(const char *pkgid)
 * @brief	This API updates package info that updated from RO package to RW package
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	pkgid	package ID
 * @return	0 if success, error code(<0) if fail
 */
int pkgmgr_parser_update_ro_to_rw_pkg_in_db(const char *pkgid);
int pkgmgr_parser_update_ro_to_rw_pkg_in_usr_db(const char *pkgid, uid_t uid);

/**
 * @fn int pkgmgr_parser_update_rw_to_ro_update_pkg_in_db(const char *pkgid)
 * @brief	This API updates package info that updated from RW package to RO to RW updated package
 *
 * @par		This API is only for internal usage
 * @par Sync (or) Async : Synchronous API
 *
 * @param[in]	pkgid	package ID
 * @return	0 if success, error code(<0) if fail
 */
int pkgmgr_parser_update_rw_to_ro_updated_pkg_in_db(const char *pkgid);
int pkgmgr_parser_update_rw_to_ro_updated_pkg_in_usr_db(const char *pkgid, uid_t uid);

/** @} */
#ifdef __cplusplus
}
#endif
#endif				/* __PKGMGR_PARSER_DB_H__ */
/**
 * @}
 * @}
 */
