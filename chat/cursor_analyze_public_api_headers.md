# Analyze public API headers
_Exported on 2026. 2. 11. at 18시 57분 56초 GMT+9 from Cursor (2.4.31)_

---

**Cursor**


Listing header files in the include directory, then reading and analyzing them.



Searching for header files in the include directory:



Reading `pkgmgr-info.h` in sections:



Extracting function signatures from `pkgmgr-info.h`:



## Analysis of pkgmgr-info Public Headers

### 1. **pkgmgrinfo_basic.h**

#### Type Definitions:
- `metadata_x` - Key-value metadata
- `permission_x` - Permission type and value
- `icon_x` - Icon info (text, lang, section, size, resolution, dpi)
- `image_x` - Image info (text, lang, section)
- `define_x` - Path with allowed/request lists
- `datashare_x` - Data sharing definitions
- `description_x` - Name, text, language
- `label_x` - Name, text, language
- `author_x` - Email, href, text, language
- `license_x` - Text and language
- `notification_x` - Name and text
- `appcontrol_x` - Operation, URI, MIME, visibility, ID, privileges
- `compatibility_x` - Name and text
- `plugin_x` - Package ID, app ID, plugin type, plugin name
- `datacontrol_x` - Provider ID, access, type, trusted flag, privileges
- `splashscreen_x` - Source, type, DPI, orientation, indicator display, operation, color depth
- `privilege_x` - Type and value
- `appdefined_privilege_x` - Type, value, license
- `dependency_x` - Package ID, depends on, type, required version
- `res_allowed_package_x` - Allowed package with required privileges
- `res_control_x` - Resource type, min/max versions, auto-close flag
- `application_x` - Application info (app ID, exec, attributes, lists)
- `package_x` - Package info (name, version, location, flags, lists)
- `updateinfo_x` - Package ID, version, update type
- `manifest_x` - Alias for `package_x`

#### Public API Functions:
1. `void pkgmgrinfo_basic_free_application(application_x *application)` - Free application structure
2. `void pkgmgrinfo_basic_free_dependency(dependency_x *dependency)` - Free dependency structure
3. `void pkgmgrinfo_basic_free_package(package_x *package)` - Free package structure

---

### 2. **pkgmgrinfo_type.h**

#### Type Definitions & Enums:

**Handles:**
- `pkgmgrinfo_pkginfo_h` - Package information handle
- `pkgmgrinfo_appinfo_h` - Application information handle
- `pkgmgrinfo_certinfo_h` - Certificate information handle
- `pkgmgrinfo_pkginfo_filter_h` - Package filter handle
- `pkgmgrinfo_pkginfo_metadata_filter_h` - Package metadata filter handle
- `pkgmgrinfo_updateinfo_h` - Update information handle
- `pkgmgrinfo_appinfo_filter_h` - Application filter handle
- `pkgmgrinfo_appinfo_metadata_filter_h` - Application metadata filter handle
- `pkgmgrinfo_archiveinfo_h` - Archive information handle
- `required_privilege_h` - Required privilege handle
- `pkgmgrinfo_appinfo_app_control_h` - App control handle
- `pkgmgrinfo_pkginfo_privilege_h` - Privilege handle
- `pkgmgrinfo_instcertinfo_h` - Certificate info handle for setting

**Enums:**
- `pkgmgrinfo_instcert_type` - Certificate types for setting (AUTHOR/DISTRIBUTOR root/intermediate/signer)
- `pkgmgrinfo_cert_compare_result_type_e` - Certificate comparison results
- `pkgmgrinfo_appinfo_get_option` - Options for getting app info (bit flags)
- `pkgmgrinfo_pkginfo_get_option` - Options for getting package info (bit flags)
- `pkgmgrinfo_updateinfo_update_type` - Update info types (NONE/FORCE/OPTIONAL)
- `pkgmgrinfo_app_hwacceleration` - Hardware acceleration settings
- `pkgmgrinfo_app_screenreader` - Screen reader settings
- `pkgmgrinfo_app_recentimage` - Recent image type
- `pkgmgrinfo_install_location` - Install location types
- `pkgmgrinfo_app_component` - Application component types
- `pkgmgrinfo_installed_storage` - Storage types
- `pkgmgrinfo_cert_type` - Certificate types for getting
- `pkgmgrinfo_version_compare_type` - Version comparison results
- `pkgmgrinfo_permission_type` - Permission types
- `pkgmgrinfo_privilege_category` - Privilege categories

