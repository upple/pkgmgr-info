/*
 * Copyright (c) 2000 - 2017 Samsung Electronics Co., Ltd. All rights reserved.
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

#ifndef __PKGMGR_PARSER_DB_QUERIES_H__
#define __PKGMGR_PARSER_DB_QUERIES_H__

#define QUERY_CREATE_TABLE_PACKAGE_INFO \
	"CREATE TABLE IF NOT EXISTS package_info (\n" \
	"  package TEXT PRIMARY KEY NOT NULL,\n" \
	"  package_type TEXT DEFAULT 'tpk',\n" \
	"  package_version TEXT,\n" \
	"  package_api_version TEXT,\n" \
	"  package_tep_name TEXT,\n" \
	"  package_zip_mount_file TEXT,\n" \
	"  install_location TEXT NOT NULL,\n" \
	"  package_size TEXT,\n" \
	"  package_removable TEXT NOT NULL DEFAULT 'true',\n" \
	"  package_preload TEXT NOT NULL DEFAULT 'false',\n" \
	"  package_readonly TEXT NOT NULL DEFAULT 'false',\n" \
	"  package_update TEXT NOT NULL DEFAULT 'false',\n" \
	"  package_appsetting TEXT NOT NULL DEFAULT 'false',\n" \
	"  package_nodisplay TEXT NOT NULL DEFAULT 'false',\n" \
	"  package_system TEXT NOT NULL DEFAULT 'false',\n" \
	"  author_name TEXT,\n" \
	"  author_email TEXT,\n" \
	"  author_href TEXT,\n" \
	"  installed_time TEXT,\n" \
	"  installed_storage TEXT,\n" \
	"  storeclient_id TEXT,\n" \
	"  mainapp_id TEXT,\n" \
	"  package_url TEXT,\n" \
	"  root_path TEXT,\n" \
	"  external_path TEXT,\n" \
	"  csc_path TEXT,\n" \
	"  package_support_mode TEXT,\n" \
	"  package_support_disable TEXT NOT NULL DEFAULT 'false',\n" \
	"  package_disable TEXT NOT NULL DEFAULT 'false',\n" \
	"  light_user_switch_mode TEXT NOT NULL DEFAULT 'default')"

#define QUERY_CREATE_TABLE_PACKAGE_LOCALIZED_INFO \
	"CREATE TABLE IF NOT EXISTS package_localized_info (\n" \
	"  package TEXT NOT NULL,\n" \
	"  package_locale TEXT NOT NULL DEFAULT 'No Locale',\n" \
	"  package_label TEXT,\n" \
	"  package_icon TEXT,\n" \
	"  package_description TEXT,\n" \
	"  package_license TEXT,\n" \
	"  package_author TEXT,\n" \
	"  PRIMARY KEY(package, package_locale),\n" \
	"  FOREIGN KEY(package)\n" \
	"  REFERENCES package_info(package) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_PRIVILEGE_INFO \
	"CREATE TABLE IF NOT EXISTS package_privilege_info (\n" \
	"  package TEXT NOT NULL,\n" \
	"  privilege TEXT NOT NULL,\n" \
	"  type TEXT NOT NULL,\n" \
	"  PRIMARY KEY(package, privilege, type)\n" \
	"  FOREIGN KEY(package)\n" \
	"  REFERENCES package_info(package) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APPDEFINED_PRIVILEGE_INFO \
	"CREATE TABLE IF NOT EXISTS package_appdefined_privilege_info (\n" \
	"  package TEXT NOT NULL,\n" \
	"  privilege TEXT NOT NULL,\n" \
	"  license TEXT,\n" \
	"  type TEXT NOT NULL,\n" \
	"  PRIMARY KEY(package, privilege, type)\n" \
	"  FOREIGN KEY(package)\n" \
	"  REFERENCES package_info(package) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_UPDATE_INFO \
	"CREATE TABLE IF NOT EXISTS package_update_info (\n" \
	"  package TEXT NOT NULL,\n" \
	"  update_version TEXT NOT NULL,\n" \
	"  update_type TEXT NOT NULL DEFAULT 'none',\n" \
	"  PRIMARY KEY(package)\n" \
	"  FOREIGN KEY(package)\n" \
	"  REFERENCES package_info(package) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APP_INFO \
	"CREATE TABLE IF NOT EXISTS package_app_info (\n" \
	"  app_id TEXT PRIMARY KEY NOT NULL,\n" \
	"  app_component TEXT NOT NULL,\n" \
	"  app_exec TEXT,\n" \
	"  app_nodisplay TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_type TEXT,\n" \
	"  app_onboot TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_multiple TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_autorestart TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_taskmanage TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_hwacceleration TEXT NOT NULL DEFAULT 'use-system-setting',\n" \
	"  app_screenreader TEXT NOT NULL DEFAULT 'use-system-setting',\n" \
	"  app_mainapp TEXT NOT NULL,\n" \
	"  app_recentimage TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_launchcondition TEXT,\n" \
	"  app_indicatordisplay TEXT NOT NULL DEFAULT 'true',\n" \
	"  app_portraitimg TEXT,\n" \
	"  app_landscapeimg TEXT,\n" \
	"  app_guestmodevisibility TEXT NOT NULL DEFAULT 'true',\n" \
	"  app_permissiontype TEXT NOT NULL DEFAULT 'normal',\n" \
	"  app_preload TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_submode TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_submode_mainid TEXT,\n" \
	"  app_installed_storage TEXT NOT NULL,\n" \
	"  app_process_pool TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_launch_mode TEXT NOT NULL DEFAULT 'caller',\n" \
	"  app_ui_gadget TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_support_mode TEXT,\n" \
	"  app_support_disable TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_disable TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_package_type TEXT DEFAULT 'tpk',\n" \
	"  app_package_system TEXT NOT NULL,\n" \
	"  app_removable TEXT NOT NULL DEFAULT 'false',\n" \
	"  app_package_installed_time TEXT,\n" \
	"  app_support_ambient TEXT NOT NULL DEFAULT 'false',\n" \
	"  component_type TEXT,\n" \
	"  package TEXT NOT NULL,\n" \
	"  app_tep_name TEXT,\n" \
	"  app_zip_mount_file TEXT,\n" \
	"  app_background_category INTEGER DEFAULT 0,\n" \
	"  app_root_path TEXT,\n" \
	"  app_api_version TEXT,\n" \
	"  app_effective_appid TEXT,\n" \
	"  app_splash_screen_display TEXT NOT NULL DEFAULT 'true',\n" \
	"  app_external_path TEXT,\n" \
	"  app_setup_appid TEXT,\n" \
	"  light_user_switch_mode TEXT NOT NULL DEFAULT 'default',\n" \
	"  FOREIGN KEY(package)\n" \
	"  REFERENCES package_info(package) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APP_LOCALIZED_INFO \
	"CREATE TABLE IF NOT EXISTS package_app_localized_info (\n" \
	"  app_id TEXT NOT NULL,\n" \
	"  app_locale TEXT NOT NULL DEFAULT 'No Locale',\n" \
	"  app_label TEXT,\n" \
	"  app_icon TEXT,\n" \
	"  PRIMARY KEY(app_id,app_locale)\n" \
	"  FOREIGN KEY(app_id)\n" \
	"  REFERENCES package_app_info(app_id) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APP_APP_CONTROL \
	"CREATE TABLE IF NOT EXISTS package_app_app_control (\n" \
	"  app_id TEXT NOT NULL,\n" \
	"  app_control TEXT NOT NULL,\n" \
	"  visibility TEXT NOT NULL DEFAULT 'local-only',\n" \
	"  app_control_id TEXT NOT NULL DEFAULT 'no-name-app-control',\n" \
	"  PRIMARY KEY(app_id,app_control)\n" \
	"  FOREIGN KEY(app_id)\n" \
	"  REFERENCES package_app_info(app_id) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APP_APP_CONTROL_PRIVILEGE \
	"CREATE TABLE IF NOT EXISTS package_app_app_control_privilege (\n" \
	"  app_id TEXT NOT NULL,\n" \
	"  app_control TEXT NOT NULL,\n" \
	"  privilege TEXT NOT NULL,\n" \
	"  FOREIGN KEY(app_id,app_control)\n" \
	"  REFERENCES package_app_app_control(app_id,app_control) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APP_APP_CATEGORY \
	"CREATE TABLE IF NOT EXISTS package_app_app_category (\n" \
	"  app_id TEXT NOT NULL,\n" \
	"  category TEXT NOT NULL,\n" \
	"  PRIMARY KEY(app_id,category)\n" \
	"  FOREIGN KEY(app_id)\n" \
	"  REFERENCES package_app_info(app_id) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APP_APP_METADATA \
	"CREATE TABLE IF NOT EXISTS package_app_app_metadata (\n" \
	"  app_id TEXT NOT NULL,\n" \
	"  md_key TEXT NOT NULL,\n" \
	"  md_value TEXT,\n" \
	"  PRIMARY KEY(app_id, md_key, md_value)\n" \
	"  FOREIGN KEY(app_id)\n" \
	"  REFERENCES package_app_info(app_id) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APP_DATA_CONTROL \
	"CREATE TABLE IF NOT EXISTS package_app_data_control (\n" \
	"  app_id TEXT NOT NULL,\n" \
	"  providerid TEXT NOT NULL,\n" \
	"  access TEXT NOT NULL,\n" \
	"  type TEXT NOT NULL,\n" \
	"  trusted TEXT NOT NULL,\n" \
	"  PRIMARY KEY(providerid, type)\n" \
	"  FOREIGN KEY(app_id)\n" \
	"  REFERENCES package_app_info(app_id) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APP_DATA_CONTROL_PRIVILEGE \
	"CREATE TABLE IF NOT EXISTS package_app_data_control_privilege (\n" \
	"  providerid TEXT,\n" \
	"  privilege TEXT NOT NULL,\n" \
	"  type TEXT NOT NULL,\n" \
	"  PRIMARY KEY(providerid, privilege, type)\n" \
	"  FOREIGN KEY(providerid, type)\n" \
	"  REFERENCES package_app_data_control(providerid, type) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APP_INFO_FOR_UID \
	"CREATE TABLE IF NOT EXISTS package_app_info_for_uid (\n" \
	"  app_id TEXT NOT NULL,\n" \
	"  uid INTEGER NOT NULL,\n" \
	"  is_disabled TEXT NOT NULL DEFAULT 'false',\n" \
	"  is_splash_screen_enabled TEXT NOT NULL,\n" \
	"  PRIMARY KEY(app_id, uid)\n" \
	"  FOREIGN KEY(app_id)\n" \
	"  REFERENCES package_app_info(app_id) ON DELETE CASCADE)"

#define QUERY_CREATE_TRIGGER_UPDATE_PACKAGE_APP_INFO_FOR_UID \
	"CREATE TRIGGER IF NOT EXISTS update_package_appinfo_for_uid\n"\
	"AFTER INSERT ON package_app_info_for_uid\n" \
	"BEGIN\n" \
	"  DELETE FROM package_app_info_for_uid\n"\
        "    WHERE is_splash_screen_enabled=\n" \
	"    (SELECT package_app_info.app_splash_screen_display FROM\n" \
	"       package_app_info, package_app_info_for_uid\n" \
        "     WHERE package_app_info.app_id=NEW.app_id) AND is_disabled='false';\n" \
	"END"

#define QUERY_CREATE_TABLE_PACKAGE_APP_SPLASH_SCREEN \
	"CREATE TABLE IF NOT EXISTS package_app_splash_screen (\n" \
	"  app_id TEXT NOT NULL,\n" \
	"  src TEXT NOT NULL,\n" \
	"  type TEXT NOT NULL,\n" \
	"  orientation TEXT NOT NULL,\n" \
	"  indicatordisplay TEXT,\n" \
	"  operation TEXT NOT NULL,\n" \
	"  color_depth TEXT NOT NULL DEFAULT '24',\n" \
	"  PRIMARY KEY(app_id, orientation, operation)\n" \
	"  FOREIGN KEY(app_id)\n" \
	"  REFERENCES package_app_info(app_id) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_APP_RES_CONTROL \
  "CREATE TABLE IF NOT EXISTS package_app_res_control (\n" \
	"  app_id TEXT NOT NULL,\n" \
	"  res_type TEXT NOT NULL,\n" \
	"  min_res_version TEXT,\n" \
	"  max_res_version TEXT,\n" \
	"  auto_close TEXT,\n" \
	"  PRIMARY KEY(app_id, res_type)\n" \
	"  FOREIGN KEY(app_id)\n" \
	"  REFERENCES package_app_info(app_id) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_DEPENDENCY_INFO \
	"CREATE TABLE IF NOT EXISTS package_dependency_info (\n" \
	"  package TEXT NOT NULL,\n" \
	"  depends_on TEXT NOT NULL,\n" \
	"  type TEXT NOT NULL,\n" \
	"  required_version TEXT,\n" \
	"  PRIMARY KEY(package, depends_on),\n" \
	"  FOREIGN KEY(package)\n" \
	"  REFERENCES package_info(package) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_PLUGIN_INFO \
	"CREATE TABLE IF NOT EXISTS package_plugin_info (\n" \
	"  pkgid TEXT NOT NULL,\n" \
	"  appid TEXT,\n" \
	"  plugin_type TEXT NOT NULL,\n" \
	"  plugin_name TEXT NOT NULL)"

#define QUERY_CREATE_TABLE_PACKAGE_RES_INFO \
  "CREATE TABLE IF NOT EXISTS package_res_info (\n" \
	"  package TEXT NOT NULL,\n" \
	"  res_type TEXT NOT NULL,\n" \
	"  res_version TEXT NOT NULL,\n" \
	"  lib TEXT NOT NULL DEFAULT 'false',\n" \
	"  PRIMARY KEY(res_type, res_version)\n" \
	"  FOREIGN KEY(package)\n" \
	"  REFERENCES package_info(package) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_RES_ALLOWED_PACKAGE \
  "CREATE TABLE IF NOT EXISTS package_res_allowed_package (\n" \
	"  package TEXT NOT NULL,\n" \
	"  allowed_package TEXT NOT NULL,\n" \
	"  required_privilege TEXT,\n" \
	"  PRIMARY KEY(package, allowed_package, required_privilege)\n" \
	"  FOREIGN KEY(package)\n" \
	"  REFERENCES package_info(package) ON DELETE CASCADE)"

#define QUERY_CREATE_TABLE_PACKAGE_METADATA \
	"CREATE TABLE IF NOT EXISTS package_metadata (\n" \
	"  package TEXT NOT NULL,\n" \
	"  md_key TEXT NOT NULL,\n" \
	"  md_value TEXT,\n" \
	"  PRIMARY KEY(package, md_key, md_value)\n" \
	"  FOREIGN KEY(package)\n" \
	"  REFERENCES package_info(package) ON DELETE CASCADE)"

/* FIXME: duplicated at pkgmgrinfo_db.c */
#define QUERY_CREATE_TABLE_PACKAGE_CERT_INDEX_INFO \
	"CREATE TABLE IF NOT EXISTS package_cert_index_info (\n" \
	"  cert_info TEXT UNIQUE,\n" \
	"  cert_id INTEGER PRIMARY KEY,\n" \
	"  cert_ref_count INTEGER NOT NULL)"

