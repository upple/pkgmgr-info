/*
 * pkgmgr-info
 *
 * Copyright (c) 2000 - 2025 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact: Jayoun Lee <airjany@samsung.com>, Sewook Park
 * <sewook7.park@samsung.com>, Jaeho Lee <jaeho81.lee@samsung.com>, Shobhit
 * Srivastava <shobhit.s@samsung.com>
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

#include "pkgmgrinfo_private.h"

#include <app-runtime.h>
#include <ctype.h>
#include <dlfcn.h>
#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unzip.h>
#include <vconf.h>

#include "pkgmgr-info.h"
#include "pkgmgr_parser.h"
#include "pkgmgrinfo_debug.h"

static GHashTable* plugin_set_list;

struct _pkginfo_str_map_t {
  pkgmgrinfo_pkginfo_filter_prop_str prop;
  const char* property;
};

static struct _pkginfo_str_map_t pkginfo_str_prop_map[] = {
    {E_PMINFO_PKGINFO_PROP_PACKAGE_ID, PMINFO_PKGINFO_PROP_PACKAGE_ID},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_TYPE, PMINFO_PKGINFO_PROP_PACKAGE_TYPE},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_VERSION,
     PMINFO_PKGINFO_PROP_PACKAGE_VERSION},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_INSTALL_LOCATION,
     PMINFO_PKGINFO_PROP_PACKAGE_INSTALL_LOCATION},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_INSTALLED_STORAGE,
     PMINFO_PKGINFO_PROP_PACKAGE_INSTALLED_STORAGE},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_NAME,
     PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_NAME},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_EMAIL,
     PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_EMAIL},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_HREF,
     PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_HREF},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_PRIVILEGE,
     PMINFO_PKGINFO_PROP_PACKAGE_PRIVILEGE},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_RES_TYPE,
     PMINFO_PKGINFO_PROP_PACKAGE_RES_TYPE}};

struct _pkginfo_int_map_t {
  pkgmgrinfo_pkginfo_filter_prop_int prop;
  const char* property;
};

static struct _pkginfo_int_map_t pkginfo_int_prop_map[] = {
    {E_PMINFO_PKGINFO_PROP_PACKAGE_SIZE, PMINFO_PKGINFO_PROP_PACKAGE_SIZE}};

struct _pkginfo_bool_map_t {
  pkgmgrinfo_pkginfo_filter_prop_bool prop;
  const char* property;
};

static struct _pkginfo_bool_map_t pkginfo_bool_prop_map[] = {
    {E_PMINFO_PKGINFO_PROP_PACKAGE_REMOVABLE,
     PMINFO_PKGINFO_PROP_PACKAGE_REMOVABLE},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_PRELOAD,
     PMINFO_PKGINFO_PROP_PACKAGE_PRELOAD},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_READONLY,
     PMINFO_PKGINFO_PROP_PACKAGE_READONLY},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_UPDATE, PMINFO_PKGINFO_PROP_PACKAGE_UPDATE},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_APPSETTING,
     PMINFO_PKGINFO_PROP_PACKAGE_APPSETTING},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_NODISPLAY_SETTING,
     PMINFO_PKGINFO_PROP_PACKAGE_NODISPLAY_SETTING},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_SUPPORT_DISABLE,
     PMINFO_PKGINFO_PROP_PACKAGE_SUPPORT_DISABLE},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_DISABLE,
     PMINFO_PKGINFO_PROP_PACKAGE_DISABLE},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE,
     PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_SYSTEM, PMINFO_PKGINFO_PROP_PACKAGE_SYSTEM},
    {E_PMINFO_PKGINFO_PROP_PACKAGE_SUPPORT_LIGHT_USER,
     PMINFO_PKGINFO_PROP_PACKAGE_SUPPORT_LIGHT_USER}};

struct _appinfo_str_map_t {
  pkgmgrinfo_appinfo_filter_prop_str prop;
  const char* property;
};

static struct _appinfo_str_map_t appinfo_str_prop_map[] = {
    {E_PMINFO_APPINFO_PROP_APP_ID, PMINFO_APPINFO_PROP_APP_ID},
    {E_PMINFO_APPINFO_PROP_APP_COMPONENT, PMINFO_APPINFO_PROP_APP_COMPONENT},
    {E_PMINFO_APPINFO_PROP_APP_EXEC, PMINFO_APPINFO_PROP_APP_EXEC},
    {E_PMINFO_APPINFO_PROP_APP_ICON, PMINFO_APPINFO_PROP_APP_ICON},
    {E_PMINFO_APPINFO_PROP_APP_TYPE, PMINFO_APPINFO_PROP_APP_TYPE},
    {E_PMINFO_APPINFO_PROP_APP_OPERATION, PMINFO_APPINFO_PROP_APP_OPERATION},
    {E_PMINFO_APPINFO_PROP_APP_URI, PMINFO_APPINFO_PROP_APP_URI},
    {E_PMINFO_APPINFO_PROP_APP_MIME, PMINFO_APPINFO_PROP_APP_MIME},
    {E_PMINFO_APPINFO_PROP_APP_CATEGORY, PMINFO_APPINFO_PROP_APP_CATEGORY},
    {E_PMINFO_APPINFO_PROP_APP_HWACCELERATION,
     PMINFO_APPINFO_PROP_APP_HWACCELERATION},
    {E_PMINFO_APPINFO_PROP_APP_SCREENREADER,
     PMINFO_APPINFO_PROP_APP_SCREENREADER},
    {E_PMINFO_APPINFO_PROP_APP_PACKAGE, PMINFO_APPINFO_PROP_APP_PACKAGE},
    {E_PMINFO_APPINFO_PROP_APP_INSTALLED_STORAGE,
     PMINFO_APPINFO_PROP_APP_INSTALLED_STORAGE},
    {E_PMINFO_APPINFO_PROP_PRIVILEGE, PMINFO_APPINFO_PROP_PRIVILEGE},
    {E_PMINFO_APPINFO_PROP_RES_CONTROL_RES_TYPE,
     PMINFO_APPINFO_PROP_RES_CONTROL_RES_TYPE}};

struct _appinfo_int_map_t {
  pkgmgrinfo_appinfo_filter_prop_int prop;
  const char* property;
};

static struct _appinfo_int_map_t appinfo_int_prop_map[] = {
    {E_PMINFO_APPINFO_PROP_APP_SUPPORT_MODE,
     PMINFO_APPINFO_PROP_APP_SUPPORT_MODE}};

struct _appinfo_bool_map_t {
  pkgmgrinfo_appinfo_filter_prop_bool prop;
  const char* property;
};

static struct _appinfo_bool_map_t appinfo_bool_prop_map[] = {
    {E_PMINFO_APPINFO_PROP_APP_NODISPLAY, PMINFO_APPINFO_PROP_APP_NODISPLAY},
    {E_PMINFO_APPINFO_PROP_APP_MULTIPLE, PMINFO_APPINFO_PROP_APP_MULTIPLE},
    {E_PMINFO_APPINFO_PROP_APP_ONBOOT, PMINFO_APPINFO_PROP_APP_ONBOOT},
    {E_PMINFO_APPINFO_PROP_APP_AUTORESTART,
     PMINFO_APPINFO_PROP_APP_AUTORESTART},
    {E_PMINFO_APPINFO_PROP_APP_TASKMANAGE, PMINFO_APPINFO_PROP_APP_TASKMANAGE},
    {E_PMINFO_APPINFO_PROP_APP_LAUNCHCONDITION,
     PMINFO_APPINFO_PROP_APP_LAUNCHCONDITION},
    {E_PMINFO_APPINFO_PROP_APP_UI_GADGET, PMINFO_APPINFO_PROP_APP_UI_GADGET},
    {E_PMINFO_APPINFO_PROP_APP_SUPPORT_DISABLE,
     PMINFO_APPINFO_PROP_APP_SUPPORT_DISABLE},
    {E_PMINFO_APPINFO_PROP_APP_DISABLE, PMINFO_APPINFO_PROP_APP_DISABLE},
    {E_PMINFO_APPINFO_PROP_APP_CHECK_STORAGE,
     PMINFO_APPINFO_PROP_APP_CHECK_STORAGE},
    {E_PMINFO_APPINFO_PROP_PKG_DISABLE, PMINFO_APPINFO_PROP_PKG_DISABLE},
    {E_PMINFO_APPINFO_PROP_APP_SUPPORT_LIGHT_USER,
     PMINFO_APPINFO_PROP_APP_SUPPORT_LIGHT_USER}};

API pkgmgrinfo_pkginfo_filter_prop_str
_pminfo_pkginfo_convert_to_prop_str(const char* property) {
  pkgmgrinfo_pkginfo_filter_prop_str prop =
      static_cast<pkgmgrinfo_pkginfo_filter_prop_str>(-1);

  if (property == nullptr)
    return prop;

  int max = E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_STR -
            E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_STR + 1;
  for (int i = 0; i < max; i++) {
    if (strcmp(property, pkginfo_str_prop_map[i].property) == 0) {
      prop = pkginfo_str_prop_map[i].prop;
      break;
    }
  }
  return prop;
}

API pkgmgrinfo_pkginfo_filter_prop_int
_pminfo_pkginfo_convert_to_prop_int(const char* property) {
  pkgmgrinfo_pkginfo_filter_prop_int prop =
      static_cast<pkgmgrinfo_pkginfo_filter_prop_int>(-1);

  if (property == nullptr)
    return prop;

  int max = E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_INT -
            E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_INT + 1;
  for (int i = 0; i < max; i++) {
    if (strcmp(property, pkginfo_int_prop_map[i].property) == 0) {
      prop = pkginfo_int_prop_map[i].prop;
      break;
    }
  }
  return prop;
}

API pkgmgrinfo_pkginfo_filter_prop_bool
_pminfo_pkginfo_convert_to_prop_bool(const char* property) {
  pkgmgrinfo_pkginfo_filter_prop_bool prop =
      static_cast<pkgmgrinfo_pkginfo_filter_prop_bool>(-1);

  if (property == nullptr)
    return prop;

  int max = E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_BOOL -
            E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_BOOL + 1;
  for (int i = 0; i < max; i++) {
    if (strcmp(property, pkginfo_bool_prop_map[i].property) == 0) {
      prop = pkginfo_bool_prop_map[i].prop;
      break;
    }
  }
  return prop;
}

API pkgmgrinfo_appinfo_filter_prop_str
_pminfo_appinfo_convert_to_prop_str(const char* property) {
  pkgmgrinfo_appinfo_filter_prop_str prop =
      static_cast<pkgmgrinfo_appinfo_filter_prop_str>(-1);

  if (property == nullptr)
    return prop;

  int max =
      E_PMINFO_APPINFO_PROP_APP_MAX_STR - E_PMINFO_APPINFO_PROP_APP_MIN_STR + 1;
  for (int i = 0; i < max; i++) {
    if (strcmp(property, appinfo_str_prop_map[i].property) == 0) {
      prop = appinfo_str_prop_map[i].prop;
      break;
    }
  }
  return prop;
}

API pkgmgrinfo_appinfo_filter_prop_int
_pminfo_appinfo_convert_to_prop_int(const char* property) {
  pkgmgrinfo_appinfo_filter_prop_int prop =
      static_cast<pkgmgrinfo_appinfo_filter_prop_int>(-1);

  if (property == nullptr)
    return prop;
  int max =
      E_PMINFO_APPINFO_PROP_APP_MAX_INT - E_PMINFO_APPINFO_PROP_APP_MIN_INT + 1;
  for (int i = 0; i < max; i++) {
    if (strcmp(property, appinfo_int_prop_map[i].property) == 0) {
      prop = appinfo_int_prop_map[i].prop;
      break;
    }
  }
  return prop;
}

API pkgmgrinfo_appinfo_filter_prop_bool
_pminfo_appinfo_convert_to_prop_bool(const char* property) {
  pkgmgrinfo_appinfo_filter_prop_bool prop =
      static_cast<pkgmgrinfo_appinfo_filter_prop_bool>(-1);

  if (property == nullptr)
    return prop;
  int max = E_PMINFO_APPINFO_PROP_APP_MAX_BOOL -
            E_PMINFO_APPINFO_PROP_APP_MIN_BOOL + 1;
  for (int i = 0; i < max; i++) {
    if (strcmp(property, appinfo_bool_prop_map[i].property) == 0) {
      prop = appinfo_bool_prop_map[i].prop;
      break;
    }
  }
  return prop;
}

void _pkgmgrinfo_node_destroy(pkgmgrinfo_node_x* node) {
  if (node == nullptr)
    return;

  free(node->value);
  free(node->key);
  free(node);
}

API int __get_filter_condition(gpointer data,
                               uid_t uid,
                               char** condition,
                               GList** params) {
  auto node = reinterpret_cast<pkgmgrinfo_node_x*>(data);
  char buf[MAX_QUERY_LEN] = {'\0'};
  int flag = 0;
  char* value;
  char* ptr = nullptr;
  char* saveptr = nullptr;

  switch (node->prop) {
    case E_PMINFO_PKGINFO_PROP_PACKAGE_ID:
      _LOGD("E_PMINFO_PKGINFO_PROP_PACKAGE_ID filter : %s", node->value);
      snprintf(buf, sizeof(buf), "pi.package=?");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_TYPE:
      snprintf(buf, sizeof(buf), "pi.package_type=?");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_VERSION:
      snprintf(buf, sizeof(buf), "pi.package_version=?");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_INSTALL_LOCATION:
      snprintf(buf, sizeof(buf), "pi.install_location=?");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_INSTALLED_STORAGE:
      snprintf(buf, sizeof(buf), "pi.installed_storage=?");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_NAME:
      snprintf(buf, sizeof(buf), "pi.author_name=?");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_HREF:
      snprintf(buf, sizeof(buf), "pi.author_href=?");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_EMAIL:
      snprintf(buf, sizeof(buf), "pi.author_email=?");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_PRIVILEGE:
      snprintf(buf, sizeof(buf), "package_privilege_info.privilege=?");
      flag = E_PMINFO_PKGINFO_JOIN_PRIVILEGE_INFO;
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_SIZE:
      snprintf(buf, sizeof(buf), "pi.package_size=?");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_REMOVABLE:
      snprintf(buf, sizeof(buf), "pi.package_removable=? COLLATE NOCASE");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_PRELOAD:
      snprintf(buf, sizeof(buf), "pi.package_preload=? COLLATE NOCASE");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_READONLY:
      snprintf(buf, sizeof(buf), "pi.package_readonly=? COLLATE NOCASE");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_UPDATE:
      snprintf(buf, sizeof(buf), "pi.package_update=? COLLATE NOCASE");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_APPSETTING:
      snprintf(buf, sizeof(buf), "pi.package_appsetting=? COLLATE NOCASE");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_NODISPLAY_SETTING:
      snprintf(buf, sizeof(buf), "pi.package_nodisplay=? COLLATE NOCASE");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_SUPPORT_DISABLE:
      snprintf(buf, sizeof(buf), "pi.package_support_disable=? COLLATE NOCASE");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_DISABLE:
      return 0;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_SYSTEM:
      snprintf(buf, sizeof(buf), "pi.package_system=? COLLATE NOCASE");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_RES_TYPE:
      if (node->value == nullptr || strlen(node->value) == 0) {
        *condition =
            strdup("package_res_info.res_type IS NOT NULL COLLATE NOCASE");
        if (*condition == nullptr) {
          _LOGE("out of memeory");
          return 0;
        }
        return E_PMINFO_PKGINFO_JOIN_RES_INFO;
      } else {
        snprintf(buf, sizeof(buf),
                 "package_res_info.res_type=? COLLATE NOCASE");
        flag = E_PMINFO_PKGINFO_JOIN_RES_INFO;
        break;
      }
    case E_PMINFO_PKGINFO_PROP_PACKAGE_SUPPORT_LIGHT_USER:
      snprintf(buf, sizeof(buf),
               "pi.light_user_switch_mode%s'default' COLLATE NOCASE",
               (node->value && strcmp(node->value, "true")) ? "=" : "!=");
      *condition = strdup(buf);
      return 0;
    case E_PMINFO_APPINFO_PROP_APP_ID:
      _LOGD("E_PMINFO_APPINFO_PROP_APP_ID filter : %s", node->value);
      snprintf(buf, sizeof(buf), "ai.app_id=?");
      break;
    case E_PMINFO_APPINFO_PROP_APP_COMPONENT:
      snprintf(buf, sizeof(buf), "ai.app_component=?");
      break;
    case E_PMINFO_APPINFO_PROP_APP_EXEC:
      snprintf(buf, sizeof(buf), "ai.app_exec=?");
      break;
    case E_PMINFO_APPINFO_PROP_APP_ICON:
      snprintf(buf, sizeof(buf), "package_app_localized_info.app_icon=?");
      flag = E_PMINFO_APPINFO_JOIN_LOCALIZED_INFO;
      break;
    case E_PMINFO_APPINFO_PROP_APP_TYPE:
      snprintf(buf, sizeof(buf), "ai.app_type=?");
      break;
    case E_PMINFO_APPINFO_PROP_APP_OPERATION:
      snprintf(buf, sizeof(buf),
               "package_app_app_control.app_control LIKE ?||'|%%%%|%%%%'");
      flag = E_PMINFO_APPINFO_JOIN_APP_CONTROL;
      break;
    case E_PMINFO_APPINFO_PROP_APP_URI:
      snprintf(buf, sizeof(buf),
               "package_app_app_control.app_control LIKE '%%%%|'||?||'|%%%%'");
      flag = E_PMINFO_APPINFO_JOIN_APP_CONTROL;
      break;
    case E_PMINFO_APPINFO_PROP_APP_MIME:
      snprintf(buf, sizeof(buf),
               "package_app_app_control.app_control LIKE '%%%%|%%%%|'||?");
      flag = E_PMINFO_APPINFO_JOIN_APP_CONTROL;
      break;
    case E_PMINFO_APPINFO_PROP_APP_CATEGORY:
      snprintf(buf, sizeof(buf), "package_app_app_category.category IN (");
      value = strdup(node->value);
      if (value == nullptr) {
        _LOGE("out of memeory");
        return 0;
      }
      ptr = strtok_r(value, ",", &saveptr);
      if (ptr == nullptr) {
        free(value);
        return 0;
      }
      strncat(buf, "?", sizeof(buf) - strlen(buf) - 1);
      *params = g_list_append(*params, strdup(ptr));
      while ((ptr = strtok_r(nullptr, ",", &saveptr))) {
        strncat(buf, ", ?", sizeof(buf) - strlen(buf) - 1);
        *params = g_list_append(*params, strdup(ptr));
      }
      strncat(buf, ")", sizeof(buf) - strlen(buf) - 1);
      *condition = strdup(buf);
      flag = E_PMINFO_APPINFO_JOIN_CATEGORY;
      free(value);

      return flag;
    case E_PMINFO_APPINFO_PROP_APP_NODISPLAY:
      snprintf(buf, sizeof(buf), "ai.app_nodisplay=? COLLATE NOCASE");
      break;
    case E_PMINFO_APPINFO_PROP_APP_MULTIPLE:
      snprintf(buf, sizeof(buf), "ai.app_multiple=? COLLATE NOCASE");
      break;
    case E_PMINFO_APPINFO_PROP_APP_ONBOOT:
      snprintf(buf, sizeof(buf), "ai.app_onboot=? COLLATE NOCASE");
      break;
    case E_PMINFO_APPINFO_PROP_APP_AUTORESTART:
      snprintf(buf, sizeof(buf), "ai.app_autorestart=? COLLATE NOCASE");
      break;
    case E_PMINFO_APPINFO_PROP_APP_TASKMANAGE:
      snprintf(buf, sizeof(buf), "ai.app_taskmanage=? COLLATE NOCASE");
      break;
    case E_PMINFO_APPINFO_PROP_APP_HWACCELERATION:
      snprintf(buf, sizeof(buf), "ai.app_hwacceleration=?");
      break;
    case E_PMINFO_APPINFO_PROP_APP_SCREENREADER:
      snprintf(buf, sizeof(buf), "ai.app_screenreader=?");
      break;
    case E_PMINFO_APPINFO_PROP_APP_LAUNCHCONDITION:
      snprintf(buf, sizeof(buf), "ai.app_launchcondition=? COLLATE NOCASE");
      break;
    case E_PMINFO_APPINFO_PROP_APP_PACKAGE:
      snprintf(buf, sizeof(buf), "ai.package=?");
      break;
    case E_PMINFO_APPINFO_PROP_APP_INSTALLED_STORAGE:
      snprintf(buf, sizeof(buf), "ai.app_installed_storage=?");
      break;
    case E_PMINFO_APPINFO_PROP_APP_UI_GADGET:
      snprintf(buf, sizeof(buf), "ai.app_ui_gadget=? COLLATE NOCASE");
      break;
    case E_PMINFO_APPINFO_PROP_APP_DISABLE:
      return 0;
      break;
    case E_PMINFO_APPINFO_PROP_APP_SUPPORT_DISABLE:
      snprintf(buf, MAX_QUERY_LEN, "ai.app_support_disable=? COLLATE NOCASE");
      break;
    case E_PMINFO_APPINFO_PROP_PKG_DISABLE:
      return 0;
      break;
    case E_PMINFO_APPINFO_PROP_APP_SUPPORT_MODE:
      snprintf(buf, sizeof(buf), "ai.app_support_mode=?");
      break;
    case E_PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE:
    case E_PMINFO_APPINFO_PROP_APP_CHECK_STORAGE:
      *condition = nullptr;
      return 0;
    case E_PMINFO_APPINFO_PROP_PRIVILEGE:
      snprintf(buf, sizeof(buf), "package_privilege_info.privilege=?");
      flag = E_PMINFO_APPINFO_JOIN_PRIVILEGE;
      break;
    case E_PMINFO_APPINFO_PROP_RES_CONTROL_RES_TYPE:
      snprintf(buf, sizeof(buf),
               "ai.app_id IN (SELECT app_id FROM package_app_res_control WHERE "
               "res_type=? COLLATE NOCASE)");
      break;
    case E_PMINFO_APPINFO_PROP_APP_SUPPORT_LIGHT_USER:
      snprintf(buf, sizeof(buf),
               "ai.light_user_switch_mode%s'default' COLLATE NOCASE",
               (node->value && strcmp(node->value, "true")) ? "=" : "!=");
      *condition = strdup(buf);
      return 0;
    default:
      _LOGE("Invalid Property Type\n");
      *condition = nullptr;
      return 0;
  }
  *condition = strdup(buf);
  *params = g_list_append(*params, strdup(node->value));
  return flag;
}

API int __get_pkg_metadata_filter_condition(gpointer data,
                                            char** condition,
                                            GList** params) {
  auto node = reinterpret_cast<pkgmgrinfo_metadata_node_x*>(data);
  char buf[MAX_QUERY_LEN];

  snprintf(buf, sizeof(buf), "(package_metadata.md_key=?");
  if (node->value)
    strncat(buf, " AND package_metadata.md_value=?",
            sizeof(buf) - strlen(buf) - 1);
  strncat(buf, ")", sizeof(buf) - strlen(buf) - 1);

  *condition = strdup(buf);
  *params = g_list_append(*params, strdup(node->key));
  if (node->value)
    *params = g_list_append(*params, strdup(node->value));

  return E_PMINFO_PKGINFO_JOIN_METADATA;
}

API int __get_metadata_filter_condition(gpointer data,
                                        char** condition,
                                        GList** params) {
  auto node = reinterpret_cast<pkgmgrinfo_metadata_node_x*>(data);
  char buf[MAX_QUERY_LEN];

  snprintf(buf, sizeof(buf), "(package_app_app_metadata.md_key=?");
  if (node->value)
    strncat(buf, " AND package_app_app_metadata.md_value=?",
            sizeof(buf) - strlen(buf) - 1);
  strncat(buf, ")", sizeof(buf) - strlen(buf) - 1);

  *condition = strdup(buf);
  *params = g_list_append(*params, strdup(node->key));
  if (node->value)
    *params = g_list_append(*params, strdup(node->value));

  return E_PMINFO_APPINFO_JOIN_METADATA;
}

API int _add_icon_info_into_list(const char* locale,
                                 char* value,
                                 GList** icon) {
  auto info = reinterpret_cast<icon_x*>(calloc(1, sizeof(icon_x)));
  if (info == nullptr) {
    LOGE("out of memory");
    return PMINFO_R_ERROR;
  }
  info->text = value;
  info->lang = strdup(locale);
  *icon = g_list_prepend(*icon, info);

  return PMINFO_R_OK;
}

API int _add_label_info_into_list(const char* locale,
                                  char* value,
                                  GList** label) {
  auto info = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
  if (info == nullptr) {
    LOGE("out of memory");
    return PMINFO_R_ERROR;
  }
  info->text = value;
  info->lang = strdup(locale);
  *label = g_list_prepend(*label, info);

  return PMINFO_R_OK;
}

API int __pkginfo_check_installed_storage(const char* package,
                                          const char* installed_storage,
                                          const char* external_path) {
  retvm_if(package == nullptr, PMINFO_R_OK, "pkgid is nullptr\n");
  retvm_if(installed_storage == nullptr, PMINFO_R_ERROR,
           "installed_storage is nullptr\n");

  if (strcmp(installed_storage, "installed_external") == 0) {
    char buf[MAX_QUERY_LEN] = {'\0'};
    snprintf(buf, MAX_QUERY_LEN - 1, "%s", external_path);
    int ret = access(buf, R_OK);
    if (ret != 0) {
      _LOGE("can not access [%s] - %d", buf, ret);
      return PMINFO_R_ERROR;
    }
  }

  return PMINFO_R_OK;
}

API int __appinfo_check_installed_storage(const char* installed_storage,
                                          const char* external_path) {
  retvm_if(installed_storage == nullptr, PMINFO_R_ERROR,
           "installed_storage is nullptr\n");

  if (strcmp(installed_storage, "installed_external") == 0) {
    retvm_if(external_path == nullptr, PMINFO_R_ERROR,
             "external path is nullptr\n");
    if (access(external_path, R_OK) != 0) {
      _LOGE("can not access [%s]", external_path);
      return PMINFO_R_ERROR;
    }
  }

  return PMINFO_R_OK;
}

struct type_map {
  const char* manifest;
  const char* type;
};

const struct type_map type_map[] = {{"res/wgt/config.xml", "wgt"},
                                    {"config.xml", "wgt"},
                                    {"tizen-manifest.xml", "tpk"},
                                    {nullptr, nullptr}};

API char* __get_type_from_path(const char* pkg_path) {
  unzFile uf = unzOpen(pkg_path);
  if (uf == nullptr) {
    _LOGE("failed to open zip file %s", pkg_path);
    return nullptr;
  }

  const char* type = nullptr;
  for (int i = 0; type_map[i].manifest != nullptr; i++) {
    if (unzLocateFile(uf, type_map[i].manifest, 0) == UNZ_OK) {
      _LOGD("pkgtype of %s: [%s]", pkg_path, type_map[i].type);
      type = type_map[i].type;
      break;
    }
  }
  unzClose(uf);

  if (type == nullptr) {
    _LOGE("cannot get pkg type of file %s", pkg_path);
    return nullptr;
  }

  return strdup(type);
}

static void __get_library_path(const char* pkg_type, const char** path) {
  char buf[PATH_MAX];

  snprintf(buf, sizeof(buf), "package-manager/backendlib/lib%s.so", pkg_type);

  *path = tzplatform_mkpath(TZ_SYS_RO_ETC, buf);
}

API pkg_plugin_set* __load_library(const char* pkg_type) {
  const char* library_path;
  __get_library_path(pkg_type, &library_path);
  if (library_path == nullptr) {
    _LOGE("cannot get library path for %s", pkg_type);
    return nullptr;
  }

  if (plugin_set_list == nullptr) {
    plugin_set_list =
        g_hash_table_new_full(g_str_hash, g_str_equal, free, free);
    if (plugin_set_list == nullptr) {
      _LOGE("out of memory");
      return nullptr;
    }
  }

  pkg_plugin_set* plugin_set = (pkg_plugin_set*)g_hash_table_lookup(
      plugin_set_list, reinterpret_cast<gconstpointer>(pkg_type));
  if (plugin_set) {
    _LOGD("already loaded [%s]", library_path);
    return plugin_set;
  }

  void* library_handle = dlopen(library_path, RTLD_LAZY);
  if (library_handle == nullptr) {
    _LOGE("dlopen is failed library_path[%s]", library_path);
    return nullptr;
  }

  auto on_load = reinterpret_cast<bool (*)(pkg_plugin_set*)>(
      dlsym(library_handle, "pkg_plugin_on_load"));
  if (on_load == nullptr || dlerror() != nullptr) {
    _LOGE("cannot find symbol");
    dlclose(library_handle);
    return nullptr;
  }

  plugin_set =
      reinterpret_cast<pkg_plugin_set*>(calloc(1, sizeof(pkg_plugin_set)));
  if (plugin_set == nullptr) {
    _LOGE("out of memory");
    dlclose(library_handle);
    return nullptr;
  }

  if (on_load(plugin_set) != 0) {
    _LOGE("pkg_plugin_on_load failed");
    free(plugin_set);
    dlclose(library_handle);
    plugin_set = nullptr;
    return nullptr;
  }

  plugin_set->plugin_handle = library_handle;
  snprintf(plugin_set->pkg_type, sizeof(plugin_set->pkg_type), "%s", pkg_type);

  g_hash_table_insert(plugin_set_list,
                      reinterpret_cast<gpointer>(strdup(pkg_type)),
                      reinterpret_cast<gpointer>(plugin_set));

  _LOGD("library [%s] is loaded", library_path);

  return plugin_set;
}

API void __unload_library(const char* pkg_type) {
  if (plugin_set_list == nullptr)
    return;

  auto plugin_set = reinterpret_cast<pkg_plugin_set*>(g_hash_table_lookup(
      plugin_set_list, reinterpret_cast<gconstpointer>(pkg_type)));
  if (plugin_set == nullptr) {
    _LOGE("pkg plugin for %s is not loaded", pkg_type);
    return;
  }

  plugin_set->plugin_on_unload();
  dlclose(plugin_set->plugin_handle);
  g_hash_table_remove(plugin_set_list,
                      reinterpret_cast<gconstpointer>(pkg_type));
}

API uid_t _getuid(void) {
  uid_t uid;
  if (security_manager_get_app_owner_uid(getpid(), &uid) !=
      SECURITY_MANAGER_SUCCESS)
    uid = getuid();

  if (uid < REGULAR_USER)
    return tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
  else
    return uid;
}
