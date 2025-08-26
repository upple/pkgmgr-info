/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd. All rights reserved.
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

#include "pkgmgr-info.h"

#include <ctype.h>
#include <dlfcn.h>
#include <glib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include <chrono>
#include <memory>
#include <string>

#include "manager/pkginfo_manager.h"
#include "pkgmgr_info_handle.hh"
#include "pkgmgr_parser.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_extension.h"
#include "pkgmgrinfo_private.h"
#include "shared_memory/shm_app_reader.hh"
#include "socket/socket_activator.hh"
#include "utils/logging.hh"

namespace pc = pkgmgr_common;
namespace ps = pkgmgr_common::shared_memory;

struct pkgmgr_appinfo_x {
  const char* package;
  const char* locale;
  pkgmgrinfo_app_component app_component;
  const pc::AppInfoHandle* app_info;
};

static bool GetBoolValue(const char* str) {
  if (str && !strcmp(str, "true"))
    return true;

  return false;
}

static void CleanUpAppInfo(pkgmgr_appinfo_x* data) {
  pkgmgr_appinfo_x* info = data;
  if (info == nullptr)
    return;

  delete info->app_info;
  free((void*)info);
}

static gint DisableCheckFunc(gconstpointer data1, gconstpointer data2) {
  const pkgmgrinfo_node_x* node =
      reinterpret_cast<const pkgmgrinfo_node_x*>(data1);
  const pkgmgrinfo_appinfo_disable_type value =
      static_cast<const pkgmgrinfo_appinfo_disable_type>(
          GPOINTER_TO_INT(data2));

  if (value == E_APPINFO_DISABLE_TYPE_PKG)
    return (node->prop == E_PMINFO_APPINFO_PROP_PKG_DISABLE) ? 0 : 1;

  return (node->prop == E_PMINFO_APPINFO_PROP_APP_DISABLE) ? 0 : 1;
}

static bool CheckDisableFilterExist(pkgmgrinfo_filter_x* filter,
                                    pkgmgrinfo_appinfo_disable_type type) {
  if (filter == nullptr)
    return false;

  GSList* link = g_slist_find_custom(filter->list, GINT_TO_POINTER(type),
                                     DisableCheckFunc);
  if (link)
    return true;

  return false;
}