#define QUERY_CREATE_TABLE_PACKAGE_CERT_INFO \
	"CREATE TABLE IF NOT EXISTS package_cert_info (\n" \
	"  package TEXT PRIMARY KEY,\n" \
	"  package_count INTEGER,\n" \
	"  author_root_cert INTEGER,\n" \
	"  author_im_cert INTEGER,\n" \
	"  author_signer_cert INTEGER,\n" \
	"  dist_root_cert INTEGER,\n" \
	"  dist_im_cert INTEGER,\n" \
	"  dist_signer_cert INTEGER,\n" \
	"  dist2_root_cert INTEGER,\n" \
	"  dist2_im_cert INTEGER,\n" \
	"  dist2_signer_cert INTEGER)"

#define QUERY_CREATE_TRIGGER_UPDATE_CERT_INFO \
	"CREATE TRIGGER IF NOT EXISTS update_cert_info\n" \
	"AFTER UPDATE ON package_cert_info\n" \
	"WHEN (NEW.package_count = 0)\n" \
	"BEGIN\n" \
	"  DELETE FROM package_cert_info WHERE package=OLD.package;\n" \
	"END"

#define QUERY_CREATE_TRIGGER_UPDATE_CERT_INFO2 \
	"CREATE TRIGGER IF NOT EXISTS update_cert_info2\n" \
	"AFTER UPDATE ON package_cert_info\n" \
	"WHEN (NEW.package_count = OLD.package_count + 1)\n" \
	"BEGIN\n" \
	"  UPDATE package_cert_index_info SET\n" \
	"    cert_ref_count = cert_ref_count - 1\n" \
	"  WHERE cert_id = OLD.author_root_cert\n" \
	"    OR cert_id = OLD.author_im_cert\n" \
	"    OR cert_id = OLD.author_signer_cert\n" \
	"    OR cert_id = OLD.dist_root_cert\n" \
	"    OR cert_id = OLD.dist_im_cert\n" \
	"    OR cert_id = OLD.dist_signer_cert\n" \
	"    OR cert_id = OLD.dist2_root_cert\n" \
	"    OR cert_id = OLD.dist2_im_cert\n" \
	"    OR cert_id = OLD.dist2_signer_cert;\n" \
	"END"

