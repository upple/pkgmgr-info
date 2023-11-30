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

#ifndef __PKGMGRINFO_TYPE_H__
#define __PKGMGRINFO_TYPE_H__

#include <sys/types.h>

/* app background category value */
#define APP_BG_CATEGORY_USER_DISABLE_FALSE_VAL		0x00000
#define APP_BG_CATEGORY_USER_DISABLE_TRUE_VAL		0x00001
#define APP_BG_CATEGORY_MEDIA_VAL			0x00002
#define APP_BG_CATEGORY_DOWNLOAD_VAL			0x00004
#define APP_BG_CATEGORY_BGNETWORK_VAL			0x00008
#define APP_BG_CATEGORY_LOCATION_VAL			0x00010
#define APP_BG_CATEGORY_SENSOR_VAL			0x00020
#define APP_BG_CATEGORY_IOTCOMM_VAL			0x00040
#define APP_BG_CATEGORY_SYSTEM_VAL			0x00080

#define APP_BG_CATEGORY_USER_DISABLE_FALSE_STR		"enable"
#define APP_BG_CATEGORY_USER_DISABLE_TRUE_STR		"disable"
#define APP_BG_CATEGORY_MEDIA_STR			"media"
#define APP_BG_CATEGORY_DOWNLOAD_STR			"download"
#define APP_BG_CATEGORY_BGNETWORK_STR			"background-network"
#define APP_BG_CATEGORY_LOCATION_STR			"location"
#define APP_BG_CATEGORY_SENSOR_STR			"sensor"
#define APP_BG_CATEGORY_IOTCOMM_STR			"iot-communication"
#define APP_BG_CATEGORY_SYSTEM				"system"

/* Integer property for support-mode */
#define	APP_SUPPORT_MODE_ULTRA_POWER_SAVING_VAL		0x00001
#define	APP_SUPPORT_MODE_COOL_DOWN_VAL				0x00002
#define	APP_SUPPORT_MODE_SCREEN_READER_VAL			0x00004

/* String property for support-mode */
#define APP_SUPPORT_MODE_ULTRA_POWER_SAVING_STR		"ultra-power-saving"
#define APP_SUPPORT_MODE_COOL_DOWN_STR		"cool-down"
#define APP_SUPPORT_MODE_SCREEN_READER_STR		"screen-reader"

/**
 * @brief A type to retrieve uid information from the manifest handle
 */
typedef struct {
	uid_t uid;
} pkgmgrinfo_uidinfo_t;

/**
 * @brief A handle to insert certificate information
 */
typedef void *pkgmgrinfo_instcertinfo_h;

/**
 * @brief Certificate Types to be used for setting information
 */
typedef enum {
	PMINFO_SET_AUTHOR_ROOT_CERT = 0,		/**< Author Root Certificate*/
	PMINFO_SET_AUTHOR_INTERMEDIATE_CERT = 1,		/**< Author Intermediate Certificate*/
	PMINFO_SET_AUTHOR_SIGNER_CERT = 2,		/**< Author Signer Certificate*/
	PMINFO_SET_DISTRIBUTOR_ROOT_CERT = 3,		/**< Distributor Root Certificate*/
	PMINFO_SET_DISTRIBUTOR_INTERMEDIATE_CERT = 4,		/**< Distributor Intermediate Certificate*/
	PMINFO_SET_DISTRIBUTOR_SIGNER_CERT = 5,		/**< Distributor Signer Certificate*/
	PMINFO_SET_DISTRIBUTOR2_ROOT_CERT = 6,		/**< End Entity Root Certificate*/
	PMINFO_SET_DISTRIBUTOR2_INTERMEDIATE_CERT = 7,		/**< End Entity Intermediate Certificate*/
	PMINFO_SET_DISTRIBUTOR2_SIGNER_CERT = 8,		/**< End Entity Signer Certificate*/
} pkgmgrinfo_instcert_type;

typedef enum {
	PMINFO_CERT_COMPARE_MATCH,
	PMINFO_CERT_COMPARE_MISMATCH,
	PMINFO_CERT_COMPARE_LHS_NO_CERT,
	PMINFO_CERT_COMPARE_RHS_NO_CERT,
	PMINFO_CERT_COMPARE_BOTH_NO_CERT,
	PMINFO_CERT_COMPARE_ERROR,
} pkgmgrinfo_cert_compare_result_type_e;

