/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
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

#include <ctype.h>
#include <dlfcn.h>
#include <glib.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include <memory>
#include <vector>

#include "pkgmgr-info.h"
#include "pkgmgr_info_handle.hh"
#include "pkgmgr_info_handle_writer.hh"
#include "pkgmgr_parser.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_private.h"

namespace {

const char* GetCString(int idx,
                       const tizen_base::Database::Result::Record& rec) {
  return rec.GetCString(idx);
}

int GetSplashScreens(const tizen_base::Database& db, const char* appid,
                     pkgmgr_common::AppInfoHandleWriter& writer) {
  auto q = std::move(tizen_base::Database::Sql(
                         "SELECT src, type, orientation, indicatordisplay, "
                         "operation, color_depth "
                         "FROM package_app_splash_screen WHERE app_id=?")
                         .Bind(appid));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto& list_writer = writer.GetSplashscreensListWriter();
  for (const auto& rec : r) {
    list_writer.AddItem()
        .WriteSrc(GetCString(0, rec))
        .WriteType(GetCString(1, rec))
        .WriteOrientation(GetCString(2, rec))
        .WriteIndicatordisplay(GetCString(3, rec))
        .WriteOperation(GetCString(4, rec))
        .WriteColorDepth(GetCString(5, rec));
  }

  return PMINFO_R_OK;
}

void GetAppControlPrivileges(const tizen_base::Database& db, const char* app_id,
                             const char* app_control,
                             pkgmgr_common::ListWriter<char*>& writer) {
  auto q = std::move(
      tizen_base::Database::Sql("SELECT privilege "
                                "FROM package_app_app_control_privilege "
                                "WHERE app_id=? AND app_control=?")
          .Bind(app_id)
          .Bind(app_control));

  auto r = db.Exec(q);
  if (!r) _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));

  for (const auto& rec : r) {
    const char* val = GetCString(0, rec);
    if (val) writer.Write(val);
  }
}

int GetMetadata(const tizen_base::Database& db, const char* appid,
                pkgmgr_common::AppInfoHandleWriter& writer) {
  auto q = std::move(
      tizen_base::Database::Sql("SELECT md_key, md_value "
                                "FROM package_app_app_metadata WHERE app_id=?")
          .Bind(appid));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto& list_writer = writer.GetMetadataListWriter();
  for (const auto& rec : r) {
    list_writer.AddItem()
        .WriteKey(GetCString(0, rec))
        .WriteValue(GetCString(1, rec));
  }

  return PMINFO_R_OK;
}

void ParseAppControl(const tizen_base::Database& db,
                     pkgmgr_common::AppInfoHandleWriter& writer,
                     const char* appcontrol_str, const char* visibility,
                     const char* id, const char* appid) {
  char* dup;
  char* token;
  char* ptr = nullptr;

  if (appcontrol_str == nullptr) return;

  dup = strdup(appcontrol_str);
  if (dup == nullptr) {
    _LOGE("out of memory");
    return;
  }

  auto& app_control_list_writer = writer.GetAppcontrolListWriter();
  do {
    auto& app_control_writer = app_control_list_writer.AddItem();
    token = strtok_r(dup, "|", &ptr);
    if (token && strcmp(token, "NULL"))
      app_control_writer.WriteOperation(token);
    token = strtok_r(nullptr, "|", &ptr);
    if (token && strcmp(token, "NULL")) app_control_writer.WriteUri(token);
    token = strtok_r(nullptr, "|", &ptr);
    if (token && strcmp(token, "NULL")) app_control_writer.WriteMime(token);
    app_control_writer.WriteVisibility(visibility);
    app_control_writer.WriteId(id);
    GetAppControlPrivileges(db, appid, appcontrol_str,
                            app_control_writer.GetPrivilegeListWriter());
  } while ((token = strtok_r(nullptr, ";", &ptr)));

  free(dup);
}

int GetAppControl(const tizen_base::Database& db, const char* appid,
                  pkgmgr_common::AppInfoHandleWriter& writer) {
  auto q = std::move(tizen_base::Database::Sql(
                         "SELECT app_control, visibility, app_control_id "
                         "FROM package_app_app_control WHERE app_id=?")
                         .Bind(appid));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  for (const auto& rec : r) {
    ParseAppControl(db, writer, GetCString(0, rec), GetCString(1, rec),
                    GetCString(2, rec), appid);
  }

  return PMINFO_R_OK;
}

