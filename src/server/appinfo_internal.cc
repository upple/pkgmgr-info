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

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <dlfcn.h>
#include <sqlite3.h>
#include <glib.h>

#include <memory>
#include <vector>

#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgr_parser.h"
#include "pkgmgrinfo_internal.h"

namespace {

char* GetCString(int idx, const tizen_base::Database::Result::Record& rec) {
  std::optional<std::string> str = rec.GetString(idx);
  if (!str)
    return nullptr;

  return strdup(str->c_str());
}

int GetSplashScreens(const tizen_base::Database& db,
    const char* appid, GList** splashscreens) {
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

  for (const auto& rec : r) {
    splashscreen_x* info = static_cast<splashscreen_x*>(
        calloc(1, sizeof(splashscreen_x)));
    if (info == nullptr) {
      LOGE("out of memory");
      return PMINFO_R_ERROR;
    }

    int idx = 0;
    info->src = GetCString(idx++, rec);
    info->type = GetCString(idx++, rec);
    info->orientation = GetCString(idx++, rec);
    info->indicatordisplay = GetCString(idx++, rec);
    info->operation = GetCString(idx++, rec);
    info->color_depth = GetCString(idx++, rec);
    *splashscreens = g_list_prepend(*splashscreens, info);
  }

  return PMINFO_R_OK;
}

int GetMetadata(const tizen_base::Database& db,
    const char* appid, GList** metadata) {
  auto q = std::move(tizen_base::Database::Sql(
      "SELECT md_key, md_value "
      "FROM package_app_app_metadata WHERE app_id=?")
      .Bind(appid));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  for (const auto& rec : r) {
    metadata_x* info = static_cast<metadata_x*>(
        calloc(1, sizeof(metadata_x)));
    if (info == nullptr) {
      LOGE("out of memory");
      return PMINFO_R_ERROR;
    }

    int idx = 0;
    info->key = GetCString(idx++, rec);
    info->value = GetCString(idx++, rec);
    *metadata = g_list_prepend(*metadata, info);
  }

  return PMINFO_R_OK;
}

GList* GetAppControlPrivileges(const tizen_base::Database& db,
    const char* app_id, const char* app_control) {
  auto q = std::move(tizen_base::Database::Sql(
      "SELECT privilege "
      "FROM package_app_app_control_privilege "
      "WHERE app_id=? AND app_control=?")
      .Bind(app_id)
      .Bind(app_control));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return nullptr;
  }

  GList* privileges = nullptr;
  for (const auto& rec : r) {
    char* val = GetCString(0, rec);
    if (val)
      privileges = g_list_prepend(privileges, (gpointer)val);
  }

  return privileges;
}

void ParseAppControl(const tizen_base::Database& db, GList** appcontrol,
    const char* appcontrol_str, const char* visibility,
    const char* id, const char* appid) {
  char* dup;
  char* token;
  char* ptr = nullptr;
  appcontrol_x* ac;

  if (appcontrol_str == nullptr)
    return;

  dup = strdup(appcontrol_str);
  if (dup == nullptr) {
    _LOGE("out of memory");
    return;
  }

  do {
    ac = static_cast<appcontrol_x*>(calloc(1, sizeof(appcontrol_x)));
    if (ac == nullptr) {
      _LOGE("out of memory");
      break;
    }
    token = strtok_r(dup, "|", &ptr);
    if (token && strcmp(token, "NULL"))
      ac->operation = strdup(token);
    token = strtok_r(nullptr, "|", &ptr);
    if (token && strcmp(token, "NULL"))
      ac->uri = strdup(token);
    token = strtok_r(nullptr, "|", &ptr);
    if (token && strcmp(token, "NULL"))
      ac->mime = strdup(token);
    ac->visibility = strdup(visibility);
    ac->id = strdup(id);
    ac->privileges = GetAppControlPrivileges(db, appid, appcontrol_str);
    *appcontrol = g_list_prepend(*appcontrol, ac);
  } while ((token = strtok_r(nullptr, ";", &ptr)));

  free(dup);
}

int GetAppControl(const tizen_base::Database& db,
    const char* appid, GList** appcontrol) {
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
    ParseAppControl(db, appcontrol, rec.GetString(0)->c_str(),
        rec.GetString(1)->c_str(), rec.GetString(2)->c_str(), appid);
  }

  return PMINFO_R_OK;
}