**Callback Types:**
- `pkgmgrinfo_foreach_updateinfo_cb` - Update info iteration callback
- `pkgmgrinfo_pkg_list_cb` - Package list callback
- `pkgmgrinfo_app_list_cb` - Application list callback
- `pkgmgrinfo_app_category_list_cb` - Category list callback
- `pkgmgrinfo_pkg_privilege_list_cb` - Privilege list callback
- `pkgmgrinfo_pkg_privilege_list_cb_v2` - Privilege list callback v2
- `pkgmgrinfo_pkg_appdefined_privilege_list_cb` - App-defined privilege callback
- `pkgmgrinfo_pkg_dependency_list_cb` - Dependency callback
- `pkgmgrinfo_pkg_metadata_list_cb` - Metadata callback
- `pkgmgrinfo_plugin_list_cb` - Plugin list callback
- `pkgmgrinfo_res_allowed_package_list_cb` - Resource allowed package callback
- `pkgmgrinfo_app_metadata_list_cb` - App metadata callback
- `pkgmgrinfo_app_control_list_cb` - App control callback
- `pkgmgrinfo_app_control_list_cb_v2` - App control callback v2
- `pkgmgrinfo_app_control_list_cb_v3` - App control callback v3
- `pkgmgrinfo_app_background_category_list_cb` - Background category callback
- `pkgmgrinfo_app_splash_screen_list_cb` - Splash screen callback
- `pkgmgrinfo_app_res_control_list_cb` - Resource control callback

**Constants:**
- Background category values and strings
- Support mode values and strings
- Return codes: `PMINFO_R_OK`, `PMINFO_R_ERROR`, `PMINFO_R_EINVAL`, `PMINFO_R_ENOENT`
- Install location constants
- Update info type constants

---

### 3. **pkgmgrinfo_extension.h**

#### Public API Functions:
1. `int pkgmgrinfo_pkginfo_to_parcel(pkgmgrinfo_pkginfo_h handle, parcel_h* parcel)` - Convert package info to parcel
2. `int pkgmgrinfo_appinfo_to_parcel(pkgmgrinfo_appinfo_h handle, parcel_h* parcel)` - Convert app info to parcel
3. `int pkgmgrinfo_pkginfo_from_parcel(parcel_h parcel, pkgmgrinfo_pkginfo_h* handle)` - Create package info from parcel
4. `int pkgmgrinfo_appinfo_from_parcel(parcel_h parcel, pkgmgrinfo_appinfo_h* handle)` - Create app info from parcel
5. `uid_t pkgmgrinfo_getuid(void)` - Get current user ID
6. `uid_t pkgmgrinfo_get_owner_uid(uid_t uid)` - Get owner UID for given UID

---

### 4. **pkgmgr-info.h** (Main Header)

#### Package Information APIs:

**Package List & Retrieval:**
- `pkgmgrinfo_pkginfo_get_list()` - Get list of installed packages
- `pkgmgrinfo_pkginfo_get_usr_list()` - Get list for specific user
- `pkgmgrinfo_pkginfo_get_disabled_list()` - Get disabled packages
- `pkgmgrinfo_pkginfo_get_pkginfo()` - Get package info handle
- `pkgmgrinfo_pkginfo_get_disabled_pkginfo()` - Get disabled package info
- `pkgmgrinfo_pkginfo_get_all_pkginfo()` - Get package info regardless of status