int GetCategory(const tizen_base::Database& db, const char* appid,
                pkgmgr_common::AppInfoHandleWriter& writer) {
  auto q = std::move(
      tizen_base::Database::Sql("SELECT category "
                                "FROM package_app_app_category WHERE app_id=?")
          .Bind(appid));
  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto& list_writer = writer.GetCategoryListWriter();
  for (const auto& rec : r) {
    const char* val = GetCString(0, rec);
    if (val) list_writer.Write(val);
  }

  return PMINFO_R_OK;
}

int GetResControl(const tizen_base::Database& db, const char* appid,
                  pkgmgr_common::AppInfoHandleWriter& writer) {
  auto q = std::move(
      tizen_base::Database::Sql(
          "SELECT res_type, min_res_version, max_res_version, auto_close "
          "FROM package_app_res_control WHERE app_id=? "
          "ORDER BY rowid ASC")
          .Bind(appid));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto& list_writer = writer.GetResControlListWriter();
  for (const auto& rec : r) {
    list_writer.AddItem()
        .WriteResType(GetCString(0, rec))
        .WriteMinResVersion(GetCString(1, rec))
        .WriteMaxResVersion(GetCString(2, rec))
        .WriteAutoClose(GetCString(3, rec));
  }

  return PMINFO_R_OK;
}

void __get_background_category(const char* value,
                               pkgmgr_common::AppInfoHandleWriter& writer) {
  int convert_value = 0;

  if (!value || strlen(value) == 0) return;

  convert_value = atoi(value);
  if (convert_value < 0) return;

  auto& list_writer = writer.GetBackgroundCategoryListWriter();
  if (convert_value & APP_BG_CATEGORY_USER_DISABLE_TRUE_VAL)
    list_writer.Write(APP_BG_CATEGORY_USER_DISABLE_TRUE_STR);
  else
    list_writer.Write(APP_BG_CATEGORY_USER_DISABLE_FALSE_STR);

  if (convert_value & APP_BG_CATEGORY_MEDIA_VAL)
    list_writer.Write(APP_BG_CATEGORY_MEDIA_STR);

  if (convert_value & APP_BG_CATEGORY_DOWNLOAD_VAL)
    list_writer.Write(APP_BG_CATEGORY_DOWNLOAD_STR);

  if (convert_value & APP_BG_CATEGORY_BGNETWORK_VAL)
    list_writer.Write(APP_BG_CATEGORY_BGNETWORK_STR);

  if (convert_value & APP_BG_CATEGORY_LOCATION_VAL)
    list_writer.Write(APP_BG_CATEGORY_LOCATION_STR);

  if (convert_value & APP_BG_CATEGORY_SENSOR_VAL)
    list_writer.Write(APP_BG_CATEGORY_SENSOR_STR);

  if (convert_value & APP_BG_CATEGORY_IOTCOMM_VAL)
    list_writer.Write(APP_BG_CATEGORY_IOTCOMM_STR);

  if (convert_value & APP_BG_CATEGORY_SYSTEM_VAL)
    list_writer.Write(APP_BG_CATEGORY_SYSTEM);
}

constexpr const char join_localized_info[] =
    " LEFT OUTER JOIN package_app_localized_info"
    " ON ai.app_id=package_app_localized_info.app_id"
    " AND package_app_localized_info.app_locale=?";
constexpr const char join_category[] =
    " LEFT OUTER JOIN package_app_app_category"
    " ON ai.app_id=package_app_app_category.app_id";
constexpr const char join_app_control[] =
    " LEFT OUTER JOIN package_app_app_control"
    " ON ai.app_id=package_app_app_control.app_id";
constexpr const char join_metadata[] =
    " LEFT OUTER JOIN package_app_app_metadata"
    " ON ai.app_id=package_app_app_metadata.app_id ";
constexpr const char join_privilege[] =
    " LEFT OUTER JOIN package_privilege_info"
    " ON ai.package=package_privilege_info.package ";