typedef enum {
	PMINFO_APPINFO_GET_BASICINFO = 0x0001,
	PMINFO_APPINFO_GET_LABEL = 0x0002,
	PMINFO_APPINFO_GET_ICON = 0x0004,
	PMINFO_APPINFO_GET_CATEGORY = 0x0008,
	PMINFO_APPINFO_GET_APP_CONTROL = 0x0010,
	PMINFO_APPINFO_GET_METADATA = 0x0020,
	PMINFO_APPINFO_GET_SPLASH_SCREEN = 0x0040,
	PMINFO_APPINFO_GET_RES_CONTROL = 0x0080,
	PMINFO_APPINFO_GET_ALL = 0x00FF
} pkgmgrinfo_appinfo_get_option;

typedef enum {
	PMINFO_PKGINFO_GET_BASICINFO = 0x0001,
	PMINFO_PKGINFO_GET_LABEL = 0x0002,
	PMINFO_PKGINFO_GET_ICON = 0x0004,
	PMINFO_PKGINFO_GET_AUTHOR = 0x0008,
	PMINFO_PKGINFO_GET_DESCRIPTION = 0x0010,
	PMINFO_PKGINFO_GET_PRIVILEGE = 0x0020,
	PMINFO_PKGINFO_GET_APPDEFINED_PRIVILEGE = 0x0040,
	PMINFO_PKGINFO_GET_DEPENDENCY = 0x0080,
	PMINFO_PKGINFO_GET_RES_INFO = 0x0100,
	PMINFO_PKGINFO_GET_METADATA = 0x0200,
	PMINFO_PKGINFO_GET_ALL = 0x03FF
} pkgmgrinfo_pkginfo_get_option;

/**
 * @brief API return values
 */
enum {
	PMINFO_R_ENOENT = -3,		/**< No result */
	PMINFO_R_EINVAL = -2,		/**< Invalid argument */
	PMINFO_R_ERROR = -1,		/**< General error */
	PMINFO_R_OK = 0			/**< General success */
};

/**
 * @brief Value to be used when filtering based on install location
 */
#define	PMINFO_PKGINFO_INSTALL_LOCATION_AUTO		"LOCATION_AUTO"

/**
 * @brief Value to be used when filtering based on install location
 */
#define	PMINFO_PKGINFO_INSTALL_LOCATION_INTERNAL	"LOCATION_INTERNAL"

/**
 * @brief Value to be used when filtering based on install location
 */
#define	PMINFO_PKGINFO_INSTALL_LOCATION_EXTERNAL	"LOCATION_EXTERNAL"

/**
 * @brief Value to be used when get/set update information
 */
#define PMINFO_UPDATEINFO_TYPE_FORCE	"force"

/**
 * @brief Value to be used when get/set update information
 */
#define PMINFO_UPDATEINFO_TYPE_OPTIONAL	"optional"

/**
 * @brief Value to be used when get/set update information
 */
#define PMINFO_UPDATEINFO_TYPE_NONE	"none"

typedef enum {
	PMINFO_UPDATEINFO_NONE = 0,		/**<No update info exists*/
	PMINFO_UPDATEINFO_FORCE,		/**<Don't launch application if it's not updated*/
	PMINFO_UPDATEINFO_OPTIONAL		/**<Update exists but not force user to update it*/
} pkgmgrinfo_updateinfo_update_type;

typedef enum {
	PMINFO_HWACCELERATION_OFF = 0,		/**< Don't use hardware acceleration*/
	PMINFO_HWACCELERATION_ON = 1,		/**< Use hardware acceleration*/
	PMINFO_HWACCELERATION_DEFAULT = 2		/**< Follow system setting for hardware acceleration */
} pkgmgrinfo_app_hwacceleration;

typedef enum {
	PMINFO_SCREENREADER_OFF = 0,		/**< Don't use screen reader*/
	PMINFO_SCREENREADER_ON = 1,		/**< Use screen reader*/
	PMINFO_SCREENREADER_USE_SYSTEM_SETTING = 2		/**< Follow system setting for screen reader */
} pkgmgrinfo_app_screenreader;

typedef enum {
	PMINFO_RECENTIMAGE_USE_ICON = 0,		/**<Use icon for recent image*/
	PMINFO_RECENTIMAGE_USE_CAPTURE = 1,		/**< Use capture for recent image*/
	PMINFO_RECENTIMAGE_USE_NOTHING = 2		/**< Don't use recent image */
} pkgmgrinfo_app_recentimage;

/**
 * @brief A handle to get package information
 */