**Package Property Getters:**
- `pkgmgrinfo_pkginfo_get_pkgname()` - Get package name
- `pkgmgrinfo_pkginfo_get_pkgid()` - Get package ID
- `pkgmgrinfo_pkginfo_get_type()` - Get package type
- `pkgmgrinfo_pkginfo_get_version()` - Get version
- `pkgmgrinfo_pkginfo_get_api_version()` - Get API version
- `pkgmgrinfo_pkginfo_get_icon()` - Get icon
- `pkgmgrinfo_pkginfo_get_label()` - Get label
- `pkgmgrinfo_pkginfo_get_description()` - Get description
- `pkgmgrinfo_pkginfo_get_author_name/email/href()` - Get author info
- `pkgmgrinfo_pkginfo_get_installed_storage()` - Get storage location
- `pkgmgrinfo_pkginfo_get_installed_time()` - Get install time
- `pkgmgrinfo_pkginfo_is_removable/movable/preload/system/readonly/update/support_disable/global/lib/accessible()` - Boolean checks

**Package Filtering:**
- `pkgmgrinfo_pkginfo_filter_create()` - Create filter
- `pkgmgrinfo_pkginfo_filter_destroy()` - Destroy filter
- `pkgmgrinfo_pkginfo_filter_add_bool/int/string()` - Add filter conditions
- `pkgmgrinfo_pkginfo_filter_foreach_pkginfo()` - Iterate filtered packages
- `pkgmgrinfo_pkginfo_filter_count()` - Count filtered packages

**Package Iteration:**
- `pkgmgrinfo_pkginfo_foreach_privilege()` - Iterate privileges
- `pkgmgrinfo_pkginfo_foreach_appdefined_privilege()` - Iterate app-defined privileges
- `pkgmgrinfo_pkginfo_foreach_plugin()` - Iterate plugins
- `pkgmgrinfo_pkginfo_foreach_metadata()` - Iterate metadata
- `pkgmgrinfo_pkginfo_foreach_dependency()` - Iterate dependencies
- `pkgmgrinfo_pkginfo_foreach_res_allowed_package()` - Iterate allowed packages

**Application Information APIs:**

**Application List & Retrieval:**
- `pkgmgrinfo_appinfo_get_list()` - Get apps for a package
- `pkgmgrinfo_appinfo_get_installed_list()` - Get all installed apps
- `pkgmgrinfo_appinfo_get_appinfo()` - Get app info handle
- `pkgmgrinfo_appinfo_get_disabled_appinfo()` - Get disabled app info
- `pkgmgrinfo_appinfo_get_all_appinfo()` - Get app info regardless of status

**Application Property Getters:**
- `pkgmgrinfo_appinfo_get_appid()` - Get app ID
- `pkgmgrinfo_appinfo_get_pkgname/pkgid/pkgtype()` - Get package info
- `pkgmgrinfo_appinfo_get_exec()` - Get executable name
- `pkgmgrinfo_appinfo_get_icon()` - Get icon
- `pkgmgrinfo_appinfo_get_label()` - Get label
- `pkgmgrinfo_appinfo_get_localed_label()` - Get localized label
- `pkgmgrinfo_appinfo_get_component()` - Get component type
- `pkgmgrinfo_appinfo_get_apptype()` - Get app type
- `pkgmgrinfo_appinfo_get_hwacceleration()` - Get hardware acceleration setting
- `pkgmgrinfo_appinfo_get_screenreader()` - Get screen reader setting
- `pkgmgrinfo_appinfo_is_nodisplay/multiple/taskmanage/enabled/onboot/autorestart/mainapp/preload/submode/process_pool/ui_gadget/support_disable/removable/system/disabled/global()` - Boolean checks