void GetFilteredQuery(pkgmgrinfo_filter_x* filter, const char* locale,
                      uid_t uid, std::string& query,
                      std::list<std::string>& bind_params) {
  int joined = 0;
  char* condition = nullptr;

  if (!filter) return;

  if (filter->cache_flag) {
    joined = E_PMINFO_APPINFO_JOIN_LOCALIZED_INFO |
             E_PMINFO_APPINFO_JOIN_CATEGORY |
             E_PMINFO_APPINFO_JOIN_APP_CONTROL |
             E_PMINFO_APPINFO_JOIN_METADATA | E_PMINFO_APPINFO_JOIN_PRIVILEGE;
  }

  std::string buf = " WHERE 1=1";
  GList* tmp_params = nullptr;
  for (GSList* list = filter->list; list; list = list->next) {
    joined |= __get_filter_condition(list->data, uid, &condition, &tmp_params);
    if (condition == nullptr) continue;

    buf += " AND ";
    buf += condition;
    free(condition);
    condition = nullptr;
  }

  if (filter->list_metadata) buf += " AND (";
  for (GSList* list = filter->list_metadata; list; list = list->next) {
    joined |=
        __get_metadata_filter_condition(list->data, &condition, &tmp_params);
    if (condition == nullptr) continue;
    buf += condition;
    free(condition);
    condition = nullptr;
    buf += " OR ";
  }

  if (filter->list_metadata) buf += "1=0)";

  std::string tmp_query;
  if (joined & E_PMINFO_APPINFO_JOIN_LOCALIZED_INFO) {
    tmp_query += join_localized_info;
    bind_params.push_back(locale);
  }

  if (joined & E_PMINFO_APPINFO_JOIN_CATEGORY) tmp_query += join_category;
  if (joined & E_PMINFO_APPINFO_JOIN_APP_CONTROL) tmp_query += join_app_control;
  if (joined & E_PMINFO_APPINFO_JOIN_METADATA) tmp_query += join_metadata;
  if (joined & E_PMINFO_APPINFO_JOIN_PRIVILEGE) tmp_query += join_privilege;

  for (GList* l = tmp_params; l != nullptr; l = l->next)
    bind_params.push_back(reinterpret_cast<char*>(l->data));

  query = tmp_query + buf;
  g_list_free_full(tmp_params, free);
}

bool __check_app_storage_status(pkgmgrinfo_filter_x* tmp_filter) {
  GSList* tmp_list = nullptr;
  pkgmgrinfo_node_x* tmp_node = nullptr;
  int property = -1;

  if (tmp_filter == nullptr) return true;

  if (tmp_filter->cache_flag) return false;

  property = _pminfo_appinfo_convert_to_prop_bool(
      PMINFO_APPINFO_PROP_APP_CHECK_STORAGE);
  for (tmp_list = tmp_filter->list; tmp_list != nullptr;
       tmp_list = g_slist_next(tmp_list)) {
    tmp_node = (pkgmgrinfo_node_x*)tmp_list->data;
    if (property == tmp_node->prop) {
      if (strcmp(tmp_node->value, "true") == 0)
        return true;
      else
        return false;
    }
  }

  return true;
}

enum class PackageDisableFilterStatus { None, True, False };

PackageDisableFilterStatus GetPackageDisableFilterStatus(
    const pkgmgrinfo_filter_x* filter) {
  GSList* tmp_list = nullptr;
  pkgmgrinfo_node_x* tmp_node = nullptr;
  int property = -1;

  property =
      _pminfo_appinfo_convert_to_prop_bool(PMINFO_APPINFO_PROP_PKG_DISABLE);
  for (tmp_list = filter->list; tmp_list != nullptr;
       tmp_list = g_slist_next(tmp_list)) {
    tmp_node = reinterpret_cast<pkgmgrinfo_node_x*>(tmp_list->data);
    if (property != tmp_node->prop) continue;

    return strcasecmp(tmp_node->value, "true") == 0
               ? PackageDisableFilterStatus::True
               : PackageDisableFilterStatus::False;
  }

  return PackageDisableFilterStatus::None;
}

bool CheckPkgDisableFilter(PackageDisableFilterStatus expected,
                           const char* package_disable, const char* package,
                           const char* appid) {
  if (!package_disable) return true;

  PackageDisableFilterStatus result = strcasecmp(package_disable, "true") == 0
                                          ? PackageDisableFilterStatus::True
                                          : PackageDisableFilterStatus::False;

  if (expected == result) return true;

  if (result == PackageDisableFilterStatus::True)
    LOGW("The package [%s] to which the application [%s] belongs is disabled",
         package, appid);

  return false;
}