typedef void *pkgmgrinfo_pkginfo_h;

/**
 * @brief A handle to get application information
 */
typedef void *pkgmgrinfo_appinfo_h;

/**
 * @brief A handle to get certificate information
 */
typedef void *pkgmgrinfo_certinfo_h;

/**
 * @brief A handle to filter package information
 */
typedef void *pkgmgrinfo_pkginfo_filter_h;

/**
 * @brief A handle to filter package metadata information
 */
typedef void *pkgmgrinfo_pkginfo_metadata_filter_h;

/**
 * @brief A handle to get/set package update information
 */
typedef void *pkgmgrinfo_updateinfo_h;

/**
 * @brief A handle to filter application information
 */
typedef void *pkgmgrinfo_appinfo_filter_h;

/**
 * @brief A handle to filter application metadata  information
 */
typedef void *pkgmgrinfo_appinfo_metadata_filter_h;

/**
 * @brief A handle to get package archive information
 */
typedef void *pkgmgrinfo_archiveinfo_h;

/**
 * @brief A handle to get allowed package required privilege
 */
typedef void *required_privilege_h;

/**
 * @brief A handle to get app control information
 */
typedef void *pkgmgrinfo_appinfo_app_control_h;

/**
 * @brief A handle to get privilege
 */
typedef void *pkgmgrinfo_pkginfo_privilege_h;

/**
 * @brief type definition.
 */
typedef void pkgmgrinfo_client;

/**
 * @fn int (*pkgmgrinfo_foreach_updateinfo_cb) (const pkgmgrinfo_updateinfo_h handle, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_updateinfo_foreach_updateinfo()
 *
 * @param[in] handle the package update info handle
 * @param[in] user_data user data passed to pkgmgrinfo_foreach_pkg_update info()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_updateinfo_foreach_updateinfo()
 */
typedef int (*pkgmgrinfo_foreach_updateinfo_cb) (const pkgmgrinfo_updateinfo_h handle,
							void *user_data);

/**
 * @fn int (*pkgmgrinfo_pkg_list_cb) (const pkgmgrinfo_pkginfo_h handle, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_pkginfo_get_list(), pkgmgrinfo_pkginfo_filter_foreach_pkginfo()
 *
 * @param[in] handle the pkginfo handle
 * @param[in] user_data user data passed to pkgmgrinfo_pkginfo_get_list(), pkgmgrinfo_pkginfo_filter_foreach_pkginfo()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_pkginfo_get_list()
 * @see  pkgmgrinfo_pkginfo_filter_foreach_pkginfo()
 */
typedef int (*pkgmgrinfo_pkg_list_cb) (const pkgmgrinfo_pkginfo_h handle,
							void *user_data);

/**
 * @fn int (*pkgmgrinfo_app_list_cb) (const pkgmgrinfo_appinfo_h handle, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_appinfo_get_list(), pkgmgrinfo_appinfo_filter_foreach_appinfo(), pkgmgrinfo_appinfo_metadata_filter_foreach()
 *
 * @param[in] handle the appinfo handle
 * @param[in] user_data user data passed to pkgmgrinfo_appinfo_get_list(), pkgmgrinfo_appinfo_filter_foreach_appinfo(), pkgmgrinfo_appinfo_metadata_filter_foreach()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_appinfo_get_list()
 * @see  pkgmgrinfo_appinfo_filter_foreach_appinfo()
 * @see  pkgmgrinfo_appinfo_metadata_filter_foreach()
 */
typedef int (*pkgmgrinfo_app_list_cb) (const pkgmgrinfo_appinfo_h handle,
							void *user_data);

/**
 * @fn int (*pkgmgrinfo_app_category_list_cb) (const char *category_name, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_appinfo_foreach_category()
 *
 * @param[in] category_name the name of the category
 * @param[in] user_data user data passed to pkgmgrinfo_appinfo_foreach_category()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_appinfo_foreach_category()
 */
typedef int (*pkgmgrinfo_app_category_list_cb) (const char *category_name,
							void *user_data);

/**
 * @fn int (*pkgmgrinfo_pkg_privilege_list_cb) (const char *privilege_name, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_pkginfo_foreach_privilege()
 *
 * @param[in] privilege_name the name of the privilege
 * @param[in] user_data user data passed to pkgmgrinfo_pkginfo_foreach_privilege()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_pkginfo_foreach_privilege()
 */
typedef int (*pkgmgrinfo_pkg_privilege_list_cb) (const char *privilege_name,
							void *user_data);