int GetCategory(const tizen_base::Database& db,
    const char* appid, GList** category) {
  auto q = std::move(tizen_base::Database::Sql(
      "SELECT category "
      "FROM package_app_app_category WHERE app_id=?")
      .Bind(appid));
  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  for (const auto& rec : r) {
    char* val = GetCString(0, rec);
    if (val)
      *category = g_list_prepend(*category, (gpointer)val);
  }

  return PMINFO_R_OK;
}

int GetResControl(const tizen_base::Database& db, const char* appid,
    GList** res_control) {
  auto q = std::move(tizen_base::Database::Sql(
      "SELECT res_type, min_res_version, max_res_version, auto_close "
      "FROM package_app_res_control WHERE app_id=? "
      "ORDER BY rowid ASC")
      .Bind(appid));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  for (const auto& rec : r) {
    res_control_x* info = static_cast<res_control_x*>(
        calloc(1, sizeof(res_control_x)));
    if (info == nullptr) {
      LOGE("out of memory");
      return PMINFO_R_ERROR;
    }

    int idx = 0;
    info->res_type = GetCString(idx++, rec);
    info->min_res_version = GetCString(idx++, rec);
    info->max_res_version = GetCString(idx++, rec);
    info->auto_close = GetCString(idx++, rec);
    *res_control = g_list_prepend(*res_control, info);
  }

  return PMINFO_R_OK;
}

GList* __get_background_category(const char* value) {
  GList* category_list = nullptr;
  int convert_value = 0;

  if (!value || strlen(value) == 0)
    return nullptr;

  convert_value = atoi(value);
  if (convert_value < 0)
    return nullptr;

  if (convert_value & APP_BG_CATEGORY_USER_DISABLE_TRUE_VAL)
    category_list = g_list_prepend(category_list,
        strdup(APP_BG_CATEGORY_USER_DISABLE_TRUE_STR));
  else
    category_list = g_list_prepend(category_list,
        strdup(APP_BG_CATEGORY_USER_DISABLE_FALSE_STR));

  if (convert_value & APP_BG_CATEGORY_MEDIA_VAL)
    category_list = g_list_prepend(category_list,
        strdup(APP_BG_CATEGORY_MEDIA_STR));

  if (convert_value & APP_BG_CATEGORY_DOWNLOAD_VAL)
    category_list = g_list_prepend(category_list,
        strdup(APP_BG_CATEGORY_DOWNLOAD_STR));

  if (convert_value & APP_BG_CATEGORY_BGNETWORK_VAL)
    category_list = g_list_prepend(category_list,
        strdup(APP_BG_CATEGORY_BGNETWORK_STR));

  if (convert_value & APP_BG_CATEGORY_LOCATION_VAL)
    category_list = g_list_prepend(category_list,
        strdup(APP_BG_CATEGORY_LOCATION_STR));

  if (convert_value & APP_BG_CATEGORY_SENSOR_VAL)
    category_list = g_list_prepend(category_list,
        strdup(APP_BG_CATEGORY_SENSOR_STR));

  if (convert_value & APP_BG_CATEGORY_IOTCOMM_VAL)
    category_list = g_list_prepend(category_list,
        strdup(APP_BG_CATEGORY_IOTCOMM_STR));

  if (convert_value & APP_BG_CATEGORY_SYSTEM_VAL)
    category_list = g_list_prepend(category_list,
        strdup(APP_BG_CATEGORY_SYSTEM));

  return category_list;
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
    uid_t uid, std::string& query, std::list<std::string>& bind_params) {
  int joined = 0;
  char* condition = nullptr;

  if (!filter)
    return;

  if (filter->cache_flag) {
    joined = E_PMINFO_APPINFO_JOIN_LOCALIZED_INFO |
      E_PMINFO_APPINFO_JOIN_CATEGORY |
      E_PMINFO_APPINFO_JOIN_APP_CONTROL |
      E_PMINFO_APPINFO_JOIN_METADATA |
      E_PMINFO_APPINFO_JOIN_PRIVILEGE;
  }

  std::string buf = " WHERE 1=1";
  GList* tmp_params = nullptr;
  for (GSList* list = filter->list; list; list = list->next) {
    joined |= __get_filter_condition(list->data,
        uid, &condition, &tmp_params);
    if (condition == nullptr)
      continue;

    buf += " AND ";
    buf += condition;
    free(condition);
    condition = nullptr;
  }

  if (filter->list_metadata)
    buf += " AND (";
  for (GSList* list = filter->list_metadata; list; list = list->next) {
    joined |= __get_metadata_filter_condition(list->data,
        &condition, &tmp_params);
    if (condition == nullptr)
      continue;
    buf += condition;
    free(condition);
    condition = nullptr;
    buf += " OR ";
  }

  if (filter->list_metadata)
    buf += "1=0)";

  std::string tmp_query;
  if (joined & E_PMINFO_APPINFO_JOIN_LOCALIZED_INFO) {
    tmp_query += join_localized_info;
    bind_params.push_back(locale);
  }

  if (joined & E_PMINFO_APPINFO_JOIN_CATEGORY)
    tmp_query += join_category;
  if (joined & E_PMINFO_APPINFO_JOIN_APP_CONTROL)
    tmp_query += join_app_control;
  if (joined & E_PMINFO_APPINFO_JOIN_METADATA)
    tmp_query += join_metadata;
  if (joined & E_PMINFO_APPINFO_JOIN_PRIVILEGE)
    tmp_query += join_privilege;

  for (GList* l = tmp_params; l != nullptr; l = l->next)
    bind_params.push_back(reinterpret_cast<char*>(l->data));

  query = tmp_query + buf;
  g_list_free_full(tmp_params, free);
}