bool CheckAppDisableFilter(const pkgmgrinfo_filter_x* filter, const char* appid,
                           const char* is_disabled) {
  GSList* tmp_list = nullptr;
  pkgmgrinfo_node_x* tmp_node = nullptr;
  int property = -1;

  property =
      _pminfo_appinfo_convert_to_prop_bool(PMINFO_APPINFO_PROP_APP_DISABLE);
  for (tmp_list = filter->list; tmp_list != nullptr;
       tmp_list = g_slist_next(tmp_list)) {
    tmp_node = reinterpret_cast<pkgmgrinfo_node_x*>(tmp_list->data);
    if (property != tmp_node->prop) continue;

    if (strcasecmp(tmp_node->value, is_disabled) == 0) return true;

    if (strcasecmp(is_disabled, "true") == 0)
      LOGW("The application [%s] is disabled", appid);

    return false;
  }
  return true;
}

int DoGetAppInfo(
    const tizen_base::Database& db, uid_t db_uid, uid_t uid, const char* locale,
    pkgmgrinfo_filter_x* filter, int flag,
    std::vector<pkgmgr_common::AppInfoHandle>& appinfo_list,
    const std::map<std::string,
                   pkgmgr_common::shared_memory::HandleMappingData>* pkg_map) {
  static const char query_raw[] =
      "SELECT DISTINCT ai.app_id, ai.app_installed_storage, "
      "ai.app_external_path";
  static const char query_app_disable[] =
      ", "
      "CASE "
      "WHEN ai.app_disable='true' COLLATE NOCASE OR "
      "ui.is_disabled='true' COLLATE NOCASE "
      "THEN 'true' "
      "ELSE 'false' "
      "END AS app_disable";
  static const char query_basic[] =
      ", ai.app_component, ai.app_exec, "
      "ai.app_nodisplay, ai.app_type, ai.app_onboot, "
      "ai.app_multiple, ai.app_autorestart, ai.app_taskmanage, "
      "ai.app_hwacceleration, ai.app_screenreader, "
      "ai.app_mainapp, ai.app_recentimage, ai.app_launchcondition, "
      "ai.app_indicatordisplay, ai.app_portraitimg, "
      "ai.app_landscapeimg, ai.app_guestmodevisibility, "
      "ai.app_permissiontype, ai.app_preload, ai.app_submode, "
      "ai.app_submode_mainid, ai.app_launch_mode, ai.app_ui_gadget, "
      "ai.app_support_disable, ai.app_process_pool, "
      "ai.app_background_category, ai.app_package_type, "
      "ai.app_root_path, ai.app_api_version, ai.app_effective_appid, "
      "ai.app_splash_screen_display, ai.app_tep_name, "
      "ai.app_zip_mount_file, ai.component_type, ai.package, "
      "ai.app_package_system, ai.app_removable, "
      "ai.app_package_installed_time, ai.app_support_mode, "
      "ai.app_support_ambient, ai.app_setup_appid, ai.light_user_switch_mode";
  static const char query_uid_info[] =
      ", ui.is_disabled, ui.is_splash_screen_enabled";
  static const char query_label[] =
      ", COALESCE("
      "(SELECT app_label FROM package_app_localized_info WHERE "
      "ai.app_id=app_id AND app_locale=?), "
      "(SELECT app_label FROM package_app_localized_info WHERE "
      "ai.app_id=app_id AND app_locale='No Locale'))";
  static const char query_icon[] =
      ", COALESCE("
      "(SELECT app_icon FROM package_app_localized_info WHERE ai.app_id=app_id "
      "AND app_locale=?), "
      "(SELECT app_icon FROM package_app_localized_info WHERE ai.app_id=app_id "
      "AND app_locale='No Locale'))";
  static const char query_package_disable[] =
      ", (SELECT package_disable FROM package_info WHERE ai.package=package)";
  static const char query_from_clause[] = " FROM package_app_info as ai";
  static const char query_uid_info_clause[] =
      " LEFT OUTER JOIN package_app_info_for_uid AS ui "
      "ON (ai.app_id=ui.app_id AND ui.uid=?)";
  const char* tmp_record = nullptr;
  std::list<std::string> bind_params;
  bool is_check_storage = true;
  const uid_t global_user_uid = GLOBAL_USER;
  std::string query = query_raw;
  auto pkg_disable_filter_status = GetPackageDisableFilterStatus(filter);

  query += query_app_disable;

  if (flag & PMINFO_APPINFO_GET_BASICINFO) {
    query += query_basic;
    query += query_uid_info;
  }

  if (flag & PMINFO_APPINFO_GET_LABEL) {
    query += query_label;
    bind_params.push_back(locale);
  }

  if (flag & PMINFO_APPINFO_GET_ICON) {
    query += query_icon;
    bind_params.push_back(locale);
  }

  query += query_package_disable;

  bind_params.push_back(std::to_string(uid));
  is_check_storage = __check_app_storage_status(filter);

  std::string constraint;
  GetFilteredQuery(filter, locale, uid, constraint, bind_params);

  query += query_from_clause;
  query += query_uid_info_clause;

  if (!constraint.empty()) query += constraint;

  auto q = tizen_base::Database::Sql(query);
  for (auto& i : bind_params) q.Bind(std::move(i));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  for (const auto& rec : r) {
    pkgmgr_common::AppInfoHandleWriter writer;
    writer.WriteLocale(locale);

    int idx = 0;
    const char* appid = nullptr;
    const char* package = nullptr;
    const char* installed_storage = nullptr;
    const char* external_path = nullptr;
    const char* is_disabled = nullptr;
    const char* splash_screen_display = nullptr;

    writer.WriteAppId(appid = GetCString(idx++, rec));
    writer.WriteInstalledStorage(installed_storage = GetCString(idx++, rec));
    writer.WriteExternalPath(external_path = GetCString(idx++, rec));
    is_disabled = GetCString(idx++, rec);
    if (flag & PMINFO_APPINFO_GET_BASICINFO) {
      writer.WriteIsDisabled(is_disabled);
      writer.WriteComponent(GetCString(idx++, rec));
      writer.WriteExec(GetCString(idx++, rec));
      writer.WriteNodisplay(GetCString(idx++, rec));
      writer.WriteType(GetCString(idx++, rec));
      writer.WriteOnboot(GetCString(idx++, rec));
      writer.WriteMultiple(GetCString(idx++, rec));
      writer.WriteAutoRestart(GetCString(idx++, rec));
      writer.WriteTaskManage(GetCString(idx++, rec));
      writer.WriteHwAcceleration(GetCString(idx++, rec));
      writer.WriteScreenReader(GetCString(idx++, rec));
      writer.WriteMainApp(GetCString(idx++, rec));
      writer.WriteRecentimage(GetCString(idx++, rec));
      writer.WriteLaunchCondition(GetCString(idx++, rec));
      writer.WriteIndicatorDisplay(GetCString(idx++, rec));
      writer.WritePortraitImg(GetCString(idx++, rec));
      writer.WriteLandscapeImg(GetCString(idx++, rec));
      writer.WriteGuestModeVisibility(GetCString(idx++, rec));
      writer.WritePermissionType(GetCString(idx++, rec));
      writer.WritePreload(GetCString(idx++, rec));
      writer.WriteSubmode(GetCString(idx++, rec));
      writer.WriteSubmodeMainId(GetCString(idx++, rec));
      writer.WriteLaunchMode(GetCString(idx++, rec));
      writer.WriteUiGadget(GetCString(idx++, rec));
      writer.WriteSupportDisable(GetCString(idx++, rec));
      writer.WriteProcessPool(GetCString(idx++, rec));
      __get_background_category(GetCString(idx++, rec), writer);
      writer.WritePackageType(GetCString(idx++, rec));
      writer.WriteRootPath(GetCString(idx++, rec));
      writer.WriteApiVersion(GetCString(idx++, rec));
      writer.WriteEffectiveAppId(GetCString(idx++, rec));
      writer.WriteSplashScreenDisplay(splash_screen_display =
                                          GetCString(idx++, rec));
      writer.WriteTepName(GetCString(idx++, rec));
      writer.WriteZipMountFile(GetCString(idx++, rec));
      writer.WriteComponentType(GetCString(idx++, rec));
      package = GetCString(idx++, rec);
      writer.WritePackage(package);
      writer.WritePackageSystem(GetCString(idx++, rec));
      writer.WriteRemovable(GetCString(idx++, rec));
      writer.WritePackageInstalledTime(GetCString(idx++, rec));
      writer.WriteSupportMode(GetCString(idx++, rec));
      writer.WriteSupportAmbient(GetCString(idx++, rec));
      writer.WriteSetupAppId(GetCString(idx++, rec));
      writer.WriteLightUserSwitchMode(GetCString(idx++, rec));
      if (pkg_map) {
        auto pkg_iter = pkg_map->find(package);
        if (pkg_iter != pkg_map->end())
          writer.WritePkgMappingData(&pkg_iter->second);
      }
    }

    writer.WriteForAllUsers((db_uid != global_user_uid) ? "false" : "true");

    if (db_uid != global_user_uid) {
      idx = idx + 2;
    } else {
      tmp_record = GetCString(idx++, rec);
      if (tmp_record != nullptr) {
        if (is_disabled && strcasecmp(is_disabled, "false") == 0 &&
            strcasecmp(tmp_record, "false") == 0)
          writer.WriteIsDisabled(tmp_record);
      }
      tmp_record = GetCString(idx++, rec);
      if (tmp_record != nullptr) {
        if (splash_screen_display &&
            strcasecmp(splash_screen_display, "false") == 0 &&
            strcasecmp(tmp_record, "false") == 0)
          writer.WriteSplashScreenDisplay(tmp_record);
      }
    }

    if (flag & PMINFO_APPINFO_GET_LABEL) {
      auto& list_writer = writer.GetLabelListWriter();
      list_writer.AddItem().WriteText(GetCString(idx++, rec)).WriteLang(locale);
    }

    if (flag & PMINFO_APPINFO_GET_ICON) {
      auto& list_writer = writer.GetIconListWriter();
      list_writer.AddItem().WriteText(GetCString(idx++, rec)).WriteLang(locale);
    }
    tmp_record = GetCString(idx++, rec);
    if (tmp_record) {
      writer.WriteIsPackageDisabled(tmp_record);
      if (pkg_disable_filter_status != PackageDisableFilterStatus::None) {
        bool filter_passed = CheckPkgDisableFilter(pkg_disable_filter_status,
                                                   tmp_record, package, appid);

        if (!filter_passed) continue;
      }
    }

    if (flag & PMINFO_APPINFO_GET_CATEGORY) {
      if (GetCategory(db, appid, writer)) return PMINFO_R_ERROR;
    }

    if (flag & PMINFO_APPINFO_GET_APP_CONTROL) {
      if (GetAppControl(db, appid, writer)) return PMINFO_R_ERROR;
    }

    if (flag & PMINFO_APPINFO_GET_METADATA) {
      if (GetMetadata(db, appid, writer)) return PMINFO_R_ERROR;
    }

    if (flag & PMINFO_APPINFO_GET_SPLASH_SCREEN) {
      if (GetSplashScreens(db, appid, writer)) return PMINFO_R_ERROR;
    }

    if (flag & PMINFO_APPINFO_GET_RES_CONTROL) {
      if (GetResControl(db, appid, writer)) return PMINFO_R_ERROR;
    }

    if (is_check_storage &&
        __appinfo_check_installed_storage(installed_storage, external_path) !=
            PMINFO_R_OK) {
      continue;
    }

    if (is_disabled && !CheckAppDisableFilter(filter, appid, is_disabled))
      continue;

    appinfo_list.emplace_back(writer.ExtractAppInfo());
  }

  return PMINFO_R_OK;
}

}  // namespace

namespace pkgmgr_server {
namespace internal {

API bool CheckAppStorageStatus(pkgmgrinfo_filter_x* tmp_filter) {
  return ::__check_app_storage_status(tmp_filter);
}

API int GetAppInfo(
    const tizen_base::Database& db, pkgmgrinfo_appinfo_filter_h filter,
    uid_t db_uid, uid_t uid, const std::string& locale,
    std::vector<pkgmgr_common::AppInfoHandle>& appinfo_list,
    const std::map<std::string,
                   pkgmgr_common::shared_memory::HandleMappingData>* pkg_map) {
  if (!static_cast<bool>(db) || filter == nullptr) {
    LOGE("Invalid argument");
    return PMINFO_R_EINVAL;
  }

  return ::DoGetAppInfo(db, db_uid, uid, locale.c_str(),
                        static_cast<pkgmgrinfo_filter_x*>(filter),
                        PMINFO_APPINFO_GET_ALL, appinfo_list, pkg_map);
}

}  // namespace internal
}  // namespace pkgmgr_server