/**
 * @fn int (*pkgmgrinfo_pkg_privilege_list_cb_v2) (pkgmgrinfo_pkginfo_privilege_h privilege, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_pkginfo_foreach_privilege_v2()
 *
 * @param[in] privilege the handle of the privilege
 * @param[in] user_data user data passed to pkgmgrinfo_pkginfo_foreach_privilege_v2()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_pkginfo_foreach_privilege_v2()
 */
typedef int (*pkgmgrinfo_pkg_privilege_list_cb_v2) (
		pkgmgrinfo_pkginfo_privilege_h privilege, void *user_data);

/**
 * @fn int (*pkgmgrinfo_pkg_appdefined_privilege_list_cb) (const char *privilege_name, const char *license_path, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_pkginfo_foreach_appdefined_privilege()
 *
 * @param[in] privilege_name the name of the privilege
 * @param[in] license_path the path of the license
 * @param[in] user_data user data passed to pkgmgrinfo_pkginfo_foreach_appdefined_privilege()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_pkginfo_foreach_appdefined_privilege()
 */
typedef int (*pkgmgrinfo_pkg_appdefined_privilege_list_cb) (const char *privilege_name,
							const char *license_path,
							void *user_data);
/**
 * @fn int (*pkgmgrinfo_pkg_dependency_list_cb) (const char *from, const char *to, const char *type, const char *required_version, void *user_data)
 *
 * @brief Specifies the dependency info of given package passed to pkgmgrinfo_pkginfo_foreach_dependency(), pkgmgrinfo_pkginfo_foreach_required_by(), pkgmgrinfo_archiveinfo_foreach_dependency()
 *
 * @param[in] from the pkgid which depends other package
 * @param[in] to the pkgid which has dependency with given package
 * @param[in] type type of dependency
 * @param[in] required_version required version of dependency
 * @param[in] user_data user data passed
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_pkginfo_foreach_dependency()
 * @see  pkgmgrinfo_pkginfo_foreach_required_by()
 */
typedef int (*pkgmgrinfo_pkg_dependency_list_cb) (const char *from, const char *to,
		const char *type, const char *required_version,
		void *user_data);

/**
 * @fn int (*pkgmgrinfo_pkg_metadata_list_cb) (const char *metadata_key, const char *metadata_value, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_pkginfo_foreach_metadata()
 *
 * @param[in] metadata_name the name of the metadata
 * @param[in] metadata_value the value of the metadata
 * @param[in] user_data user data passed to pkgmgrinfo_pkginfo_foreach_metadata()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_pkginfo_foreach_metadata()
 */
typedef int (*pkgmgrinfo_pkg_metadata_list_cb) (const char *metadata_key,
							const char *metadata_value, void *user_data);

/**
 * @fn int (*pkgmgrinfo_plugin_list_cb) (const char *pkgid, const char *appid, const char *plugin_type, const char *plugin_name, void *user_data);
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_plugininfo_foreach_plugininfo()
 *
 * @param[in] pkgid the name of the package
 * @param[in] appid the name of the application
 * @param[in] plugin_type the type of the executed plugin
 * @param[in] plugin_name the name of the executed plugin
 * @param[in] user_data user data passed to pkgmgrinfo_plugininfo_foreach_plugininfo()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_plugininfo_foreach_plugininfo()
 */
typedef int (*pkgmgrinfo_plugin_list_cb) (const char *pkgid, const char *appid,
		const char *plugin_type, const char *plugin_name,
		void *user_data);

/**
 * @fn int (*pkgmgrinfo_res_allowed_package_list_cb) (
		const char *allowed_package,
		required_privilege_h privilege_handle, void *user_data);
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_pkginfo_foreach_res_allowed_package()
 *
 * @param[in] allowed_package the name of the package
 * @param[in] privilege_handle the required privilege handle of the package
 * @param[in] user_data user data passed to pkgmgrinfo_pkginfo_foreach_res_allowed_package()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_pkginfo_foreach_res_allowed_package()
 */
typedef int (*pkgmgrinfo_res_allowed_package_list_cb) (
		const char *allowed_package,
		required_privilege_h privilege_handle, void *user_data);

/**
 * @fn int (*pkgmgrinfo_app_metadata_list_cb) (const char *metadata_key, const char *metadata_value, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_appinfo_foreach_metadata()
 *
 * @param[in] metadata_name the name of the metadata
 * @param[in] metadata_value the value of the metadata
 * @param[in] user_data user data passed to pkgmgrinfo_appinfo_foreach_metadata()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_appinfo_foreach_metadata()
 */