bool __check_app_storage_status(pkgmgrinfo_filter_x* tmp_filter) {
  GSList* tmp_list = nullptr;
  pkgmgrinfo_node_x* tmp_node = nullptr;
  int property = -1;

  if (tmp_filter == nullptr)
    return true;

  if (tmp_filter->cache_flag)
    return false;

  property = _pminfo_appinfo_convert_to_prop_bool(
      PMINFO_APPINFO_PROP_APP_CHECK_STORAGE);
  for (tmp_list = tmp_filter->list; tmp_list != nullptr;
      tmp_list = g_slist_next(tmp_list)) {
    tmp_node = (pkgmgrinfo_node_x *)tmp_list->data;
    if (property == tmp_node->prop) {
      if (strcmp(tmp_node->value, "true") == 0)
        return true;
      else
        return false;
    }
  }

  return true;
}

enum class PackageDisableFilterStatus {
  None,
  True,
  False
};

PackageDisableFilterStatus GetPackageDisableFilterStatus(
    const pkgmgrinfo_filter_x* filter) {
  GSList* tmp_list = nullptr;
  pkgmgrinfo_node_x* tmp_node = nullptr;
  int property = -1;

  property = _pminfo_appinfo_convert_to_prop_bool(
        PMINFO_APPINFO_PROP_PKG_DISABLE);
  for (tmp_list = filter->list; tmp_list != nullptr;
      tmp_list = g_slist_next(tmp_list)) {
    tmp_node = reinterpret_cast<pkgmgrinfo_node_x*>(tmp_list->data);
    if (property != tmp_node->prop)
      continue;

    return strcasecmp(tmp_node->value, "true") == 0 ?
        PackageDisableFilterStatus::True : PackageDisableFilterStatus::False;
  }

  return PackageDisableFilterStatus::None;
}

bool CheckPkgDisableFilter(PackageDisableFilterStatus expected,
    const char* package_disable, application_x* app_info) {
  if (!package_disable)
    return true;

  PackageDisableFilterStatus result = strcasecmp(package_disable, "true") == 0 ?
      PackageDisableFilterStatus::True : PackageDisableFilterStatus::False;

  if (expected == result)
    return true;

  if (result == PackageDisableFilterStatus::True)
    LOGW("The package [%s] to which the application [%s] belongs is disabled",
        app_info->package, app_info->appid);

  return false;
}

bool CheckAppDisableFilter(const pkgmgrinfo_filter_x* filter,
    const application_x* app_info) {
  GSList* tmp_list = nullptr;
  pkgmgrinfo_node_x* tmp_node = nullptr;
  int property = -1;

  property = _pminfo_appinfo_convert_to_prop_bool(
        PMINFO_APPINFO_PROP_APP_DISABLE);
  for (tmp_list = filter->list; tmp_list != nullptr;
      tmp_list = g_slist_next(tmp_list)) {
    tmp_node = reinterpret_cast<pkgmgrinfo_node_x*>(tmp_list->data);
    if (property != tmp_node->prop)
      continue;

    if (strcasecmp(tmp_node->value, app_info->is_disabled) == 0)
      return true;

    if (strcasecmp(app_info->is_disabled, "true") == 0)
      LOGW("The application [%s] is disabled", app_info->appid);

    return false;
  }
  return true;
}