**Application Iteration:**
- `pkgmgrinfo_appinfo_foreach_category()` - Iterate categories
- `pkgmgrinfo_appinfo_foreach_metadata()` - Iterate metadata
- `pkgmgrinfo_appinfo_foreach_appcontrol()` - Iterate app controls
- `pkgmgrinfo_appinfo_foreach_background_category()` - Iterate background categories
- `pkgmgrinfo_appinfo_foreach_splash_screen()` - Iterate splash screens
- `pkgmgrinfo_appinfo_foreach_res_control()` - Iterate resource controls

**Application Filtering:**
- `pkgmgrinfo_appinfo_filter_create/destroy()` - Filter management
- `pkgmgrinfo_appinfo_filter_add_bool/int/string()` - Add filter conditions
- `pkgmgrinfo_appinfo_filter_foreach_appinfo()` - Iterate filtered apps
- `pkgmgrinfo_appinfo_filter_count()` - Count filtered apps

**Certificate Information APIs:**
- `pkgmgrinfo_pkginfo_create_certinfo()` - Create cert info handle
- `pkgmgrinfo_pkginfo_load_certinfo()` - Load cert info from DB
- `pkgmgrinfo_pkginfo_get_cert_value()` - Get certificate value
- `pkgmgrinfo_pkginfo_destroy_certinfo()` - Destroy cert info handle
- `pkgmgrinfo_delete_certinfo()` - Delete cert info from DB
- `pkgmgrinfo_create_certinfo_set_handle()` - Create cert set handle
- `pkgmgrinfo_set_cert_value()` - Set certificate value
- `pkgmgrinfo_save_certinfo()` - Save cert info to DB
- `pkgmgrinfo_destroy_certinfo_set_handle()` - Destroy cert set handle

**Update Information APIs:**
- `pkgmgrinfo_updateinfo_create/destroy()` - Update info handle management
- `pkgmgrinfo_updateinfo_get_updateinfo()` - Get update info
- `pkgmgrinfo_updateinfo_set_pkgid/version/type()` - Set update info
- `pkgmgrinfo_updateinfo_get_pkgid/version/update_type()` - Get update info
- `pkgmgrinfo_updateinfo_foreach_updateinfo()` - Iterate update info

**Archive Information APIs:**
- `pkgmgrinfo_archiveinfo_get_archiveinfo()` - Get archive info from path
- `pkgmgrinfo_archiveinfo_destroy_archiveinfo()` - Destroy archive handle
- `pkgmgrinfo_archiveinfo_get_pkgid/type/version/api_version/description/label/author/icon()` - Get archive properties
- `pkgmgrinfo_archiveinfo_foreach_dependency()` - Iterate archive dependencies

**App Control APIs:**
- `pkgmgrinfo_appinfo_foreach_appcontrol_v2/v3()` - Iterate app controls (versions)
- `pkgmgrinfo_appinfo_appcontrol_get_operation/uri/mime/id()` - Get app control properties
- `pkgmgrinfo_appinfo_appcontrol_foreach_privilege()` - Iterate app control privileges

**Utility Functions:**
- `pkgmgrinfo_compare_package_version()` - Compare package versions
- `pkgmgrinfo_pkginfo_set_installed_storage()` - Set installed storage location
- `pkgmgrinfo_pkginfo_destroy_pkginfo()` - Destroy package info handle
- `pkgmgrinfo_appinfo_destroy_appinfo()` - Destroy app info handle
- `pkgmgrinfo_appinfo_clone_appinfo()` - Clone app info handle

**Multi-user Support:**
Many functions have `_usr_` variants that accept a `uid_t` parameter for multi-user support.

---

## Summary

The pkgmgr-info library provides:
- Package management: query installed packages, properties, filtering
- Application management: query apps, properties, filtering
- Certificate management: get/set certificate information
- Update management: handle package update information
- Archive inspection: read package archive information
- Filtering and iteration: filter and iterate packages/apps with callbacks
- Multi-user support: user-specific queries

All APIs return `PMINFO_R_OK` (0) on success, or negative error codes (`PMINFO_R_ERROR`, `PMINFO_R_EINVAL`, `PMINFO_R_ENOENT`) on failure.