static int PkgMgrInfoGetAppInfo(const char* appid,
                                uid_t uid,
                                pkgmgrinfo_appinfo_filter_h filter,
                                pkgmgrinfo_appinfo_h* handle) {
  if (appid == nullptr || filter == nullptr || handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int ret;
  std::list<pc::AppInfoHandle> list;
  pc::socket::SocketActivator::ActivateServer();
  if (!_need_db_access()) {
    LOGI("Read from ShmAppReader start");
    ps::ShmAppReader reader(uid);
    ret =
        reader.GetHandles(reinterpret_cast<pkgmgrinfo_filter_x*>(filter), list);
    LOGI("Read from ShmAppReader end, list size(%zu)", list.size());
    if (ret != PMINFO_R_OK) {
      ret = _appinfo_get_applications(
          uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
          PMINFO_APPINFO_GET_ALL, &list);
    }
  } else {
    ret = _appinfo_get_applications(
        uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
        PMINFO_APPINFO_GET_ALL, &list);
  }

  if (ret != PMINFO_R_OK)
    return ret;

  if (list.empty()) {
    _LOGD("appinfo for [%s] is not existed for user [%d]", appid, uid);
    return PMINFO_R_ENOENT;
  }

  pkgmgr_appinfo_x* info =
      reinterpret_cast<pkgmgr_appinfo_x*>(calloc(1, sizeof(pkgmgr_appinfo_x)));
  if (info == nullptr) {
    _LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  info->app_info = new pc::AppInfoHandle(std::move(list.front()));
  info->locale = info->app_info->GetLocale();
  info->package = info->app_info->GetPackage();

  *handle = info;
  return ret;
}

API int pkgmgrinfo_appinfo_get_usr_disabled_appinfo(
    const char* appid,
    uid_t uid,
    pkgmgrinfo_appinfo_h* handle) {
  if (appid == nullptr || handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_appinfo_filter_h filter;
  int ret = pkgmgrinfo_appinfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = pkgmgrinfo_appinfo_filter_add_string(filter, PMINFO_APPINFO_PROP_APP_ID,
                                             appid);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = pkgmgrinfo_appinfo_filter_add_bool(
      filter, PMINFO_APPINFO_PROP_APP_DISABLE, true);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = PkgMgrInfoGetAppInfo(appid, uid, filter, handle);
  pkgmgrinfo_appinfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_appinfo_get_disabled_appinfo(const char* appid,
                                                pkgmgrinfo_appinfo_h* handle) {
  return pkgmgrinfo_appinfo_get_usr_disabled_appinfo(appid, _getuid(), handle);
}

static char* __get_real_appid(const char* appid) {
  char* str = strdup(appid);
  if (str == nullptr)
    return nullptr;

  char* saveptr = nullptr;
  char* token = strtok_r(str, "::", &saveptr);
  if (token == nullptr)
    return str;

  LOGD("Real appid = %s", token);
  token = strdup(token);
  free(str);
  return token;
}

API int pkgmgrinfo_appinfo_get_usr_appinfo(const char* appid,
                                           uid_t uid,
                                           pkgmgrinfo_appinfo_h* handle) {
  if (appid == nullptr || handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_appinfo_filter_h filter;
  int ret = pkgmgrinfo_appinfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  char* real_appid = __get_real_appid(appid);
  if (real_appid == nullptr) {
    LOGE("Out of memory");
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  auto real_appid_auto =
      std::unique_ptr<char, decltype(std::free)*>(real_appid, std::free);
  ret = pkgmgrinfo_appinfo_filter_add_string(filter, PMINFO_APPINFO_PROP_APP_ID,
                                             real_appid);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = pkgmgrinfo_appinfo_filter_add_bool(
      filter, PMINFO_APPINFO_PROP_APP_DISABLE, false);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = pkgmgrinfo_appinfo_filter_add_bool(
      filter, PMINFO_APPINFO_PROP_PKG_DISABLE, false);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = PkgMgrInfoGetAppInfo(real_appid, uid, filter, handle);
  pkgmgrinfo_appinfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_appinfo_get_appinfo(const char* appid,
                                       pkgmgrinfo_appinfo_h* handle) {
  return pkgmgrinfo_appinfo_get_usr_appinfo(appid, _getuid(), handle);
}

API int pkgmgrinfo_appinfo_get_usr_all_appinfo(const char* appid,
                                               uid_t uid,
                                               pkgmgrinfo_appinfo_h* handle) {
  if (appid == nullptr || handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_appinfo_filter_h filter;
  int ret = pkgmgrinfo_appinfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = pkgmgrinfo_appinfo_filter_add_string(filter, PMINFO_APPINFO_PROP_APP_ID,
                                             appid);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = pkgmgrinfo_appinfo_filter_add_bool(
      filter, PMINFO_APPINFO_PROP_APP_CHECK_STORAGE, false);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = PkgMgrInfoGetAppInfo(appid, uid, filter, handle);
  pkgmgrinfo_appinfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_appinfo_get_all_appinfo(const char* appid,
                                           pkgmgrinfo_appinfo_h* handle) {
  return pkgmgrinfo_appinfo_get_usr_all_appinfo(appid, _getuid(), handle);
}

API int pkgmgrinfo_appinfo_clone_appinfo(pkgmgrinfo_appinfo_h handle,
                                         pkgmgrinfo_appinfo_h* clone) {
  if (handle == nullptr || clone == nullptr) {
    LOGE("Invalid Parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* temp = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  auto clone_handle = temp->app_info->Clone();
  if (!clone_handle) {
    LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  pkgmgr_appinfo_x* info =
      reinterpret_cast<pkgmgr_appinfo_x*>(calloc(1, sizeof(pkgmgr_appinfo_x)));
  if (info == nullptr) {
    LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  info->app_component = temp->app_component;
  info->app_info = new pc::AppInfoHandle(std::move(*clone_handle));
  info->locale = info->app_info->GetLocale();
  info->package = info->app_info->GetPackage();

  *clone = info;
  return PMINFO_R_OK;
}

static int _appinfo_get_filtered_foreach_appinfo(
    uid_t uid,
    pkgmgrinfo_filter_x* filter,
    int flag,
    pkgmgrinfo_app_list_cb app_list_cb,
    void* user_data) {
  int ret;
  std::list<pc::AppInfoHandle> list;
  pc::socket::SocketActivator::ActivateServer();
  if (!_need_db_access()) {
    LOGI("Read from ShmAppReader start");
    ps::ShmAppReader reader(uid);
    ret =
        reader.GetHandles(reinterpret_cast<pkgmgrinfo_filter_x*>(filter), list);
    LOGI("Read from ShmAppReader end, list size(%zu)", list.size());
    if (ret != PMINFO_R_OK) {
      ret = _appinfo_get_applications(
          uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
          PMINFO_APPINFO_GET_ALL, &list);
    }
  } else {
    ret = _appinfo_get_applications(
        uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
        PMINFO_APPINFO_GET_ALL, &list);
  }

  if (ret == PMINFO_R_ERROR)
    return ret;

  pkgmgr_appinfo_x info;
  for (const auto& app : list) {
    info.app_info = &app;
    info.locale = info.app_info->GetLocale();
    info.package = info.app_info->GetPackage();
    if (app_list_cb(&info, user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

static const char* __appcomponent_str(pkgmgrinfo_app_component comp);

API int pkgmgrinfo_appinfo_get_usr_list(pkgmgrinfo_pkginfo_h handle,
                                        pkgmgrinfo_app_component component,
                                        pkgmgrinfo_app_list_cb app_func,
                                        void* user_data,
                                        uid_t uid) {
  if (handle == nullptr || app_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  char* pkgid;
  if (pkgmgrinfo_pkginfo_get_pkgid(handle, &pkgid)) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_appinfo_filter_h filter;
  if (pkgmgrinfo_appinfo_filter_create(&filter))
    return PMINFO_R_ERROR;

  if (pkgmgrinfo_appinfo_filter_add_string(
          filter, PMINFO_APPINFO_PROP_APP_PACKAGE, pkgid)) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  if (pkgmgrinfo_appinfo_filter_add_bool(
          filter, PMINFO_APPINFO_PROP_APP_DISABLE, false)) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  const char* comp_str = __appcomponent_str(component);
  if (comp_str) {
    if (pkgmgrinfo_appinfo_filter_add_string(
            filter, PMINFO_APPINFO_PROP_APP_COMPONENT, comp_str)) {
      pkgmgrinfo_appinfo_filter_destroy(filter);
      return PMINFO_R_ERROR;
    }
  }

  int ret = _appinfo_get_filtered_foreach_appinfo(
      uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
      PMINFO_APPINFO_GET_ALL, app_func, user_data);
  pkgmgrinfo_appinfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_appinfo_get_list(pkgmgrinfo_pkginfo_h handle,
                                    pkgmgrinfo_app_component component,
                                    pkgmgrinfo_app_list_cb app_func,
                                    void* user_data) {
  return pkgmgrinfo_appinfo_get_usr_list(handle, component, app_func, user_data,
                                         _getuid());
}

API int pkgmgrinfo_appinfo_get_usr_installed_list_full(
    pkgmgrinfo_app_list_cb app_func,
    uid_t uid,
    int flag,
    void* user_data) {
  if (app_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_appinfo_filter_h filter;
  if (pkgmgrinfo_appinfo_filter_create(&filter))
    return PMINFO_R_ERROR;

  if (pkgmgrinfo_appinfo_filter_add_bool(
          filter, PMINFO_APPINFO_PROP_APP_DISABLE, false)) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  if (pkgmgrinfo_appinfo_filter_add_bool(
          filter, PMINFO_APPINFO_PROP_PKG_DISABLE, false)) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  if (pkgmgrinfo_appinfo_filter_add_bool(
          filter, PMINFO_APPINFO_PROP_APP_CHECK_STORAGE, false)) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  int ret = _appinfo_get_filtered_foreach_appinfo(
      uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter), flag, app_func,
      user_data);
  pkgmgrinfo_appinfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_appinfo_get_installed_list_full(
    pkgmgrinfo_app_list_cb app_func,
    int flag,
    void* user_data) {
  return pkgmgrinfo_appinfo_get_usr_installed_list_full(app_func, _getuid(),
                                                        flag, user_data);
}

API int pkgmgrinfo_appinfo_get_usr_installed_list(
    pkgmgrinfo_app_list_cb app_func,
    uid_t uid,
    void* user_data) {
  if (app_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  /* create an empty filter */
  pkgmgrinfo_appinfo_filter_h filter;
  int ret = pkgmgrinfo_appinfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  if (pkgmgrinfo_appinfo_filter_add_bool(
          filter, PMINFO_APPINFO_PROP_APP_DISABLE, false)) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  if (pkgmgrinfo_appinfo_filter_add_bool(
          filter, PMINFO_APPINFO_PROP_PKG_DISABLE, false)) {
    pkgmgrinfo_appinfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = _appinfo_get_filtered_foreach_appinfo(
      uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
      PMINFO_APPINFO_GET_ALL, app_func, user_data);
  pkgmgrinfo_appinfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_appinfo_get_installed_list(pkgmgrinfo_app_list_cb app_func,
                                              void* user_data) {
  return pkgmgrinfo_appinfo_get_usr_installed_list(app_func, _getuid(),
                                                   user_data);
}

API int pkgmgrinfo_appinfo_get_appid(pkgmgrinfo_appinfo_h handle,
                                     char** appid) {
  if (handle == nullptr || appid == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetAppId() == nullptr)
    return PMINFO_R_ERROR;

  *appid = const_cast<char*>(info->app_info->GetAppId());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_pkgname(pkgmgrinfo_appinfo_h handle,
                                       char** pkg_name) {
  if (handle == nullptr || pkg_name == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->package == nullptr)
    return PMINFO_R_ERROR;

  *pkg_name = const_cast<char*>(info->package);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_pkgid(pkgmgrinfo_appinfo_h handle,
                                     char** pkgid) {
  if (handle == nullptr || pkgid == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->package == nullptr)
    return PMINFO_R_ERROR;

  *pkgid = const_cast<char*>(info->package);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_pkgtype(pkgmgrinfo_appinfo_h handle,
                                       char** pkgtype) {
  if (handle == nullptr || pkgtype == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  *pkgtype = const_cast<char*>(info->app_info->GetPackageType());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_exec(pkgmgrinfo_appinfo_h handle, char** exec) {
  if (handle == nullptr || exec == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetExec() == nullptr)
    return PMINFO_R_ERROR;

  *exec = const_cast<char*>(info->app_info->GetExec());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_icon(pkgmgrinfo_appinfo_h handle, char** icon) {
  if (handle == nullptr || icon == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  auto iter = info->app_info->GetIcon();
  if (iter.begin() == iter.end())
    return PMINFO_R_ERROR;

  pc::Icon ic(*iter.begin());
  if (ic.Text() == nullptr)
    return PMINFO_R_ERROR;

  *icon = const_cast<char*>(ic.Text());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_label(pkgmgrinfo_appinfo_h handle,
                                     char** label) {
  if (handle == nullptr || label == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  const char* locale = info->locale;
  if (locale == nullptr)
    locale = DEFAULT_LOCALE;

  char* lbl = nullptr;
  for (auto iter : info->app_info->GetLabel()) {
    if (strcmp(locale, iter.Lang()) != 0)
      continue;

    lbl = const_cast<char*>(iter.Text());
    break;
  }

  for (auto iter : info->app_info->GetLabel()) {
    if (strcmp(DEFAULT_LOCALE, iter.Lang()) != 0)
      continue;
    lbl = const_cast<char*>(iter.Text());
    break;
  }

  if (lbl)
    *label = lbl;
  else
    *label = const_cast<char*>("");

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_usr_get_localed_label(const char* appid,
                                                 const char* locale,
                                                 uid_t uid,
                                                 char** label) {
  if (appid == nullptr || locale == nullptr || label == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  char* val = _appinfo_get_localed_label(appid, locale, uid);
  if (val == nullptr)
    return PMINFO_R_ERROR;

  *label = val;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_localed_label(const char* appid,
                                             const char* locale,
                                             char** label) {
  return pkgmgrinfo_appinfo_usr_get_localed_label(appid, locale, _getuid(),
                                                  label);
}

API int pkgmgrinfo_appinfo_get_metadata_value(pkgmgrinfo_appinfo_h handle,
                                              const char* metadata_key,
                                              char** metadata_value) {
  if (handle == nullptr || metadata_key == nullptr ||
      metadata_value == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  for (auto metadata : info->app_info->GetMetadata()) {
    if (metadata.Key()) {
      if (strcasecmp(metadata.Key(), metadata_key) == 0) {
        if (metadata.Value() == nullptr)
          *metadata_value = const_cast<char*>("");
        else
          *metadata_value = const_cast<char*>(metadata.Value());
        return PMINFO_R_OK;
      }
    }
  }

  return PMINFO_R_EINVAL;
}

static int __appcomponent_convert(const char* comp) {
  if (strcasecmp(comp, "uiapp") == 0)
    return PMINFO_UI_APP;
  else if (strcasecmp(comp, "svcapp") == 0)
    return PMINFO_SVC_APP;
  else if (strcasecmp(comp, "widgetapp") == 0)
    return PMINFO_WIDGET_APP;
  else if (strcasecmp(comp, "watchapp") == 0)
    return PMINFO_WATCH_APP;
  else if (strcasecmp(comp, "componentbasedapp") == 0)
    return PMINFO_COMPONENT_BASED_APP;
  else
    return -1;
}

static const char* __appcomponent_str(pkgmgrinfo_app_component comp) {
  switch (comp) {
    case PMINFO_UI_APP:
      return "uiapp";
    case PMINFO_SVC_APP:
      return "svcapp";
    case PMINFO_WIDGET_APP:
      return "widgetapp";
    case PMINFO_WATCH_APP:
      return "watchapp";
    case PMINFO_COMPONENT_BASED_APP:
      return "componentbasedapp";
    default:
      return nullptr;
  }
}

API int pkgmgrinfo_appinfo_get_component(pkgmgrinfo_appinfo_h handle,
                                         pkgmgrinfo_app_component* component) {
  if (handle == nullptr || component == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  int comp = __appcomponent_convert(info->app_info->GetComponent());
  if (comp < 0)
    return PMINFO_R_ERROR;

  *component = static_cast<pkgmgrinfo_app_component>(comp);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_apptype(pkgmgrinfo_appinfo_h handle,
                                       char** app_type) {
  if (handle == nullptr || app_type == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetType() == nullptr)
    return PMINFO_R_ERROR;

  *app_type = const_cast<char*>(info->app_info->GetType());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_notification_icon(pkgmgrinfo_appinfo_h handle,
                                                 char** icon) {
  if (handle == nullptr || icon == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  auto iter = info->app_info->GetIcon();
  if (iter.begin() == iter.end())
    return PMINFO_R_ERROR;

  for (auto ic : iter) {
    if (ic.Section() && strcmp(ic.Section(), "notification") == 0) {
      *icon = const_cast<char*>(ic.Text());
      return PMINFO_R_OK;
    }
  }

  return PMINFO_R_ERROR;
}

API int pkgmgrinfo_appinfo_get_recent_image_type(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_recentimage* type) {
  if (handle == nullptr || type == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetRecentimage() == nullptr)
    return PMINFO_R_ERROR;

  const char* val = info->app_info->GetRecentimage();
  if (strcasecmp(val, "capture") == 0)
    *type = PMINFO_RECENTIMAGE_USE_CAPTURE;
  else if (strcasecmp(val, "icon") == 0)
    *type = PMINFO_RECENTIMAGE_USE_ICON;
  else
    *type = PMINFO_RECENTIMAGE_USE_NOTHING;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_preview_image(pkgmgrinfo_appinfo_h handle,
                                             char** preview_img) {
  if (handle == nullptr || preview_img == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto image : info->app_info->GetImage()) {
    if (image.Section() == nullptr)
      continue;

    if (image.Section() && strcmp(image.Section(), "preview") == 0) {
      *preview_img = const_cast<char*>(image.Text());
      return PMINFO_R_OK;
    }
  }

  return PMINFO_R_ERROR;
}

API int pkgmgrinfo_appinfo_get_permission_type(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_permission_type* permission) {
  if (handle == nullptr || permission == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  const char* val = info->app_info->GetPermissionType();
  if (val == nullptr)
    return PMINFO_R_ERROR;

  if (strcmp(val, "signature") == 0)
    *permission = PMINFO_PERMISSION_SIGNATURE;
  else if (strcmp(val, "privilege") == 0)
    *permission = PMINFO_PERMISSION_PRIVILEGE;
  else
    *permission = PMINFO_PERMISSION_NORMAL;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_component_type(pkgmgrinfo_appinfo_h handle,
                                              char** component_type) {
  if (handle == nullptr || component_type == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr ||
      info->app_info->GetComponentType() == nullptr)
    return PMINFO_R_ERROR;

  *component_type = const_cast<char*>(info->app_info->GetComponentType());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_hwacceleration(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_hwacceleration* hwacceleration) {
  if (handle == nullptr || hwacceleration == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr ||
      info->app_info->GetHwAcceleration() == nullptr)
    return PMINFO_R_ERROR;

  char* val = const_cast<char*>(info->app_info->GetHwAcceleration());
  if (strcasecmp(val, "off") == 0)
    *hwacceleration = PMINFO_HWACCELERATION_OFF;
  else if (strcasecmp(val, "on") == 0)
    *hwacceleration = PMINFO_HWACCELERATION_ON;
  else
    *hwacceleration = PMINFO_HWACCELERATION_DEFAULT;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_screenreader(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_screenreader* screenreader) {
  if (handle == nullptr || screenreader == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetScreenReader() == nullptr)
    return PMINFO_R_ERROR;

  char* val = const_cast<char*>(info->app_info->GetScreenReader());
  if (strcasecmp(val, "screenreader-off") == 0)
    *screenreader = PMINFO_SCREENREADER_OFF;
  else if (strcasecmp(val, "screenreader-on") == 0)
    *screenreader = PMINFO_SCREENREADER_ON;
  else
    *screenreader = PMINFO_SCREENREADER_USE_SYSTEM_SETTING;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_effectimage(pkgmgrinfo_appinfo_h handle,
                                           char** portrait_img,
                                           char** landscape_img) {
  if (handle == nullptr || portrait_img == nullptr ||
      landscape_img == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->app_info->GetPortraitImg() == nullptr)
    *portrait_img = const_cast<char*>("");
  else
    *portrait_img = const_cast<char*>(info->app_info->GetPortraitImg());

  if (info->app_info->GetLandscapeImg() == nullptr)
    *landscape_img = const_cast<char*>("");
  else
    *landscape_img = const_cast<char*>(info->app_info->GetLandscapeImg());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_effectimage_type(pkgmgrinfo_appinfo_h handle,
                                                char** effectimage_type) {
  if (handle == nullptr || effectimage_type == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr ||
      info->app_info->GetEffectImageType() == nullptr)
    return PMINFO_R_ERROR;

  *effectimage_type = const_cast<char*>(info->app_info->GetEffectImageType());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_submode_mainid(pkgmgrinfo_appinfo_h handle,
                                              char** submode_mainid) {
  if (handle == nullptr || submode_mainid == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->app_info->GetSubmodeMainId() == nullptr)
    *submode_mainid = const_cast<char*>("");
  else
    *submode_mainid = const_cast<char*>(info->app_info->GetSubmodeMainId());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_installed_storage_location(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_installed_storage* storage) {
  if (handle == nullptr || storage == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info && info->app_info->GetInstalledStorage()) {
    if (!strcmp(info->app_info->GetInstalledStorage(), "installed_internal"))
      *storage = PMINFO_INTERNAL_STORAGE;
    else if (!strcmp(info->app_info->GetInstalledStorage(),
                     "installed_external"))
      *storage = PMINFO_EXTERNAL_STORAGE;
    else
      return PMINFO_R_ERROR;
  } else {
    return PMINFO_R_ERROR;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_launch_mode(pkgmgrinfo_appinfo_h handle,
                                           char** mode) {
  if (handle == nullptr || mode == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info->GetLaunchMode() == nullptr)
    return PMINFO_R_ERROR;

  *mode = const_cast<char*>(info->app_info->GetLaunchMode());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_alias_appid(pkgmgrinfo_appinfo_h handle,
                                           char** alias_appid) {
  if (handle == nullptr || alias_appid == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetAliasAppid() == nullptr)
    return PMINFO_R_ERROR;

  *alias_appid = const_cast<char*>(info->app_info->GetAliasAppid());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_effective_appid(pkgmgrinfo_appinfo_h handle,
                                               char** effective_appid) {
  if (handle == nullptr || effective_appid == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->app_info->GetEffectiveAppId() == nullptr)
    *effective_appid = const_cast<char*>("");
  else
    *effective_appid = const_cast<char*>(info->app_info->GetEffectiveAppId());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_tep_name(pkgmgrinfo_appinfo_h handle,
                                        char** tep_name) {
  if (handle == nullptr || tep_name == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->app_info->GetTepName() == nullptr)
    *tep_name = const_cast<char*>("");
  else
    *tep_name = const_cast<char*>(info->app_info->GetTepName());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_zip_mount_file(pkgmgrinfo_appinfo_h handle,
                                              char** zip_mount_file) {
  if (handle == nullptr || zip_mount_file == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->app_info->GetZipMountFile() == nullptr)
    *zip_mount_file = const_cast<char*>("");
  else
    *zip_mount_file = const_cast<char*>(info->app_info->GetZipMountFile());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_root_path(pkgmgrinfo_appinfo_h handle,
                                         char** root_path) {
  if (handle == nullptr || root_path == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetRootPath() == nullptr)
    return PMINFO_R_ERROR;

  *root_path = const_cast<char*>(info->app_info->GetRootPath());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_api_version(pkgmgrinfo_appinfo_h handle,
                                           char** api_version) {
  if (handle == nullptr || api_version == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetApiVersion() == nullptr)
    return PMINFO_R_ERROR;

  *api_version = const_cast<char*>(info->app_info->GetApiVersion());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_installed_time(pkgmgrinfo_appinfo_h handle,
                                              int* installed_time) {
  if (handle == nullptr || installed_time == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr ||
      info->app_info->GetPackageInstalledTime() == nullptr)
    return PMINFO_R_ERROR;

  *installed_time = atoi(info->app_info->GetPackageInstalledTime());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_usr_get_datacontrol_info(const char* providerid,
                                                    const char* type,
                                                    uid_t uid,
                                                    char** appid,
                                                    char** access) {
  if (providerid == nullptr || type == nullptr || appid == nullptr ||
      access == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int ret = _appinfo_get_datacontrol_info(providerid, type, uid, appid, access);
  /* FIXME: It should return PMINFO_R_ENOENT but to keep previous
   * implementation, return PMINFO_R_ERROR. This should be
   * modified later...
   */
  if (ret == PMINFO_R_ENOENT) {
    LOGE("no datacontrol info of %s", providerid);
    ret = PMINFO_R_ERROR;
  }

  return ret;
}

API int pkgmgrinfo_appinfo_get_datacontrol_info(const char* providerid,
                                                const char* type,
                                                char** appid,
                                                char** access) {
  return pkgmgrinfo_appinfo_usr_get_datacontrol_info(providerid, type,
                                                     _getuid(), appid, access);
}

API int pkgmgrinfo_appinfo_usr_get_datacontrol_appid(const char* providerid,
                                                     uid_t uid,
                                                     char** appid) {
  if (providerid == nullptr || appid == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int ret = _appinfo_get_datacontrol_appid(providerid, uid, appid);
  /* FIXME: It should return PMINFO_R_ENOENT but to keep previous
   * implementation, return PMINFO_R_ERROR. This should be
   * modified later...
   */
  if (ret == PMINFO_R_ENOENT) {
    LOGE("no datacontrol appid of %s", providerid);
    ret = PMINFO_R_ERROR;
  }

  return ret;
}

API int pkgmgrinfo_appinfo_get_datacontrol_appid(const char* providerid,
                                                 char** appid) {
  return pkgmgrinfo_appinfo_usr_get_datacontrol_appid(providerid, _getuid(),
                                                      appid);
}

API int pkgmgrinfo_appinfo_usr_get_datacontrol_trusted_info(
    const char* providerid,
    const char* type,
    uid_t uid,
    char** appid,
    bool* is_trusted) {
  if (providerid == nullptr || type == nullptr || appid == nullptr ||
      is_trusted == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  char* trusted = nullptr;
  int ret = _appinfo_get_datacontrol_trusted_info(providerid, type, uid, appid,
                                                  &trusted);

  /* FIXME: It should return PMINFO_R_ENOENT but to keep previous
   * implementation, return PMINFO_R_ERROR. This should be
   * modified later...
   */
  if (ret == PMINFO_R_ENOENT) {
    LOGE("no datacontrol trusted info of %s", providerid);
    ret = PMINFO_R_ERROR;
  }

  *is_trusted = GetBoolValue(trusted);
  free(trusted);
  return ret;
}

API int pkgmgrinfo_appinfo_get_datacontrol_trsuted_info(const char* providerid,
                                                        const char* type,
                                                        char** appid,
                                                        bool* is_trusted) {
  return pkgmgrinfo_appinfo_usr_get_datacontrol_trusted_info(
      providerid, type, _getuid(), appid, is_trusted);
}

API int pkgmgrinfo_appinfo_usr_foreach_datacontrol_privileges(
    const char* providerid,
    const char* type,
    pkgmgrinfo_pkg_privilege_list_cb privilege_func,
    void* user_data,
    uid_t uid) {
  if (providerid == nullptr || type == nullptr || privilege_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  GList* list = nullptr;
  int ret = _appinfo_get_datacontrol_privileges(providerid, type, uid, &list);
  if (ret == PMINFO_R_ERROR) {
    g_list_free_full(list, free);
    return ret;
  }

  int count;
  for (GList* tmp = list; tmp != nullptr; tmp = g_list_next(tmp)) {
    count++;
    if (privilege_func((char*)tmp->data, user_data) < 0)
      break;
  }

  g_list_free_full(list, free);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_datacontrol_privileges(
    const char* providerid,
    const char* type,
    pkgmgrinfo_pkg_privilege_list_cb privilege_func,
    void* user_data) {
  return pkgmgrinfo_appinfo_usr_foreach_datacontrol_privileges(
      providerid, type, privilege_func, user_data, _getuid());
}

API int pkgmgrinfo_appinfo_get_support_mode(pkgmgrinfo_appinfo_h handle,
                                            int* support_mode) {
  if (handle == nullptr || support_mode == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info->GetSupportMode())
    *support_mode = atoi(info->app_info->GetSupportMode());
  else
    *support_mode = 0;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_category(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_category_list_cb category_func,
    void* user_data) {
  if (handle == nullptr || category_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  for (const char* category : info->app_info->GetCategory()) {
    if (category) {
      if (category_func(category, user_data) < 0)
        break;
    }
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_metadata(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_metadata_list_cb metadata_func,
    void* user_data) {
  if (handle == nullptr || metadata_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto metadata : info->app_info->GetMetadata()) {
    if (metadata.Key()) {
      if (metadata_func(metadata.Key(),
                        metadata.Value() ? metadata.Value() : "",
                        user_data) < 0)
        break;
    }
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_usr_foreach_appcontrol_privileges(
    const char* appid,
    const char* operation,
    pkgmgrinfo_pkg_privilege_list_cb privilege_func,
    void* user_data,
    uid_t uid) {
  if (appid == nullptr || operation == nullptr || privilege_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  GList* privilege_list = nullptr;
  int ret = _appinfo_get_appcontrol_privileges(appid, operation, uid,
                                               &privilege_list);
  if (ret == PMINFO_R_ENOENT)
    return PMINFO_R_OK;

  if (ret != PMINFO_R_OK) {
    g_list_free_full(privilege_list, free);
    return ret;
  }

  for (GList* tmp_list = privilege_list; tmp_list != nullptr;
       tmp_list = g_list_next(tmp_list)) {
    if (privilege_func((char*)tmp_list->data, user_data) != 0)
      break;
  }

  g_list_free_full(privilege_list, free);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_appcontrol_privileges(
    const char* appid,
    const char* operation,
    pkgmgrinfo_pkg_privilege_list_cb privilege_func,
    void* user_data) {
  return pkgmgrinfo_appinfo_usr_foreach_appcontrol_privileges(
      appid, operation, privilege_func, user_data, _getuid());
}

API int pkgmgrinfo_appinfo_foreach_appcontrol(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_control_list_cb appcontrol_func,
    void* user_data) {
  if (handle == nullptr || appcontrol_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto appcontrol : info->app_info->GetAppcontrol()) {
    if (!strcasecmp(appcontrol.Visibility(), "remote-only"))
      continue;

    if (appcontrol_func(appcontrol.Operation(), appcontrol.Uri(),
                        appcontrol.Mime(), user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_remote_appcontrol(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_control_list_cb appcontrol_func,
    void* user_data) {
  if (handle == nullptr || appcontrol_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto appcontrol : info->app_info->GetAppcontrol()) {
    if (!strcasecmp(appcontrol.Visibility(), "local-only"))
      continue;

    if (appcontrol_func(appcontrol.Operation(), appcontrol.Uri(),
                        appcontrol.Mime(), user_data) < 0)

      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_background_category(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_background_category_list_cb category_func,
    void* user_data) {
  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (handle == nullptr || category_func == nullptr ||
      info->app_info == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  for (const char* category : info->app_info->GetBackgroundCategory()) {
    if (category == nullptr)
      continue;

    if (category_func(category, user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_splash_screen(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_splash_screen_list_cb splash_screen_func,
    void* user_data) {
  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info == nullptr || info->app_info == nullptr ||
      splash_screen_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  for (auto splashscreen : info->app_info->GetSplashscreens()) {
    if (splash_screen_func(
            splashscreen.Src(), splashscreen.Type(), splashscreen.Orientation(),
            splashscreen.Indicatordisplay(), splashscreen.Operation(),
            splashscreen.ColorDepth(), user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_res_control(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_res_control_list_cb res_control_func,
    void* user_data) {
  if (handle == nullptr || res_control_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto res_control : info->app_info->GetResControl()) {
    if (res_control_func(res_control.ResType(), res_control.MinResVersion(),
                         res_control.MaxResVersion(), res_control.AutoClose(),
                         user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_nodisplay(pkgmgrinfo_appinfo_h handle,
                                        bool* nodisplay) {
  if (handle == nullptr || nodisplay == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetNodisplay() == nullptr)
    return PMINFO_R_ERROR;

  *nodisplay = GetBoolValue(info->app_info->GetNodisplay());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_multiple(pkgmgrinfo_appinfo_h handle,
                                       bool* multiple) {
  if (handle == nullptr || multiple == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetMultiple() == nullptr)
    return PMINFO_R_ERROR;

  *multiple = GetBoolValue(info->app_info->GetMultiple());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_indicator_display_allowed(
    pkgmgrinfo_appinfo_h handle,
    bool* indicator_disp) {
  if (handle == nullptr || indicator_disp == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr ||
      info->app_info->GetIndicatorDisplay() == nullptr)
    return PMINFO_R_ERROR;

  *indicator_disp = GetBoolValue(info->app_info->GetIndicatorDisplay());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_taskmanage(pkgmgrinfo_appinfo_h handle,
                                         bool* taskmanage) {
  if (handle == nullptr || taskmanage == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetTaskManage() == nullptr)
    return PMINFO_R_ERROR;

  *taskmanage = GetBoolValue(info->app_info->GetTaskManage());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_enabled(pkgmgrinfo_appinfo_h handle,
                                      bool* enabled) {
  if (handle == nullptr || enabled == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetIsDisabled() == nullptr)
    return PMINFO_R_ERROR;

  *enabled = !GetBoolValue(info->app_info->GetIsDisabled());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_onboot(pkgmgrinfo_appinfo_h handle,
                                     bool* onboot) {
  if (handle == nullptr || onboot == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetOnboot() == nullptr)
    return PMINFO_R_ERROR;

  *onboot = GetBoolValue(info->app_info->GetOnboot());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_autorestart(pkgmgrinfo_appinfo_h handle,
                                          bool* autorestart) {
  if (handle == nullptr || autorestart == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetAutoRestart() == nullptr)
    return PMINFO_R_ERROR;

  *autorestart = GetBoolValue(info->app_info->GetAutoRestart());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_mainapp(pkgmgrinfo_appinfo_h handle,
                                      bool* mainapp) {
  if (handle == nullptr || mainapp == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetMainApp() == nullptr)
    return PMINFO_R_ERROR;

  *mainapp = GetBoolValue(info->app_info->GetMainApp());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_preload(pkgmgrinfo_appinfo_h handle,
                                      bool* preload) {
  if (handle == nullptr || preload == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetPreload() == nullptr)
    return PMINFO_R_ERROR;

  *preload = GetBoolValue(info->app_info->GetPreload());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_submode(pkgmgrinfo_appinfo_h handle,
                                      bool* submode) {
  if (handle == nullptr || submode == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetSubmode() == nullptr)
    return PMINFO_R_ERROR;

  *submode = GetBoolValue(info->app_info->GetSubmode());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_process_pool(pkgmgrinfo_appinfo_h handle,
                                           bool* process_pool) {
  if (handle == nullptr || process_pool == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  *process_pool = GetBoolValue(info->app_info->GetProcessPool());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_category_exist(pkgmgrinfo_appinfo_h handle,
                                             const char* category,
                                             bool* exist) {
  if (handle == nullptr || category == nullptr || exist == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  *exist = 0;
  for (const char* val : info->app_info->GetCategory()) {
    if (val == nullptr)
      continue;

    if (strcasecmp(val, category) == 0) {
      *exist = 1;
      break;
    }
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_ui_gadget(pkgmgrinfo_appinfo_h handle,
                                        bool* ui_gadget) {
  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info == nullptr || info->app_info == nullptr || ui_gadget == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  const char* tmp = info->app_info->GetUiGadget();
  *ui_gadget = GetBoolValue(tmp ? tmp : "false");
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_support_disable(pkgmgrinfo_appinfo_h handle,
                                              bool* support_disable) {
  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info == nullptr || info->app_info == nullptr ||
      support_disable == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  *support_disable = GetBoolValue(info->app_info->GetSupportDisable());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_removable(pkgmgrinfo_appinfo_h handle,
                                        bool* removable) {
  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info == nullptr || info->app_info == nullptr || removable == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  *removable = GetBoolValue(info->app_info->GetRemovable());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_system(pkgmgrinfo_appinfo_h handle,
                                     bool* system) {
  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info == nullptr || info->app_info == nullptr || system == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  *system = GetBoolValue(info->app_info->GetPackageSystem());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_disabled(pkgmgrinfo_appinfo_h handle,
                                       bool* disabled) {
  if (handle == nullptr || disabled == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetIsDisabled() == nullptr)
    return PMINFO_R_ERROR;

  *disabled = GetBoolValue(info->app_info->GetIsDisabled());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_global(pkgmgrinfo_appinfo_h handle,
                                     bool* global) {
  if (handle == nullptr || global == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr || info->app_info->GetForAllUsers() == nullptr)
    return PMINFO_R_ERROR;

  *global = GetBoolValue(info->app_info->GetForAllUsers());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_splash_screen_display(
    pkgmgrinfo_appinfo_h handle,
    bool* splash_screen_display) {
  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info == nullptr || splash_screen_display == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (info->app_info == nullptr ||
      info->app_info->GetSplashScreenDisplay() == nullptr)
    return PMINFO_R_ERROR;

  *splash_screen_display =
      GetBoolValue(info->app_info->GetSplashScreenDisplay());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_setup_appid(pkgmgrinfo_appinfo_h handle,
                                           char** setup_appid) {
  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info == nullptr || setup_appid == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (info->app_info == nullptr || info->app_info->GetSetupAppId() == nullptr)
    return PMINFO_R_ERROR;

  *setup_appid = const_cast<char*>(info->app_info->GetSetupAppId());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_support_ambient(pkgmgrinfo_appinfo_h handle,
                                              bool* support_ambient) {
  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info == nullptr || support_ambient == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (info->app_info == nullptr ||
      info->app_info->GetSupportAmbient() == nullptr)
    return PMINFO_R_ERROR;

  *support_ambient = GetBoolValue(info->app_info->GetSupportAmbient());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_light_user_switch_mode(
    pkgmgrinfo_appinfo_h handle,
    char** mode) {
  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info == nullptr || mode == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (info->app_info == nullptr ||
      info->app_info->GetLightUserSwitchMode() == nullptr)
    return PMINFO_R_ERROR;

  *mode = const_cast<char*>(info->app_info->GetLightUserSwitchMode());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_destroy_appinfo(pkgmgrinfo_appinfo_h handle) {
  if (handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  CleanUpAppInfo(info);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_filter_create(pkgmgrinfo_appinfo_filter_h* handle) {
  return pkgmgrinfo_pkginfo_filter_create(handle);
}

API int pkgmgrinfo_appinfo_filter_destroy(pkgmgrinfo_appinfo_filter_h handle) {
  return pkgmgrinfo_pkginfo_filter_destroy(handle);
}

static gint __compare_func(gconstpointer data1, gconstpointer data2) {
  const pkgmgrinfo_node_x* node1 =
      reinterpret_cast<const pkgmgrinfo_node_x*>(data1);
  const pkgmgrinfo_node_x* node2 =
      reinterpret_cast<const pkgmgrinfo_node_x*>(data2);
  if (node1->prop == node2->prop)
    return 0;

  if (node1->prop > node2->prop)
    return 1;

  return -1;
}

API int pkgmgrinfo_appinfo_filter_add_int(pkgmgrinfo_appinfo_filter_h handle,
                                          const char* property,
                                          const int value) {
  if (handle == nullptr || property == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int prop = _pminfo_appinfo_convert_to_prop_int(property);
  if (prop < E_PMINFO_APPINFO_PROP_APP_MIN_INT ||
      prop > E_PMINFO_APPINFO_PROP_APP_MAX_INT) {
    _LOGE("Invalid Integer Property");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_node_x* node =
      (pkgmgrinfo_node_x*)calloc(1, sizeof(pkgmgrinfo_node_x));
  if (node == nullptr) {
    _LOGE("Out of memory!!!");
    return PMINFO_R_ERROR;
  }

  char* val = strdup(std::to_string(value).c_str());
  if (val == nullptr) {
    _LOGE("Out of memory");
    free(node);
    node = nullptr;
    return PMINFO_R_ERROR;
  }

  node->prop = prop;
  node->value = val;

  /*
   * If API is called multiple times for same property,
   * we should override the previous values.
   * Last value set will be used for filtering.
   */
  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  GSList* link = g_slist_find_custom(filter->list, node, __compare_func);
  if (link) {
    _pkgmgrinfo_node_destroy(reinterpret_cast<pkgmgrinfo_node_x*>(link->data));
    filter->list = g_slist_delete_link(filter->list, link);
  }

  filter->list = g_slist_append(filter->list, node);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_filter_add_bool(pkgmgrinfo_appinfo_filter_h handle,
                                           const char* property,
                                           const bool value) {
  if (handle == nullptr || property == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int prop = _pminfo_appinfo_convert_to_prop_bool(property);
  if (prop < E_PMINFO_APPINFO_PROP_APP_MIN_BOOL ||
      prop > E_PMINFO_APPINFO_PROP_APP_MAX_BOOL) {
    _LOGE("Invalid Boolean Property");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_node_x* node = reinterpret_cast<pkgmgrinfo_node_x*>(
      calloc(1, sizeof(pkgmgrinfo_node_x)));
  if (node == nullptr) {
    _LOGE("Out of memory!!!");
    return PMINFO_R_ERROR;
  }

  char* val = strdup(value ? "true" : "false");
  if (val == nullptr) {
    _LOGE("Out of memory");
    free(node);
    return PMINFO_R_ERROR;
  }

  node->prop = prop;
  node->value = val;

  /*
   * If API is called multiple times for same property,
   * we should override the previous values.
   * Last value set will be used for filtering.
   */
  pkgmgrinfo_filter_x* filter = (pkgmgrinfo_filter_x*)handle;
  GSList* link = g_slist_find_custom(filter->list, node, __compare_func);
  if (link) {
    _pkgmgrinfo_node_destroy(reinterpret_cast<pkgmgrinfo_node_x*>(link->data));
    filter->list = g_slist_delete_link(filter->list, link);
  }

  filter->list = g_slist_append(filter->list, node);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_filter_add_string(pkgmgrinfo_appinfo_filter_h handle,
                                             const char* property,
                                             const char* value) {
  if (handle == nullptr || property == nullptr || value == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int prop = _pminfo_appinfo_convert_to_prop_str(property);
  if (prop < E_PMINFO_APPINFO_PROP_APP_MIN_STR ||
      prop > E_PMINFO_APPINFO_PROP_APP_MAX_STR) {
    _LOGE("Invalid String Property");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_filter_x* filter = (pkgmgrinfo_filter_x*)handle;
  pkgmgrinfo_node_x* node = reinterpret_cast<pkgmgrinfo_node_x*>(
      calloc(1, sizeof(pkgmgrinfo_node_x)));
  if (node == nullptr) {
    _LOGE("Out of memory!!!");
    return PMINFO_R_ERROR;
  }

  node->prop = prop;
  switch (prop) {
    case E_PMINFO_APPINFO_PROP_APP_COMPONENT: {
      node->value = strdup(value);
      GSList* link = g_slist_find_custom(filter->list, node, __compare_func);
      if (link) {
        _pkgmgrinfo_node_destroy(
            reinterpret_cast<pkgmgrinfo_node_x*>(link->data));
        filter->list = g_slist_delete_link(filter->list, link);
      }
      filter->list = g_slist_append(filter->list, node);
      break;
    }
    case E_PMINFO_APPINFO_PROP_APP_CATEGORY: {
      GSList* link = g_slist_find_custom(filter->list, node, __compare_func);
      if (link) {
        pkgmgrinfo_node_x* ptr =
            reinterpret_cast<pkgmgrinfo_node_x*>(link->data);
        _LOGI("Previous value is %s", ptr->value);
        std::string temp = std::string(ptr->value) + "," + std::string(value);
        _pkgmgrinfo_node_destroy(ptr);

        filter->list = g_slist_delete_link(filter->list, link);
        _LOGI("New value is %s", temp.c_str());
        node->value = strdup(temp.c_str());
        filter->list = g_slist_append(filter->list, node);
      } else {
        _LOGI("First value is %s", value);
        node->value = strdup(value);
        filter->list = g_slist_append(filter->list, node);
      }
      break;
    }
    default: {
      node->value = strdup(value);
      GSList* link = g_slist_find_custom(filter->list, node, __compare_func);
      if (link) {
        _pkgmgrinfo_node_destroy(
            reinterpret_cast<pkgmgrinfo_node_x*>(link->data));
        filter->list = g_slist_delete_link(filter->list, link);
      }
      filter->list = g_slist_append(filter->list, node);
      break;
    }
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_usr_filter_count(pkgmgrinfo_appinfo_filter_h handle,
                                            int* count,
                                            uid_t uid) {
  if (handle == nullptr || count == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  if (CheckDisableFilterExist(filter, E_APPINFO_DISABLE_TYPE_APP) == false) {
    if (pkgmgrinfo_appinfo_filter_add_bool(
            handle, PMINFO_APPINFO_PROP_APP_DISABLE, false))
      return PMINFO_R_ERROR;
  }

  if (CheckDisableFilterExist(filter, E_APPINFO_DISABLE_TYPE_PKG) == false) {
    if (pkgmgrinfo_appinfo_filter_add_bool(
            handle, PMINFO_APPINFO_PROP_PKG_DISABLE, false))
      return PMINFO_R_ERROR;
  }

  std::list<pc::AppInfoHandle> list;

  int ret;
  pc::socket::SocketActivator::ActivateServer();
  if (!_need_db_access()) {
    LOGI("Read from ShmAppReader start");
    ps::ShmAppReader reader(uid);
    ret =
        reader.GetHandles(reinterpret_cast<pkgmgrinfo_filter_x*>(filter), list);
    LOGI("Read from ShmAppReader end, list size(%zu)", list.size());
    if (ret != PMINFO_R_OK) {
      ret = _appinfo_get_applications(
          uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
          PMINFO_APPINFO_GET_ALL, &list);
    }
  } else {
    ret = _appinfo_get_applications(
        uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
        PMINFO_APPINFO_GET_ALL, &list);
  }

  if (ret == PMINFO_R_ERROR)
    return ret;

  *count = list.size();
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_filter_count(pkgmgrinfo_appinfo_filter_h handle,
                                        int* count) {
  return pkgmgrinfo_appinfo_usr_filter_count(handle, count, _getuid());
}

API int pkgmgrinfo_appinfo_usr_filter_foreach_appinfo(
    pkgmgrinfo_appinfo_filter_h handle,
    pkgmgrinfo_app_list_cb app_cb,
    void* user_data,
    uid_t uid) {
  if (handle == nullptr || app_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  if (!CheckDisableFilterExist(filter, E_APPINFO_DISABLE_TYPE_APP)) {
    if (pkgmgrinfo_appinfo_filter_add_bool(
            handle, PMINFO_APPINFO_PROP_APP_DISABLE, false))
      return PMINFO_R_ERROR;
  }

  if (!CheckDisableFilterExist(filter, E_APPINFO_DISABLE_TYPE_PKG)) {
    if (pkgmgrinfo_appinfo_filter_add_bool(
            handle, PMINFO_APPINFO_PROP_PKG_DISABLE, false))
      return PMINFO_R_ERROR;
  }

  return _appinfo_get_filtered_foreach_appinfo(
      uid, filter, PMINFO_APPINFO_GET_ALL, app_cb, user_data);
}

API int pkgmgrinfo_appinfo_filter_foreach_appinfo(
    pkgmgrinfo_appinfo_filter_h handle,
    pkgmgrinfo_app_list_cb app_cb,
    void* user_data) {
  return pkgmgrinfo_appinfo_usr_filter_foreach_appinfo(handle, app_cb,
                                                       user_data, _getuid());
}

API int pkgmgrinfo_appinfo_metadata_filter_create(
    pkgmgrinfo_appinfo_metadata_filter_h* handle) {
  return pkgmgrinfo_pkginfo_filter_create(handle);
}

API int pkgmgrinfo_appinfo_metadata_filter_destroy(
    pkgmgrinfo_appinfo_metadata_filter_h handle) {
  return pkgmgrinfo_pkginfo_filter_destroy(handle);
}

API int pkgmgrinfo_appinfo_metadata_filter_add(
    pkgmgrinfo_appinfo_metadata_filter_h handle,
    const char* key,
    const char* value) {
  // value can be nullptr.
  // In that case all apps with specified key should be displayed
  if (handle == nullptr || key == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_metadata_node_x* node =
      reinterpret_cast<pkgmgrinfo_metadata_node_x*>(
          calloc(1, sizeof(pkgmgrinfo_metadata_node_x)));
  if (node == nullptr) {
    LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  node->key = strdup(key);
  if (value && strlen(value))
    node->value = strdup(value);

  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  filter->list_metadata = g_slist_append(filter->list_metadata, node);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_usr_metadata_filter_foreach(
    pkgmgrinfo_appinfo_metadata_filter_h handle,
    pkgmgrinfo_app_list_cb app_cb,
    void* user_data,
    uid_t uid) {
  if (handle == nullptr || app_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  if (pkgmgrinfo_appinfo_filter_add_bool(
          filter, PMINFO_APPINFO_PROP_APP_DISABLE, false))
    return PMINFO_R_ERROR;

  if (pkgmgrinfo_appinfo_filter_add_bool(
          filter, PMINFO_APPINFO_PROP_PKG_DISABLE, false))
    return PMINFO_R_ERROR;

  return _appinfo_get_filtered_foreach_appinfo(
      uid, filter, PMINFO_APPINFO_GET_ALL, app_cb, user_data);
}

API int pkgmgrinfo_appinfo_metadata_filter_foreach(
    pkgmgrinfo_appinfo_metadata_filter_h handle,
    pkgmgrinfo_app_list_cb app_cb,
    void* user_data) {
  return pkgmgrinfo_appinfo_usr_metadata_filter_foreach(handle, app_cb,
                                                        user_data, _getuid());
}

API int pkgmgrinfo_appinfo_is_guestmode_visibility(pkgmgrinfo_appinfo_h handle,
                                                   bool* status) {
  if (handle == nullptr || status == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  *status = GetBoolValue(info->app_info->GetGuestModeVisibility());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_appcontrol_v2(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_control_list_cb_v2 appcontrol_func,
    void* user_data) {
  if (handle == nullptr || appcontrol_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto appcontrol : info->app_info->GetAppcontrol()) {
    if (!strcasecmp(appcontrol.Visibility(), "remote-only"))
      continue;

    if (appcontrol_func(appcontrol.Operation(), appcontrol.Uri(),
                        appcontrol.Mime(), appcontrol.Id(), user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_remote_appcontrol_v2(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_control_list_cb_v2 appcontrol_func,
    void* user_data) {
  if (handle == nullptr || appcontrol_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto appcontrol : info->app_info->GetAppcontrol()) {
    if (!strcasecmp(appcontrol.Visibility(), "local-only"))
      continue;

    if (appcontrol_func(appcontrol.Operation(), appcontrol.Uri(),
                        appcontrol.Mime(), appcontrol.Id(), user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_appcontrol_v3(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_control_list_cb_v3 appcontrol_func,
    void* user_data) {
  if (handle == nullptr || appcontrol_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto appcontrol : info->app_info->GetAppcontrol()) {
    if (!strcasecmp(appcontrol.Visibility(), "remote-only"))
      continue;

    if (appcontrol_func((void*)&appcontrol, user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_remote_appcontrol_v3(
    pkgmgrinfo_appinfo_h handle,
    pkgmgrinfo_app_control_list_cb_v3 appcontrol_func,
    void* user_data) {
  if (handle == nullptr || appcontrol_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto appcontrol : info->app_info->GetAppcontrol()) {
    if (!strcasecmp(appcontrol.Visibility(), "local-only"))
      continue;

    if (appcontrol_func((void*)&appcontrol, user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_appcontrol_get_operation(
    pkgmgrinfo_appinfo_app_control_h handle,
    const char** operation) {
  pc::Appcontrol* app_control = reinterpret_cast<pc::Appcontrol*>(handle);
  if (app_control == nullptr || operation == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (app_control->Operation() == nullptr)
    return PMINFO_R_ENOENT;

  *operation = app_control->Operation();
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_appcontrol_get_uri(
    pkgmgrinfo_appinfo_app_control_h handle,
    const char** uri) {
  pc::Appcontrol* app_control = reinterpret_cast<pc::Appcontrol*>(handle);
  if (app_control == nullptr || uri == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (app_control->Uri() == nullptr)
    return PMINFO_R_ENOENT;

  *uri = app_control->Uri();
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_appcontrol_get_mime(
    pkgmgrinfo_appinfo_app_control_h handle,
    const char** mime) {
  pc::Appcontrol* app_control = reinterpret_cast<pc::Appcontrol*>(handle);
  if (app_control == nullptr || mime == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (app_control->Mime() == nullptr)
    return PMINFO_R_ENOENT;

  *mime = app_control->Mime();
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_appcontrol_get_id(
    pkgmgrinfo_appinfo_app_control_h handle,
    const char** id) {
  pc::Appcontrol* app_control = reinterpret_cast<pc::Appcontrol*>(handle);
  if (app_control == nullptr || id == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (app_control->Id() == nullptr)
    return PMINFO_R_ENOENT;

  *id = app_control->Id();
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_appcontrol_foreach_privilege(
    pkgmgrinfo_appinfo_app_control_h handle,
    pkgmgrinfo_pkg_privilege_list_cb privilege_func,
    void* user_data) {
  pc::Appcontrol* app_control = reinterpret_cast<pc::Appcontrol*>(handle);
  if (app_control == nullptr || privilege_func == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  for (auto priv : app_control->Privileges()) {
    if (privilege_func(priv, user_data) != 0)
      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_to_parcel(pkgmgrinfo_appinfo_h handle,
                                     parcel_h* parcel) {
  if (handle == nullptr || parcel == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  // ad-hoc, to handle architecture issue (32 vs 64, BE vs LE)
  // we should send all integers in parcel API (not burst)
  constexpr uint32_t metadata_size = 4;
  uint32_t metadata[metadata_size];
  metadata[0] = sizeof(void*);
  metadata[1] = sizeof(application_x);
  metadata[2] = static_cast<uint32_t>(info->app_component);
  metadata[3] = info->app_info->GetDataSize();

  parcel_h result;
  if (parcel_create(&result) != PARCEL_ERROR_NONE) {
    _LOGE("parcel_create fail");
    return PMINFO_R_ERROR;
  }

  for (uint32_t i = 0; i < metadata_size; i++) {
    if (parcel_write_uint32(result, static_cast<uint32_t>(metadata[i])) !=
        PARCEL_ERROR_NONE) {
      _LOGE("Failed to write metadata");
      parcel_destroy(result);
      return PMINFO_R_ERROR;
    }
  }

  uint32_t pure_data_size =
      info->app_info->GetDataSize() - sizeof(application_x);
  int ret =
      parcel_burst_write(result, info->app_info->GetData(), pure_data_size);
  if (ret != PARCEL_ERROR_NONE) {
    _LOGE("Failed to write pkginfo data");
    parcel_destroy(result);
    return PMINFO_R_ERROR;
  }

  constexpr int n_item = sizeof(application_x) / (sizeof(void*));
  void** appx = reinterpret_cast<void**>(
      const_cast<uint8_t*>(info->app_info->GetData() + pure_data_size));

  for (int i = 0; i < n_item; i++) {
    if (parcel_write_int32(result, GPOINTER_TO_INT(appx[i])) !=
        PARCEL_ERROR_NONE) {
      _LOGE("Failed to write appinfo data");
      parcel_destroy(result);
      return PMINFO_R_ERROR;
    }
  }

  *parcel = result;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_from_parcel(parcel_h parcel,
                                       pkgmgrinfo_appinfo_h* handle) {
  if (parcel == nullptr || handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  constexpr uint32_t metadata_size = 4;
  uint32_t metadata[metadata_size];
  for (uint32_t i = 0; i < metadata_size; i++) {
    if (parcel_read_uint32(parcel, &metadata[i]) != PARCEL_ERROR_NONE) {
      _LOGE("Failed to write metadata");
      return PMINFO_R_ERROR;
    }
  }

  // ad-hoc, to handle architecture issue (32 vs 64, BE vs LE)
  // metadata[0] : creator's ptr size
  // metadata[1] : creator's application_x size
  // metadata[2] : creator's app_component
  // metadata[3] : size of following data
  uint32_t data_size = metadata[3] - metadata[1] + sizeof(application_x);
  uint32_t pure_data_size = metadata[3] - metadata[1];

  uint8_t* data =
      reinterpret_cast<uint8_t*>(calloc(data_size, sizeof(uint8_t)));
  if (data == nullptr) {
    _LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  int ret = parcel_burst_read(parcel, data, metadata[3] - metadata[1]);
  if (ret != PARCEL_ERROR_NONE) {
    _LOGE("Failed to read data data");
    free(data);
    return PMINFO_R_ERROR;
  }

  // ad-hoc, to handle architecture issue (32 vs 64, BE vs LE)
  constexpr int appx_item_num = sizeof(application_x) / (sizeof(void*));
  void** appx = reinterpret_cast<void**>(data + pure_data_size);
  for (int i = 0; i < appx_item_num; i++) {
    int32_t value = 0;
    if (parcel_read_int32(parcel, &value) != PARCEL_ERROR_NONE) {
      _LOGE("Failed to read pkginfo data");
      free(data);
      return PMINFO_R_ERROR;
    }

    if constexpr (sizeof(void*) == 4)
      appx[i] = reinterpret_cast<void*>(value);
    else
      appx[i] = reinterpret_cast<void*>(static_cast<int64_t>(value));
  }

  pkgmgr_appinfo_x* result =
      reinterpret_cast<pkgmgr_appinfo_x*>(calloc(1, sizeof(pkgmgr_appinfo_x)));
  if (result == nullptr) {
    _LOGE("Out of memory");
    free(data);
    return PMINFO_R_ERROR;
  }

  result->app_info = new (std::nothrow) pc::AppInfoHandle(data, data_size);
  if (result->app_info == nullptr) {
    _LOGE("Out of memory");
    free(data);
    CleanUpAppInfo(result);
    return PMINFO_R_ERROR;
  }

  result->app_component = static_cast<pkgmgrinfo_app_component>(metadata[2]);
  result->package = strdup(result->app_info->GetPackage());
  if (result->package == nullptr) {
    _LOGE("Out of memory");
    CleanUpAppInfo(result);
    return PMINFO_R_ERROR;
  }

  *handle = result;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_light_user_supported(pkgmgrinfo_appinfo_h handle,
                                                   bool* supported) {
  if (handle == nullptr || supported == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_appinfo_x* info = reinterpret_cast<pkgmgr_appinfo_x*>(handle);
  if (info->app_info == nullptr ||
      info->app_info->GetLightUserSwitchMode() == nullptr)
    return PMINFO_R_ERROR;

  *supported = strcasecmp(info->app_info->GetLightUserSwitchMode(), "default")
                   ? true
                   : false;
  return PMINFO_R_OK;
}