typedef int (*pkgmgrinfo_app_metadata_list_cb) (const char *metadata_key,
							const char *metadata_value, void *user_data);

/**
 * @fn int (*pkgmgrinfo_app_control_list_cb) (const char *operation, const char *uri, const char *mime, void *user_data);
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_appinfo_foreach_appcontrol()
 *
 * @param[in] operation The operation of the app-control
 * @param[in] uri       The URI of the app-control
 * @param[in] mime      The MIME-Type of the app-control
 * @param[in] user_data user data passed to pkgmgrinfo_appinfo_foreach_appcontrol()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_appinfo_foreach_appcontrol()
 */
typedef int (*pkgmgrinfo_app_control_list_cb) (const char *operation, const char *uri, const char *mime,
							void *user_data);
/**
 * @fn int (*pkgmgrinfo_app_control_list_cb_v2) (const char *operation, const char *uri, const char *mime, const char *id, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_appinfo_foreach_appcontrol_info()
 *
 * @param[in] operation The operation of the app-control
 * @param[in] uri       The URI of the app-control
 * @param[in] mime      The MIME-Type of the app-control
 * @param[in] id        The ID of the app-control
 * @param[in] user_data The user data passed from pkgmgrinfo_appinfo_foreach_appcontrol_v2()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_appinfo_foreach_appcontrol_v2()
 */
typedef int (*pkgmgrinfo_app_control_list_cb_v2) (const char *operation,
		const char *uri, const char *mime, const char *id,
		void *user_data);
/**
 * @fn int (*pkgmgrinfo_app_control_list_cb_v3) (pkgmgrinfo_appinfo_app_control_h app_control, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_appinfo_foreach_appcontrol_v3()
 *
 * @param[in] app_control The handle of the app-control
 * @param[in] user_data   The user data passed from pkgmgrinfo_appinfo_foreach_appcontrol_v3()
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_appinfo_foreach_appcontrol_v3()
 */
typedef int (*pkgmgrinfo_app_control_list_cb_v3) (
		pkgmgrinfo_appinfo_app_control_h app_control,
		void *user_data);

/**
 * @fn int (*pkgmgrinfo_app_background_category_list_cb) (const char *category_name, void *user_data)
 *
 * @brief Specifies the type of function passed to pkgmgrinfo_appinfo_foreach_background_category()
 *
 * @param[in] category_name retrieved background category name
 * @param[in] user_data user data passed to pkgmgrinfo_appinfo_foreach_background_category
 *
 * @return 0 if success, negative value(<0) if fail. Callback is not called if return value is negative.\n
 *
 * @see  pkgmgrinfo_appinfo_foreach_background_category()
 */
typedef int (*pkgmgrinfo_app_background_category_list_cb) (const char *category_name, void *user_data);

/**
 * @fn int (*pkgmgrinfo_app_splash_screen_list_cb)(const char *src,
 *		const char *type, const char *orientation,
 *		const char *indicatordisplay, const char *color_depth,
 *		void *user_data);
 * @brief Specifies the type of function passed to pkgmgrinfo_appinfo_foreach_splash_screen()
 *
 * @param[in] src the source of the splashscreen
 * @param[in] type the type of the splashscreen
 * @param[in] orientation the orientation of the splashscreen
 * @param[in] indicatordisplay the indicator-display of the splashscreen
 * @param[in] operation the app-control operation of the splashscreen
 * @param[in] color_depth the color-depth of the splashscreen
 * @param[in] user_data user data passed to pkgmgrinfo_appinfo_foreach_splash_screen()
 *
 * @return 0 if success, negative value(<0) if fail, Callback is not called if return value is negative.\n
 *
 * @see	pkgmgrinfo_appinfo_foreach_splash_screen()
 */
typedef int (*pkgmgrinfo_app_splash_screen_list_cb)(const char *src,
		const char *type, const char *orientation,
		const char *indicatordisplay, const char *operation,
		const char *color_depth, void *user_data);