#define QUERY_CREATE_TRIGGER_DELETE_CERT_INFO \
	"CREATE TRIGGER IF NOT EXISTS delete_cert_info\n" \
	"AFTER DELETE ON package_cert_info\n" \
	"BEGIN\n" \
	"  UPDATE package_cert_index_info SET\n" \
	"    cert_ref_count = cert_ref_count - 1\n" \
	"  WHERE cert_id = OLD.author_root_cert\n" \
	"    OR cert_id = OLD.author_im_cert\n" \
	"    OR cert_id = OLD.author_signer_cert\n" \
	"    OR cert_id = OLD.dist_root_cert\n" \
	"    OR cert_id = OLD.dist_im_cert\n" \
	"    OR cert_id = OLD.dist_signer_cert\n" \
	"    OR cert_id = OLD.dist2_root_cert\n" \
	"    OR cert_id = OLD.dist2_im_cert\n" \
	"    OR cert_id = OLD.dist2_signer_cert;\n" \
	"END"

#define QUERY_CREATE_TRIGGER_UPDATE_CERT_INDEX_INFO \
	"CREATE TRIGGER IF NOT EXISTS update_cert_index_info\n" \
	"AFTER UPDATE ON package_cert_index_info\n" \
	"WHEN ((SELECT cert_ref_count FROM package_cert_index_info\n" \
	"       WHERE cert_id = OLD.cert_id) = 0)\n"\
	"BEGIN\n" \
	"  DELETE FROM package_cert_index_info WHERE cert_id = OLD.cert_id;\n" \
	"END"