int DoGetAppInfo(const tizen_base::Database& db, uid_t db_uid, uid_t uid,
    const char* locale, pkgmgrinfo_filter_x* filter, int flag,
    std::vector<std::shared_ptr<application_x>>& applications) {
  static const char query_raw[] =
      "SELECT DISTINCT ai.app_id, ai.app_installed_storage, "
      "ai.app_external_path";
  static const char query_app_disable[] = ", "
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
  char* bg_category_str = nullptr;
  char* tmp_record = nullptr;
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

  if (pkg_disable_filter_status != PackageDisableFilterStatus::None)
    query += query_package_disable;

  bind_params.push_back(std::to_string(uid));
  is_check_storage = __check_app_storage_status(filter);

  std::string constraint;
  GetFilteredQuery(filter, locale, uid, constraint, bind_params);

  query += query_from_clause;
  query += query_uid_info_clause;

  if (!constraint.empty())
    query += constraint;

  auto q = tizen_base::Database::Sql(query);
  for (auto& i : bind_params)
    q.Bind(std::move(i));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  for (const auto& rec : r) {
    application_x* info = static_cast<application_x*>(
        calloc(1, sizeof(application_x)));
    if (info == nullptr) {
      LOGE("out of memory");
      return PMINFO_R_ERROR;
    }
    std::shared_ptr<application_x> info_auto(info,
        pkgmgrinfo_basic_free_application);

    info->locale = strdup(locale);
    if (info->locale == nullptr) {
      LOGE("Out of memory");
      return PMINFO_R_ERROR;
    }

    int idx = 0;
    info->appid = GetCString(idx++, rec);
    info->installed_storage = GetCString(idx++, rec);
    info->external_path = GetCString(idx++, rec);
    info->is_disabled = GetCString(idx++, rec);
    if (flag & PMINFO_APPINFO_GET_BASICINFO) {
      info->component = GetCString(idx++, rec);
      info->exec = GetCString(idx++, rec);
      info->nodisplay = GetCString(idx++, rec);
      info->type = GetCString(idx++, rec);
      info->onboot = GetCString(idx++, rec);
      info->multiple = GetCString(idx++, rec);
      info->autorestart = GetCString(idx++, rec);
      info->taskmanage = GetCString(idx++, rec);
      info->hwacceleration = GetCString(idx++, rec);
      info->screenreader = GetCString(idx++, rec);
      info->mainapp = GetCString(idx++, rec);
      info->recentimage = GetCString(idx++, rec);
      info->launchcondition = GetCString(idx++, rec);
      info->indicatordisplay = GetCString(idx++, rec);
      info->portraitimg = GetCString(idx++, rec);
      info->landscapeimg = GetCString(idx++, rec);
      info->guestmode_visibility = GetCString(idx++, rec);
      info->permission_type = GetCString(idx++, rec);
      info->preload = GetCString(idx++, rec);
      info->submode = GetCString(idx++, rec);
      info->submode_mainid = GetCString(idx++, rec);
      info->launch_mode = GetCString(idx++, rec);
      info->ui_gadget = GetCString(idx++, rec);
      info->support_disable = GetCString(idx++, rec);
      info->process_pool = GetCString(idx++, rec);
      bg_category_str = GetCString(idx++, rec);
      info->package_type = GetCString(idx++, rec);
      info->root_path = GetCString(idx++, rec);
      info->api_version = GetCString(idx++, rec);
      info->effective_appid = GetCString(idx++, rec);
      info->splash_screen_display = GetCString(idx++, rec);
      info->tep_name = GetCString(idx++, rec);
      info->zip_mount_file = GetCString(idx++, rec);
      info->component_type = GetCString(idx++, rec);
      info->package = GetCString(idx++, rec);
      info->package_system = GetCString(idx++, rec);
      info->removable = GetCString(idx++, rec);
      info->package_installed_time = GetCString(idx++, rec);
      info->support_mode = GetCString(idx++, rec);
      info->support_ambient = GetCString(idx++, rec);
      info->setup_appid = GetCString(idx++, rec);
      info->light_user_switch_mode = GetCString(idx++, rec);
      info->background_category = __get_background_category(
            bg_category_str);
      free(bg_category_str);
    }

    info->for_all_users =
        strdup((db_uid != global_user_uid) ?
            "false" : "true");

    if (db_uid != global_user_uid) {
      idx = idx + 2;
    } else {
      tmp_record = GetCString(idx++, rec);
      if (tmp_record != nullptr) {
        if (info->is_disabled &&
            strcasecmp(info->is_disabled, "false") == 0 &&
            strcasecmp(tmp_record, "false") == 0) {
          free(info->is_disabled);
          info->is_disabled = tmp_record;
        } else {
          free(tmp_record);
        }
      }
      tmp_record = GetCString(idx++, rec);
      if (tmp_record != nullptr) {
        if (info->splash_screen_display &&
            strcasecmp(info->splash_screen_display, "false") == 0 &&
            strcasecmp(tmp_record, "false") == 0) {
          free(info->splash_screen_display);
          info->splash_screen_display = tmp_record;
        } else {
          free(tmp_record);
        }
      }
    }

    if (flag & PMINFO_APPINFO_GET_LABEL) {
      tmp_record = GetCString(idx++, rec);
      if (_add_label_info_into_list(locale, tmp_record,
          &info->label)) {
        if (tmp_record)
          free(tmp_record);

        return PMINFO_R_ERROR;
      }
    }

    if (flag & PMINFO_APPINFO_GET_ICON) {
      tmp_record = GetCString(idx++, rec);
      if (_add_icon_info_into_list(locale, tmp_record,
          &info->icon)) {
        if (tmp_record)
          free(tmp_record);

        return PMINFO_R_ERROR;
      }
    }

    if (pkg_disable_filter_status != PackageDisableFilterStatus::None) {
      tmp_record = GetCString(idx++, rec);
      if (tmp_record) {
        bool filter_passed = CheckPkgDisableFilter(pkg_disable_filter_status,
            tmp_record, info);
        free(tmp_record);

        if (!filter_passed)
          continue;
      }
    }

    if (flag & PMINFO_APPINFO_GET_CATEGORY) {
      if (GetCategory(db, info->appid, &info->category))
        return PMINFO_R_ERROR;
    }

    if (flag & PMINFO_APPINFO_GET_APP_CONTROL) {
      if (GetAppControl(db, info->appid, &info->appcontrol))
        return PMINFO_R_ERROR;
    }

    if (flag & PMINFO_APPINFO_GET_METADATA) {
      if (GetMetadata(db, info->appid, &info->metadata))
        return PMINFO_R_ERROR;
    }

    if (flag & PMINFO_APPINFO_GET_SPLASH_SCREEN) {
      if (GetSplashScreens(db, info->appid, &info->splashscreens))
        return PMINFO_R_ERROR;
    }

    if (flag & PMINFO_APPINFO_GET_RES_CONTROL) {
      if (GetResControl(db, info->appid, &info->res_control))
        return PMINFO_R_ERROR;
    }

    if (is_check_storage &&
        __appinfo_check_installed_storage(info) !=
            PMINFO_R_OK) {
      continue;
    }

    if (!CheckAppDisableFilter(filter, info))
      continue;

    if (!(flag & PMINFO_APPINFO_GET_BASICINFO) && info->is_disabled) {
      free(info->is_disabled);
      info->is_disabled = nullptr;
    }

    applications.push_back(std::move(info_auto));
  }

  return PMINFO_R_OK;
}

}  // namespace

namespace pkgmgr_server {
namespace internal {

API bool CheckAppStorageStatus(pkgmgrinfo_filter_x* tmp_filter) {
  return ::__check_app_storage_status(tmp_filter);
}

API int GetAppInfo(const tizen_base::Database& db,
    pkgmgrinfo_appinfo_filter_h filter, uid_t db_uid, uid_t uid,
    const std::string& locale,
    std::vector<std::shared_ptr<application_x>>& appinfo_list) {
  if (!static_cast<bool>(db) || filter == nullptr) {
    LOGE("Invalid argument");
    return PMINFO_R_EINVAL;
  }

  return ::DoGetAppInfo(db, db_uid, uid, locale.c_str(),
      static_cast<pkgmgrinfo_filter_x*>(filter), PMINFO_APPINFO_GET_ALL,
      appinfo_list);
}

}  // namesapce internal
}  // namesapce pkgmgr_server