/**
 * @fn int (*pkgmgrinfo_app_res_control_list_cb) (const char *res_type,
		const char *min_res_version, const char *max_res_version,
		const char *auto_close, void *user_data);
 * @brief Specifies the type of function passed to pkgmgrinfo_appinfo_foreach_res_control()
 *
 * @param[in] res_type the resource type of the res_control
 * @param[in] min_res_version the minimum resource version of the res_control
 * @param[in] max_res_version the maximum resource version of the res_control
 * @param[in] auto_close the auto close of the res_control
 * @param[in] user_data user data passed to pkgmgrinfo_appinfo_foreach_res_control()
 *
 * @return 0 if success, negative value(<0) if fail, Callback is not called if return value is negative.\n
 *
 * @see	pkgmgrinfo_appinfo_foreach_res_control()
 */

typedef int (*pkgmgrinfo_app_res_control_list_cb) (const char *res_type,
		const char *min_res_version, const char *max_res_version,
		const char *auto_close, void *user_data);



/**
 * @brief Install Location Types
 */
typedef enum {
	PMINFO_INSTALL_LOCATION_AUTO = 0,		/**< Auto*/
	PMINFO_INSTALL_LOCATION_INTERNAL_ONLY,		/**< Internal Installation*/
	PMINFO_INSTALL_LOCATION_PREFER_EXTERNAL,		/**< External Installation*/
} pkgmgrinfo_install_location;

/**
 * @brief Application Component Types
 */
typedef enum {
	PMINFO_ALL_APP = 0,             /**< All Application*/
	PMINFO_UI_APP,                  /**< UI Application*/
	PMINFO_SVC_APP,                 /**< Service Application*/
	PMINFO_WIDGET_APP,              /**< Widget Application*/
	PMINFO_WATCH_APP,               /**< Watch Application*/
	PMINFO_COMPONENT_BASED_APP,     /**< Component-based Application (Since 5.5)*/
} pkgmgrinfo_app_component;

/**
 * @brief Application Storage Types
 */
typedef enum {
	PMINFO_INTERNAL_STORAGE = 0,		/**< Internal Storage*/
	PMINFO_EXTERNAL_STORAGE = 1,		/**< External Storage*/
	PMINFO_EXTENDED_STORAGE = 2,		/**< Extended Storage*/
} pkgmgrinfo_installed_storage;

/**
 * @brief Certificate Types to be used for getting information
 */
typedef enum {
	PMINFO_AUTHOR_ROOT_CERT = 0,		/**< Author Root Certificate*/
	PMINFO_AUTHOR_INTERMEDIATE_CERT = 1,		/**< Author Intermediate Certificate*/
	PMINFO_AUTHOR_SIGNER_CERT = 2,		/**< Author Signer Certificate*/
	PMINFO_DISTRIBUTOR_ROOT_CERT = 3,		/**< Distributor Root Certificate*/
	PMINFO_DISTRIBUTOR_INTERMEDIATE_CERT = 4,		/**< Distributor Intermediate Certificate*/
	PMINFO_DISTRIBUTOR_SIGNER_CERT = 5,		/**< Distributor Signer Certificate*/
	PMINFO_DISTRIBUTOR2_ROOT_CERT = 6,		/**< End Entity Root Certificate*/
	PMINFO_DISTRIBUTOR2_INTERMEDIATE_CERT = 7,		/**< End Entity Intermediate Certificate*/
	PMINFO_DISTRIBUTOR2_SIGNER_CERT = 8,		/**< End Entity Signer Certificate*/
} pkgmgrinfo_cert_type;

/**
 * @brief version comparison Types
 */
typedef enum {
	PMINFO_VERSION_OLD = -1,
	PMINFO_VERSION_SAME,
	PMINFO_VERSION_NEW,
} pkgmgrinfo_version_compare_type;

/**
 * @brief Install Location Types to be used when setting data in DB
 */
typedef enum {
	INSTALL_INTERNAL = 0,		/**< Internal Installation*/
	INSTALL_EXTERNAL,		/**< External Installation*/
	INSTALL_EXTENDED,		/**< Extended Installation*/
} INSTALL_LOCATION;

/**
 * @brief permission Types
 */
typedef enum {
	PMINFO_PERMISSION_NORMAL = 0,		/**< permission normal*/
	PMINFO_PERMISSION_SIGNATURE,		/**< permission type is signature*/
	PMINFO_PERMISSION_PRIVILEGE,		/**< permission type is privilege*/
} pkgmgrinfo_permission_type;

typedef enum {
	PMINFO_PRIVILEGE_NORMAL = 0,		/**< normal privilege*/
	PMINFO_PRIVILEGE_APPDEFINES,		/**< appdefines privilege*/
} pkgmgrinfo_privilege_category;

#endif