const char *PARSER_TABLES[] = {
	"package_info",
	"package_localized_info",
	"package_privilege_info",
	"package_appdefined_privilege_info",
	"package_update_info",
	"package_app_info",
	"package_app_localized_info",
	"package_app_app_control",
	"package_app_app_control_privilege",
	"package_app_app_category",
	"package_app_app_metadata",
	"package_app_data_control",
	"package_app_data_control_privilege",
	"package_app_info_for_uid",
	"update_package_appinfo_for_uid",
	"package_app_splash_screen",
	"package_dependency_info",
	"package_plugin_info",
	"package_app_res_control",
	"package_res_info",
	"package_res_allowed_package",
	"package_metadata",
	NULL,
};

const char *CERT_TABLES[] = {
	"package_cert_info",
	"package_cert_index_info",
	"update_cert_info",
	"update_cert_info2",
	"delete_cert_info",
	"update_cert_index_info",
	NULL,
};

const char *PARSER_INIT_QUERIES[] = {
	QUERY_CREATE_TABLE_PACKAGE_INFO,
	QUERY_CREATE_TABLE_PACKAGE_LOCALIZED_INFO,
	QUERY_CREATE_TABLE_PACKAGE_PRIVILEGE_INFO,
	QUERY_CREATE_TABLE_PACKAGE_APPDEFINED_PRIVILEGE_INFO,
	QUERY_CREATE_TABLE_PACKAGE_UPDATE_INFO,
	QUERY_CREATE_TABLE_PACKAGE_APP_INFO,
	QUERY_CREATE_TABLE_PACKAGE_APP_LOCALIZED_INFO,
	QUERY_CREATE_TABLE_PACKAGE_APP_APP_CONTROL,
	QUERY_CREATE_TABLE_PACKAGE_APP_APP_CONTROL_PRIVILEGE,
	QUERY_CREATE_TABLE_PACKAGE_APP_APP_CATEGORY,
	QUERY_CREATE_TABLE_PACKAGE_APP_APP_METADATA,
	QUERY_CREATE_TABLE_PACKAGE_APP_DATA_CONTROL,
	QUERY_CREATE_TABLE_PACKAGE_APP_DATA_CONTROL_PRIVILEGE,
	QUERY_CREATE_TABLE_PACKAGE_APP_INFO_FOR_UID,
	QUERY_CREATE_TRIGGER_UPDATE_PACKAGE_APP_INFO_FOR_UID,
	QUERY_CREATE_TABLE_PACKAGE_APP_SPLASH_SCREEN,
	QUERY_CREATE_TABLE_PACKAGE_DEPENDENCY_INFO,
	QUERY_CREATE_TABLE_PACKAGE_PLUGIN_INFO,
	QUERY_CREATE_TABLE_PACKAGE_APP_RES_CONTROL,
	QUERY_CREATE_TABLE_PACKAGE_RES_INFO,
	QUERY_CREATE_TABLE_PACKAGE_RES_ALLOWED_PACKAGE,
	QUERY_CREATE_TABLE_PACKAGE_METADATA,
	NULL,
};

const char *CERT_INIT_QUERIES[] = {
	QUERY_CREATE_TABLE_PACKAGE_CERT_INFO,
	QUERY_CREATE_TABLE_PACKAGE_CERT_INDEX_INFO,
	QUERY_CREATE_TRIGGER_UPDATE_CERT_INFO,
	QUERY_CREATE_TRIGGER_UPDATE_CERT_INFO2,
	QUERY_CREATE_TRIGGER_DELETE_CERT_INFO,
	QUERY_CREATE_TRIGGER_UPDATE_CERT_INDEX_INFO,
	NULL
};

#endif  /* __PKGMGR_PARSER_DB_QUERIES_H__ */
