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
#include "parcel_utils.hh"

#include <cstdio>
#include <iostream>

#include "pkgmgr-info.h"
#include "pkgmgr_info_handle.hh"
#include "pkgmgrinfo_basic.h"

bool IS_STR_EQ(const char* a, const char* b) {
  if (a == nullptr && b == nullptr) return true;
  if (a == nullptr || b == nullptr) return false;
  return strcmp(a, b) == 0;
}

#define STR_EQ(str_a, str_b)                                                \
  do {                                                                      \
    if (!IS_STR_EQ(str_a, str_b)) {                                         \
      std::cout << #str_a << "(" << str_a << ") is not equal to " << #str_b \
                << "(" << str_b << ")" << std::endl;                        \
      return false;                                                         \
    }                                                                       \
  } while (0);

#define INT_EQ(a, b)                                                        \
  do {                                                                      \
    if (a != b) {                                                           \
      std::cout << #a << "(" << a << ") is not equal to " << #b << "(" << b \
                << ")" << std::endl;                                        \
      return false;                                                         \
    }                                                                       \
  } while (0);

#define STRDUP_IF_NOT_NULL(x) x ? strdup(x) : nullptr

application_x* GetTestApplication(std::string appid) {
  application_x* application =
      reinterpret_cast<application_x*>(calloc(1, sizeof(application_x)));
  if (!application) return nullptr;
  std::unique_ptr<application_x, decltype(pkgmgrinfo_basic_free_application)*>
      application_auto(application, pkgmgrinfo_basic_free_application);

  application->appid = STRDUP_IF_NOT_NULL(appid.c_str());
  application->exec = STRDUP_IF_NOT_NULL("test_exec");
  application->nodisplay = STRDUP_IF_NOT_NULL("test_nodisplay");
  application->multiple = STRDUP_IF_NOT_NULL("test_multiple");
  application->taskmanage = STRDUP_IF_NOT_NULL("test_taskmanage");
  application->type = STRDUP_IF_NOT_NULL("test_type");
  application->hwacceleration = STRDUP_IF_NOT_NULL("test_hwacceleration");
  application->screenreader = STRDUP_IF_NOT_NULL("test_screenreader");
  application->mainapp = STRDUP_IF_NOT_NULL("test_mainapp");
  application->package = STRDUP_IF_NOT_NULL("test_package");
  application->recentimage = STRDUP_IF_NOT_NULL("test_recentimage");
  application->launchcondition = STRDUP_IF_NOT_NULL("test_launchcondition");
  application->indicatordisplay = STRDUP_IF_NOT_NULL("test_indicatordisplay");
  application->portraitimg = STRDUP_IF_NOT_NULL("test_portraitimg");
  application->landscapeimg = STRDUP_IF_NOT_NULL("test_landscapeimg");
  application->guestmode_visibility =
      STRDUP_IF_NOT_NULL("test_guestmode_visibility");
  application->component = STRDUP_IF_NOT_NULL("test_component");
  application->permission_type = STRDUP_IF_NOT_NULL("test_permission_type");
  application->component_type = STRDUP_IF_NOT_NULL("test_component");
  application->preload = STRDUP_IF_NOT_NULL("test_preload");
  application->submode = STRDUP_IF_NOT_NULL("test_submode");
  application->submode_mainid = STRDUP_IF_NOT_NULL("test_submode_mainid");
  application->process_pool = STRDUP_IF_NOT_NULL("test_process_pool");
  application->installed_storage = STRDUP_IF_NOT_NULL("test_installed_storage");
  application->autorestart = STRDUP_IF_NOT_NULL("test_autorestart");
  application->onboot = STRDUP_IF_NOT_NULL("test_onboot");
  application->support_disable = STRDUP_IF_NOT_NULL("test_support_disable");
  application->ui_gadget = STRDUP_IF_NOT_NULL("test_ui_gadget");
  application->launch_mode = STRDUP_IF_NOT_NULL("test_launch_mode");
  application->support_ambient = STRDUP_IF_NOT_NULL("test_support_ambient");
  application->setup_appid = STRDUP_IF_NOT_NULL("test_setup_appid");
  application->package_type = STRDUP_IF_NOT_NULL("test_type");
  application->tep_name = STRDUP_IF_NOT_NULL("test_tep_name");
  application->zip_mount_file = STRDUP_IF_NOT_NULL("test_zip_mount_file");
  application->root_path = STRDUP_IF_NOT_NULL("test_root_path");
  application->api_version = STRDUP_IF_NOT_NULL("test_api_version");
  application->for_all_users = STRDUP_IF_NOT_NULL("false");
  application->is_disabled = STRDUP_IF_NOT_NULL("false");
  application->splash_screen_display =
      STRDUP_IF_NOT_NULL("test_splash_screen_display");
  application->external_path = STRDUP_IF_NOT_NULL("test_external_path");
  application->package_system = STRDUP_IF_NOT_NULL("test_system");
  application->removable = STRDUP_IF_NOT_NULL("test_removable");
  application->package_installed_time =
      STRDUP_IF_NOT_NULL("test_installed_time");
  application->support_mode = STRDUP_IF_NOT_NULL("test_support_mode");

  label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
  if (!label) return nullptr;
  label->lang = STRDUP_IF_NOT_NULL("test_lang");
  label->name = STRDUP_IF_NOT_NULL("test_name");
  label->text = STRDUP_IF_NOT_NULL("test_text");
  application->label = g_list_append(application->label, label);

  icon_x* icon = reinterpret_cast<icon_x*>(calloc(1, sizeof(icon_x)));
  if (!icon) return nullptr;
  icon->text = STRDUP_IF_NOT_NULL("test_text");
  icon->lang = STRDUP_IF_NOT_NULL("test_lang");
  icon->section = STRDUP_IF_NOT_NULL("test_section");
  icon->size = STRDUP_IF_NOT_NULL("test_size");
  icon->resolution = STRDUP_IF_NOT_NULL("test_resolution");
  icon->dpi = STRDUP_IF_NOT_NULL("ldpi");
  application->icon = g_list_append(application->icon, icon);

  application->category =
      g_list_append(application->category, STRDUP_IF_NOT_NULL("test_category"));

  metadata_x* metadata =
      reinterpret_cast<metadata_x*>(calloc(1, sizeof(metadata_x)));
  if (!metadata) return nullptr;
  metadata->key = STRDUP_IF_NOT_NULL("test_key");
  metadata->value = STRDUP_IF_NOT_NULL("test_value");
  application->metadata = g_list_append(application->metadata, metadata);

  datacontrol_x* datacontrol =
      reinterpret_cast<datacontrol_x*>(calloc(1, sizeof(datacontrol_x)));
  if (!datacontrol) return nullptr;
  datacontrol->providerid = STRDUP_IF_NOT_NULL(appid.c_str());
  datacontrol->access = STRDUP_IF_NOT_NULL("test_access");
  datacontrol->type = STRDUP_IF_NOT_NULL("test_type");
  datacontrol->trusted = STRDUP_IF_NOT_NULL("test_trusted");
  datacontrol->privileges =
      g_list_append(datacontrol->privileges,
                    STRDUP_IF_NOT_NULL("test_datacontrol_privilege"));
  application->datacontrol =
      g_list_append(application->datacontrol, datacontrol);

  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("enable"));
  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("media"));
  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("download"));
  application->background_category =
      g_list_prepend(application->background_category,
                     STRDUP_IF_NOT_NULL("background-network"));
  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("location"));
  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("sensor"));
  application->background_category =
      g_list_prepend(application->background_category,
                     STRDUP_IF_NOT_NULL("iot-communication"));
  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("system"));

  appcontrol_x* appcontrol =
      reinterpret_cast<appcontrol_x*>(calloc(1, sizeof(appcontrol_x)));
  if (!appcontrol) return nullptr;
  appcontrol->operation = STRDUP_IF_NOT_NULL("test_operation");
  appcontrol->uri = STRDUP_IF_NOT_NULL("test_uri");
  appcontrol->mime = STRDUP_IF_NOT_NULL("test_mime");
  appcontrol->visibility = STRDUP_IF_NOT_NULL("test_visibility");
  appcontrol->id = STRDUP_IF_NOT_NULL("test_id");
  appcontrol->privileges = g_list_append(
      appcontrol->privileges, STRDUP_IF_NOT_NULL("test_appcontrol_privilege"));
  application->appcontrol = g_list_append(application->appcontrol, appcontrol);

  splashscreen_x* splashscreen =
      reinterpret_cast<splashscreen_x*>(calloc(1, sizeof(splashscreen_x)));
  if (!splashscreen) return nullptr;
  splashscreen->src = STRDUP_IF_NOT_NULL("test_src");
  splashscreen->type = STRDUP_IF_NOT_NULL("ttest_type");
  splashscreen->dpi = STRDUP_IF_NOT_NULL("ldpi");
  splashscreen->orientation = STRDUP_IF_NOT_NULL("portrait");
  splashscreen->indicatordisplay =
      STRDUP_IF_NOT_NULL("indicatordisptest_indicatordisplay");
  splashscreen->operation = STRDUP_IF_NOT_NULL("operattest_operation");
  splashscreen->color_depth = STRDUP_IF_NOT_NULL("color_detest_color_depth");
  application->splashscreens =
      g_list_append(application->splashscreens, splashscreen);

  res_control_x* res_control =
      reinterpret_cast<res_control_x*>(calloc(1, sizeof(res_control_x)));
  if (!res_control) return nullptr;
  res_control->res_type = STRDUP_IF_NOT_NULL("test_res_type");
  res_control->min_res_version = STRDUP_IF_NOT_NULL("1.0.0");
  res_control->max_res_version = STRDUP_IF_NOT_NULL("2.0.0");
  res_control->auto_close = STRDUP_IF_NOT_NULL("true");
  application->res_control =
      g_list_append(application->res_control, res_control);

  return application_auto.release();
}

bool IsEqualApplicationExtraInfo(application_x* applicationA,
                                 application_x* applicationB) {
  for (GList *a = applicationA->label, *b = applicationB->label; a && b;
       a = a->next, b = b->next) {
    label_x* label_a = reinterpret_cast<label_x*>(a->data);
    label_x* label_b = reinterpret_cast<label_x*>(b->data);
    STR_EQ(label_a->name, label_b->name);
  }

  INT_EQ(g_list_length(applicationA->icon), g_list_length(applicationB->icon));
  for (GList *a = applicationA->icon, *b = applicationB->icon; a && b;
       a = a->next, b = b->next) {
    icon_x* icon_a = reinterpret_cast<icon_x*>(a->data);
    icon_x* icon_b = reinterpret_cast<icon_x*>(b->data);
    STR_EQ(icon_a->dpi, icon_b->dpi);
    STR_EQ(icon_a->resolution, icon_b->resolution);
    STR_EQ(icon_a->section, icon_b->section);
    STR_EQ(icon_a->size, icon_b->size);
  }

  INT_EQ(g_list_length(applicationA->datacontrol),
         g_list_length(applicationB->datacontrol));
  for (GList *a = applicationA->datacontrol, *b = applicationB->datacontrol;
       a && b; a = a->next, b = b->next) {
    datacontrol_x* datacontrol_a = reinterpret_cast<datacontrol_x*>(a->data);
    datacontrol_x* datacontrol_b = reinterpret_cast<datacontrol_x*>(b->data);
    STR_EQ(datacontrol_a->access, datacontrol_b->access);
    STR_EQ(datacontrol_a->providerid, datacontrol_b->providerid);
    STR_EQ(datacontrol_a->trusted, datacontrol_b->trusted);
    STR_EQ(datacontrol_a->type, datacontrol_b->type);
    INT_EQ(g_list_length(datacontrol_a->privileges),
           g_list_length(datacontrol_b->privileges));
    for (GList *a = datacontrol_a->privileges, *b = datacontrol_b->privileges;
         a && b; a = a->next, b = b->next) {
      char* privilege_a = reinterpret_cast<char*>(a->data);
      char* privilege_b = reinterpret_cast<char*>(b->data);
      STR_EQ(privilege_a, privilege_b);
    }
  }

  for (GList *a = applicationA->appcontrol, *b = applicationB->appcontrol;
       a && b; a = a->next, b = b->next) {
    appcontrol_x* appcontrol_a = reinterpret_cast<appcontrol_x*>(a->data);
    appcontrol_x* appcontrol_b = reinterpret_cast<appcontrol_x*>(b->data);
    for (GList *a = appcontrol_a->privileges, *b = appcontrol_b->privileges;
         a && b; a = a->next, b = b->next) {
      char* privilege_a = reinterpret_cast<char*>(a->data);
      char* privilege_b = reinterpret_cast<char*>(b->data);
      STR_EQ(privilege_a, privilege_b);
    }
  }

  return true;
}

bool IsEqualApplication(application_x* applicationA,
                        application_x* applicationB) {
  STR_EQ(applicationA->appid, applicationB->appid);
  STR_EQ(applicationA->exec, applicationB->exec);
  STR_EQ(applicationA->nodisplay, applicationB->nodisplay);
  STR_EQ(applicationA->multiple, applicationB->multiple);
  STR_EQ(applicationA->taskmanage, applicationB->taskmanage);
  STR_EQ(applicationA->type, applicationB->type);
  STR_EQ(applicationA->categories, applicationB->categories);
  STR_EQ(applicationA->extraid, applicationB->extraid);
  STR_EQ(applicationA->hwacceleration, applicationB->hwacceleration);
  STR_EQ(applicationA->screenreader, applicationB->screenreader);
  STR_EQ(applicationA->mainapp, applicationB->mainapp);
  STR_EQ(applicationA->package, applicationB->package);
  STR_EQ(applicationA->recentimage, applicationB->recentimage);
  STR_EQ(applicationA->launchcondition, applicationB->launchcondition);
  STR_EQ(applicationA->indicatordisplay, applicationB->indicatordisplay);
  STR_EQ(applicationA->portraitimg, applicationB->portraitimg);
  STR_EQ(applicationA->landscapeimg, applicationB->landscapeimg);
  STR_EQ(applicationA->effectimage_type, applicationB->effectimage_type);
  STR_EQ(applicationA->guestmode_visibility,
         applicationB->guestmode_visibility);
  STR_EQ(applicationA->component, applicationB->component);
  STR_EQ(applicationA->permission_type, applicationB->permission_type);
  STR_EQ(applicationA->component_type, applicationB->component_type);
  STR_EQ(applicationA->preload, applicationB->preload);
  STR_EQ(applicationA->submode, applicationB->submode);
  STR_EQ(applicationA->submode_mainid, applicationB->submode_mainid);
  STR_EQ(applicationA->process_pool, applicationB->process_pool);
  STR_EQ(applicationA->installed_storage, applicationB->installed_storage);
  STR_EQ(applicationA->autorestart, applicationB->autorestart);
  STR_EQ(applicationA->onboot, applicationB->onboot);
  STR_EQ(applicationA->support_disable, applicationB->support_disable);
  STR_EQ(applicationA->ui_gadget, applicationB->ui_gadget);
  STR_EQ(applicationA->launch_mode, applicationB->launch_mode);
  STR_EQ(applicationA->support_ambient, applicationB->support_ambient);
  STR_EQ(applicationA->setup_appid, applicationB->setup_appid);
  STR_EQ(applicationA->alias_appid, applicationB->alias_appid);
  STR_EQ(applicationA->effective_appid, applicationB->effective_appid);
  STR_EQ(applicationA->package_type, applicationB->package_type);
  STR_EQ(applicationA->tep_name, applicationB->tep_name);
  STR_EQ(applicationA->zip_mount_file, applicationB->zip_mount_file);
  STR_EQ(applicationA->root_path, applicationB->root_path);
  STR_EQ(applicationA->api_version, applicationB->api_version);
  STR_EQ(applicationA->for_all_users, applicationB->for_all_users);
  STR_EQ(applicationA->is_disabled, applicationB->is_disabled);
  STR_EQ(applicationA->splash_screen_display,
         applicationB->splash_screen_display);
  STR_EQ(applicationA->external_path, applicationB->external_path);
  STR_EQ(applicationA->package_system, applicationB->package_system);
  STR_EQ(applicationA->removable, applicationB->removable);
  STR_EQ(applicationA->package_installed_time,
         applicationB->package_installed_time);
  STR_EQ(applicationA->support_mode, applicationB->support_mode);

  INT_EQ(g_list_length(applicationA->label),
         g_list_length(applicationB->label));
  for (GList *a = applicationA->label, *b = applicationB->label; a && b;
       a = a->next, b = b->next) {
    label_x* label_a = reinterpret_cast<label_x*>(a->data);
    label_x* label_b = reinterpret_cast<label_x*>(b->data);
    STR_EQ(label_a->lang, label_b->lang);
    STR_EQ(label_a->text, label_b->text);
  }

  INT_EQ(g_list_length(applicationA->icon), g_list_length(applicationB->icon));
  for (GList *a = applicationA->icon, *b = applicationB->icon; a && b;
       a = a->next, b = b->next) {
    icon_x* icon_a = reinterpret_cast<icon_x*>(a->data);
    icon_x* icon_b = reinterpret_cast<icon_x*>(b->data);
    STR_EQ(icon_a->lang, icon_b->lang);
    STR_EQ(icon_a->text, icon_b->text);
  }

  INT_EQ(g_list_length(applicationA->image),
         g_list_length(applicationB->image));
  for (GList *a = applicationA->image, *b = applicationB->image; a && b;
       a = a->next, b = b->next) {
    image_x* image_a = reinterpret_cast<image_x*>(a->data);
    image_x* image_b = reinterpret_cast<image_x*>(b->data);
    STR_EQ(image_a->lang, image_b->lang);
    STR_EQ(image_a->section, image_b->section);
    STR_EQ(image_a->text, image_b->text);
  }

  INT_EQ(g_list_length(applicationA->category),
         g_list_length(applicationB->category));
  for (GList *a = applicationA->category, *b = applicationB->category; a && b;
       a = a->next, b = b->next) {
    char* category_a = reinterpret_cast<char*>(a->data);
    char* category_b = reinterpret_cast<char*>(b->data);
    STR_EQ(category_a, category_b);
  }

  INT_EQ(g_list_length(applicationA->metadata),
         g_list_length(applicationB->metadata));
  for (GList *a = applicationA->metadata, *b = applicationB->metadata; a && b;
       a = a->next, b = b->next) {
    metadata_x* metadata_a = reinterpret_cast<metadata_x*>(a->data);
    metadata_x* metadata_b = reinterpret_cast<metadata_x*>(b->data);
    STR_EQ(metadata_a->key, metadata_b->key);
    STR_EQ(metadata_a->value, metadata_b->value);
  }

  INT_EQ(g_list_length(applicationA->background_category),
         g_list_length(applicationB->background_category));
  for (GList *a = applicationA->background_category,
             *b = applicationB->background_category;
       a && b; a = a->next, b = b->next) {
    char* background_category_a = reinterpret_cast<char*>(a->data);
    char* background_category_b = reinterpret_cast<char*>(b->data);
    STR_EQ(background_category_a, background_category_b);
  }

  INT_EQ(g_list_length(applicationA->appcontrol),
         g_list_length(applicationB->appcontrol));
  for (GList *a = applicationA->appcontrol, *b = applicationB->appcontrol;
       a && b; a = a->next, b = b->next) {
    appcontrol_x* appcontrol_a = reinterpret_cast<appcontrol_x*>(a->data);
    appcontrol_x* appcontrol_b = reinterpret_cast<appcontrol_x*>(b->data);
    STR_EQ(appcontrol_a->id, appcontrol_b->id);
    STR_EQ(appcontrol_a->mime, appcontrol_b->mime);
    STR_EQ(appcontrol_a->operation, appcontrol_b->operation);
    STR_EQ(appcontrol_a->uri, appcontrol_b->uri);
    STR_EQ(appcontrol_a->visibility, appcontrol_b->visibility);
  }

  INT_EQ(g_list_length(applicationA->splashscreens),
         g_list_length(applicationB->splashscreens));
  for (GList *a = applicationA->splashscreens, *b = applicationB->splashscreens;
       a && b; a = a->next, b = b->next) {
    splashscreen_x* splashscreen_a = reinterpret_cast<splashscreen_x*>(a->data);
    splashscreen_x* splashscreen_b = reinterpret_cast<splashscreen_x*>(b->data);
    STR_EQ(splashscreen_a->color_depth, splashscreen_b->color_depth);
    STR_EQ(splashscreen_a->indicatordisplay, splashscreen_b->indicatordisplay);
    STR_EQ(splashscreen_a->operation, splashscreen_b->operation);
    STR_EQ(splashscreen_a->orientation, splashscreen_b->orientation);
    STR_EQ(splashscreen_a->src, splashscreen_b->src);
    STR_EQ(splashscreen_a->type, splashscreen_b->type);
  }

  return true;
}

bool IsEqualApplicationsStructure(
    const std::vector<std::shared_ptr<application_x>>& applicationsA,
    const std::vector<std::shared_ptr<application_x>>& applicationsB) {
  for (unsigned int i = 0; i < applicationsA.size(); ++i) {
    if (!IsEqualApplication(applicationsA[i].get(), applicationsB[i].get()))
      return false;
    if (!IsEqualApplicationExtraInfo(applicationsA[i].get(),
                                     applicationsB[i].get()))
      return false;
  }

  return true;
}

application_x* AppInfoHandleToApplicationX(
    const pkgmgr_common::AppInfoHandle& handle) {
  application_x* application;
  application =
      reinterpret_cast<application_x*>(calloc(1, sizeof(application_x)));
  if (!application) return nullptr;
  std::unique_ptr<application_x, decltype(pkgmgrinfo_basic_free_application)*>
      application_auto(application, pkgmgrinfo_basic_free_application);

  application->appid = STRDUP_IF_NOT_NULL(handle.GetAppId());
  application->exec = STRDUP_IF_NOT_NULL(handle.GetExec());
  application->nodisplay = STRDUP_IF_NOT_NULL(handle.GetNodisplay());
  application->multiple = STRDUP_IF_NOT_NULL(handle.GetMultiple());
  application->taskmanage = STRDUP_IF_NOT_NULL(handle.GetTaskManage());
  application->type = STRDUP_IF_NOT_NULL(handle.GetType());
  application->hwacceleration = STRDUP_IF_NOT_NULL(handle.GetHwAcceleration());
  application->screenreader = STRDUP_IF_NOT_NULL(handle.GetScreenReader());
  application->mainapp = STRDUP_IF_NOT_NULL(handle.GetMainApp());
  application->package = STRDUP_IF_NOT_NULL(handle.GetPackage());
  application->recentimage = STRDUP_IF_NOT_NULL(handle.GetRecentimage());
  application->launchcondition =
      STRDUP_IF_NOT_NULL(handle.GetLaunchCondition());
  application->indicatordisplay =
      STRDUP_IF_NOT_NULL(handle.GetIndicatorDisplay());
  application->portraitimg = STRDUP_IF_NOT_NULL(handle.GetPortraitImg());
  application->landscapeimg = STRDUP_IF_NOT_NULL(handle.GetLandscapeImg());
  application->guestmode_visibility =
      STRDUP_IF_NOT_NULL(handle.GetGuestModeVisibility());
  application->component = STRDUP_IF_NOT_NULL(handle.GetComponent());
  application->permission_type = STRDUP_IF_NOT_NULL(handle.GetPermissionType());
  application->component_type = STRDUP_IF_NOT_NULL(handle.GetComponentType());
  application->preload = STRDUP_IF_NOT_NULL(handle.GetPreload());
  application->submode = STRDUP_IF_NOT_NULL(handle.GetSubmode());
  application->submode_mainid = STRDUP_IF_NOT_NULL(handle.GetSubmodeMainId());
  application->process_pool = STRDUP_IF_NOT_NULL(handle.GetProcessPool());
  application->installed_storage =
      STRDUP_IF_NOT_NULL(handle.GetInstalledStorage());
  application->autorestart = STRDUP_IF_NOT_NULL(handle.GetAutoRestart());
  application->onboot = STRDUP_IF_NOT_NULL(handle.GetOnboot());
  application->support_disable = STRDUP_IF_NOT_NULL(handle.GetSupportDisable());
  application->ui_gadget = STRDUP_IF_NOT_NULL(handle.GetUiGadget());
  application->launch_mode = STRDUP_IF_NOT_NULL(handle.GetLaunchMode());
  application->support_ambient = STRDUP_IF_NOT_NULL(handle.GetSupportAmbient());
  application->setup_appid = STRDUP_IF_NOT_NULL(handle.GetSetupAppId());
  application->package_type = STRDUP_IF_NOT_NULL(handle.GetPackageType());
  application->tep_name = STRDUP_IF_NOT_NULL(handle.GetTepName());
  application->zip_mount_file = STRDUP_IF_NOT_NULL(handle.GetZipMountFile());
  application->root_path = STRDUP_IF_NOT_NULL(handle.GetRootPath());
  application->api_version = STRDUP_IF_NOT_NULL(handle.GetApiVersion());
  application->for_all_users = STRDUP_IF_NOT_NULL(handle.GetForAllUsers());
  application->is_disabled = STRDUP_IF_NOT_NULL(handle.GetIsDisabled());
  application->splash_screen_display =
      STRDUP_IF_NOT_NULL(handle.GetSplashScreenDisplay());
  application->external_path = STRDUP_IF_NOT_NULL(handle.GetExternalPath());
  application->package_system = STRDUP_IF_NOT_NULL(handle.GetPackageSystem());
  application->removable = STRDUP_IF_NOT_NULL(handle.GetRemovable());
  application->package_installed_time =
      STRDUP_IF_NOT_NULL(handle.GetPackageInstalledTime());
  application->support_mode = STRDUP_IF_NOT_NULL(handle.GetSupportMode());

  for (auto item : handle.GetLabel()) {
    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
    if (!label) return nullptr;
    label->lang = STRDUP_IF_NOT_NULL(item.Lang());
    label->name = STRDUP_IF_NOT_NULL(item.Name());
    label->text = STRDUP_IF_NOT_NULL(item.Text());
    application->label = g_list_append(application->label, label);
  }

  for (auto item : handle.GetIcon()) {
    icon_x* icon = reinterpret_cast<icon_x*>(calloc(1, sizeof(icon_x)));
    if (!icon) return nullptr;
    icon->text = STRDUP_IF_NOT_NULL(item.Text());
    icon->lang = STRDUP_IF_NOT_NULL(item.Lang());
    icon->section = STRDUP_IF_NOT_NULL(item.Section());
    icon->size = STRDUP_IF_NOT_NULL(item.Size());
    icon->resolution = STRDUP_IF_NOT_NULL(item.Resolution());
    icon->dpi = STRDUP_IF_NOT_NULL(item.Dpi());
    application->icon = g_list_append(application->icon, icon);
  }

  for (auto item : handle.GetCategory()) {
    application->category =
        g_list_append(application->category, STRDUP_IF_NOT_NULL(item));
  }

  for (auto item : handle.GetMetadata()) {
    metadata_x* metadata =
        reinterpret_cast<metadata_x*>(calloc(1, sizeof(metadata_x)));
    if (!metadata) return nullptr;
    metadata->key = STRDUP_IF_NOT_NULL(item.Key());
    metadata->value = STRDUP_IF_NOT_NULL(item.Value());
    application->metadata = g_list_append(application->metadata, metadata);
  }

  datacontrol_x* datacontrol =
      reinterpret_cast<datacontrol_x*>(calloc(1, sizeof(datacontrol_x)));
  if (!datacontrol) return nullptr;
  datacontrol->providerid = STRDUP_IF_NOT_NULL(handle.GetAppId());
  datacontrol->access = STRDUP_IF_NOT_NULL("test_access");
  datacontrol->type = STRDUP_IF_NOT_NULL("test_type");
  datacontrol->trusted = STRDUP_IF_NOT_NULL("test_trusted");
  datacontrol->privileges =
      g_list_append(datacontrol->privileges,
                    STRDUP_IF_NOT_NULL("test_datacontrol_privilege"));
  application->datacontrol =
      g_list_append(application->datacontrol, datacontrol);

  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("enable"));
  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("media"));
  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("download"));
  application->background_category =
      g_list_prepend(application->background_category,
                     STRDUP_IF_NOT_NULL("background-network"));
  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("location"));
  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("sensor"));
  application->background_category =
      g_list_prepend(application->background_category,
                     STRDUP_IF_NOT_NULL("iot-communication"));
  application->background_category = g_list_prepend(
      application->background_category, STRDUP_IF_NOT_NULL("system"));

  for (auto item : handle.GetAppcontrol()) {
    appcontrol_x* appcontrol =
        reinterpret_cast<appcontrol_x*>(calloc(1, sizeof(appcontrol_x)));
    if (!appcontrol) return nullptr;
    appcontrol->operation = STRDUP_IF_NOT_NULL(item.Operation());
    appcontrol->uri = STRDUP_IF_NOT_NULL(item.Uri());
    appcontrol->mime = STRDUP_IF_NOT_NULL(item.Mime());
    appcontrol->visibility = STRDUP_IF_NOT_NULL(item.Visibility());
    appcontrol->id = STRDUP_IF_NOT_NULL(item.Id());
    for (auto priv : item.Privileges())
      appcontrol->privileges =
          g_list_append(appcontrol->privileges, STRDUP_IF_NOT_NULL(priv));
    application->appcontrol =
        g_list_append(application->appcontrol, appcontrol);
  }

  for (auto item : handle.GetSplashscreens()) {
    splashscreen_x* splashscreen =
        reinterpret_cast<splashscreen_x*>(calloc(1, sizeof(splashscreen_x)));
    if (!splashscreen) return nullptr;
    splashscreen->src = STRDUP_IF_NOT_NULL(item.Src());
    splashscreen->type = STRDUP_IF_NOT_NULL(item.Type());
    splashscreen->dpi = STRDUP_IF_NOT_NULL(item.Dpi());
    splashscreen->orientation = STRDUP_IF_NOT_NULL(item.Orientation());
    splashscreen->indicatordisplay =
        STRDUP_IF_NOT_NULL(item.Indicatordisplay());
    splashscreen->operation = STRDUP_IF_NOT_NULL(item.Operation());
    splashscreen->color_depth = STRDUP_IF_NOT_NULL(item.ColorDepth());
    application->splashscreens =
        g_list_append(application->splashscreens, splashscreen);
  }

  for (auto item : handle.GetResControl()) {
    res_control_x* res_control =
        reinterpret_cast<res_control_x*>(calloc(1, sizeof(res_control_x)));
    if (!res_control) return nullptr;
    res_control->res_type = STRDUP_IF_NOT_NULL(item.ResType());
    res_control->min_res_version = STRDUP_IF_NOT_NULL(item.MinResVersion());
    res_control->max_res_version = STRDUP_IF_NOT_NULL(item.MaxResVersion());
    res_control->auto_close = STRDUP_IF_NOT_NULL(item.AutoClose());
    application->res_control =
        g_list_append(application->res_control, res_control);
  }

  return application_auto.release();
}

bool IsEqualApplicationsInfo(
    const std::vector<pkgmgr_common::AppInfoHandle>& applicationsA,
    const std::vector<std::shared_ptr<application_x>>& applicationsB) {
  for (unsigned int i = 0; i < applicationsA.size(); ++i) {
    std::unique_ptr<application_x, decltype(pkgmgrinfo_basic_free_application)*>
        ptr(AppInfoHandleToApplicationX(applicationsA[i]),
            pkgmgrinfo_basic_free_application);
    if (!IsEqualApplication(ptr.get(), applicationsB[i].get())) return false;
  }

  return true;
}

package_x* GetTestPackage(std::string pkgid) {
  package_x* package;
  package = reinterpret_cast<package_x*>(calloc(1, sizeof(package_x)));
  if (!package) return nullptr;
  std::unique_ptr<package_x, decltype(pkgmgrinfo_basic_free_package)*>
      package_auto(package, pkgmgrinfo_basic_free_package);

  package->for_all_users = STRDUP_IF_NOT_NULL("false");
  package->package = STRDUP_IF_NOT_NULL(pkgid.c_str());
  package->version = STRDUP_IF_NOT_NULL("test_version");
  package->installlocation = STRDUP_IF_NOT_NULL("test_installlocation");
  package->ns = STRDUP_IF_NOT_NULL("test_ns");
  package->removable = STRDUP_IF_NOT_NULL("test_removable");
  package->preload = STRDUP_IF_NOT_NULL("test_preload");
  package->readonly = STRDUP_IF_NOT_NULL("test_readonly");
  package->update = STRDUP_IF_NOT_NULL("test_update");
  package->appsetting = STRDUP_IF_NOT_NULL("test_appsetting");
  package->system = STRDUP_IF_NOT_NULL("test_system");
  package->type = STRDUP_IF_NOT_NULL("test_type");
  package->package_size = STRDUP_IF_NOT_NULL("test_package_size");
  package->installed_time = STRDUP_IF_NOT_NULL("test_installed_time");
  package->installed_storage = STRDUP_IF_NOT_NULL("test_installed_storage");
  package->storeclient_id = STRDUP_IF_NOT_NULL("test_storeclient_id");
  package->mainapp_id = STRDUP_IF_NOT_NULL("test_mainapp_id");
  package->package_url = STRDUP_IF_NOT_NULL("test_package_url");
  package->root_path = STRDUP_IF_NOT_NULL("test_root_path");
  package->csc_path = STRDUP_IF_NOT_NULL("test_csc_path");
  package->nodisplay_setting = STRDUP_IF_NOT_NULL("test_nodisplay_setting");
  package->support_mode = STRDUP_IF_NOT_NULL("test_support_mode");
  package->support_disable = STRDUP_IF_NOT_NULL("test_support_disable");
  package->api_version = STRDUP_IF_NOT_NULL("test_api_version");
  package->tep_name = STRDUP_IF_NOT_NULL("test_tep_name");
  package->zip_mount_file = STRDUP_IF_NOT_NULL("test_zip_mount_file");
  package->backend_installer = STRDUP_IF_NOT_NULL("test_backend_installer");
  package->external_path = STRDUP_IF_NOT_NULL("test_external_path");
  package->use_system_certs = STRDUP_IF_NOT_NULL("test_use_system_certs");
  package->res_type = STRDUP_IF_NOT_NULL("test_res_type");
  package->res_version = STRDUP_IF_NOT_NULL("test_res_version");
  package->lib = STRDUP_IF_NOT_NULL("false");
  package->light_user_switch_mode = STRDUP_IF_NOT_NULL("default");
  package->first_installed_time =
      STRDUP_IF_NOT_NULL("test_first_installed_time");

  icon_x* icon = reinterpret_cast<icon_x*>(calloc(1, sizeof(icon_x)));
  if (!icon) return nullptr;
  icon->text = STRDUP_IF_NOT_NULL("test_text");
  icon->lang = STRDUP_IF_NOT_NULL("test_lang");
  icon->section = STRDUP_IF_NOT_NULL("test_section");
  icon->size = STRDUP_IF_NOT_NULL("test_size");
  icon->resolution = STRDUP_IF_NOT_NULL("test_resolution");
  icon->dpi = STRDUP_IF_NOT_NULL("ldpi");
  package->icon = g_list_append(package->icon, icon);

  label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
  if (!label) return nullptr;
  label->lang = STRDUP_IF_NOT_NULL("test_lang");
  label->name = STRDUP_IF_NOT_NULL("test_name");
  label->text = STRDUP_IF_NOT_NULL("test_text");
  package->label = g_list_append(package->label, label);

  author_x* author = reinterpret_cast<author_x*>(calloc(1, sizeof(author_x)));
  if (!author) return nullptr;
  author->email = STRDUP_IF_NOT_NULL("test_email");
  author->href = STRDUP_IF_NOT_NULL("test_href");
  author->text = STRDUP_IF_NOT_NULL("test_text");
  author->lang = STRDUP_IF_NOT_NULL("test_lang");

  package->author = g_list_append(package->author, author);

  description_x* description =
      reinterpret_cast<description_x*>(calloc(1, sizeof(description_x)));
  if (!description) return nullptr;
  description->name = STRDUP_IF_NOT_NULL("test_name");
  description->text = STRDUP_IF_NOT_NULL("test_text");
  description->lang = STRDUP_IF_NOT_NULL("test_lang");

  package->description = g_list_append(package->description, description);

  privilege_x* privilege =
      reinterpret_cast<privilege_x*>(calloc(1, sizeof(privilege_x)));
  if (!privilege) return nullptr;
  privilege->type = STRDUP_IF_NOT_NULL("test_type");
  privilege->value = STRDUP_IF_NOT_NULL("test_value");

  package->privileges = g_list_append(package->privileges, privilege);

  appdefined_privilege_x* appdefined_privilege =
      reinterpret_cast<appdefined_privilege_x*>(
          calloc(1, sizeof(appdefined_privilege_x)));
  if (!appdefined_privilege) return nullptr;
  appdefined_privilege->type = STRDUP_IF_NOT_NULL("test_type");
  appdefined_privilege->value = STRDUP_IF_NOT_NULL("test_value");
  appdefined_privilege->license = STRDUP_IF_NOT_NULL("test_license");

  package->appdefined_privileges =
      g_list_append(package->appdefined_privileges, appdefined_privilege);

  appdefined_privilege_x* provides_appdefined_privileges =
      reinterpret_cast<appdefined_privilege_x*>(
          calloc(1, sizeof(appdefined_privilege_x)));
  if (!provides_appdefined_privileges) return nullptr;
  provides_appdefined_privileges->type = STRDUP_IF_NOT_NULL("test_type");
  provides_appdefined_privileges->value = STRDUP_IF_NOT_NULL("test_value");
  provides_appdefined_privileges->license = STRDUP_IF_NOT_NULL("test_license");

  package->provides_appdefined_privileges = g_list_append(
      package->provides_appdefined_privileges, provides_appdefined_privileges);

  package->dependencies =
      g_list_append(package->dependencies, GetTestDepInfo(pkgid));

  plugin_x* plugin = reinterpret_cast<plugin_x*>(calloc(1, sizeof(plugin_x)));
  if (!plugin) return nullptr;
  plugin->pkgid = STRDUP_IF_NOT_NULL(pkgid.c_str());
  plugin->appid = STRDUP_IF_NOT_NULL("test_appid");
  plugin->plugin_type = STRDUP_IF_NOT_NULL("test_plugin_type");
  plugin->plugin_name = STRDUP_IF_NOT_NULL("test_plugin_name");

  package->plugin = g_list_append(package->plugin, plugin);

  res_allowed_package_x* allowed_package =
      reinterpret_cast<res_allowed_package_x*>(
          calloc(1, sizeof(res_allowed_package_x)));
  if (!allowed_package) return nullptr;
  allowed_package->allowed_package = STRDUP_IF_NOT_NULL("test_allowed_package");
  allowed_package->required_privileges =
      g_list_append(allowed_package->required_privileges,
                    STRDUP_IF_NOT_NULL("test_required_privilege1"));

  package->res_allowed_packages =
      g_list_append(package->res_allowed_packages, allowed_package);

  package->application =
      g_list_append(package->application, GetTestApplication("test_app1"));
  package->application =
      g_list_append(package->application, GetTestApplication("test_app2"));

  return package_auto.release();
}

package_x* GetUpdatedTestPackage(std::string pkgid) {
  auto package = GetTestPackage(pkgid);

  free(package->version);
  package->version = STRDUP_IF_NOT_NULL("2.0.0");

  return package;
}

bool IsEqualPackageExtraInfo(package_x* packageA, package_x* packageB) {
  STR_EQ(packageA->ns, packageB->ns);
  STR_EQ(packageA->backend_installer, packageB->backend_installer);
  STR_EQ(packageA->use_system_certs, packageB->use_system_certs);

  for (GList *a = packageA->icon, *b = packageB->icon; a && b;
       a = a->next, b = b->next) {
    icon_x* icon_a = reinterpret_cast<icon_x*>(a->data);
    icon_x* icon_b = reinterpret_cast<icon_x*>(b->data);
    STR_EQ(icon_a->dpi, icon_b->dpi);
    STR_EQ(icon_a->resolution, icon_b->resolution);
    STR_EQ(icon_a->section, icon_b->section);
    STR_EQ(icon_a->size, icon_b->size);
  }

  INT_EQ(g_list_length(packageA->label), g_list_length(packageB->label));
  for (GList *a = packageA->label, *b = packageB->label; a && b;
       a = a->next, b = b->next) {
    label_x* label_a = reinterpret_cast<label_x*>(a->data);
    label_x* label_b = reinterpret_cast<label_x*>(b->data);
    STR_EQ(label_a->name, label_b->name);
  }

  INT_EQ(g_list_length(packageA->author), g_list_length(packageB->author));
  for (GList *a = packageA->author, *b = packageB->author; a && b;
       a = a->next, b = b->next) {
    author_x* author_a = reinterpret_cast<author_x*>(a->data);
    author_x* author_b = reinterpret_cast<author_x*>(b->data);
    STR_EQ(author_a->email, author_b->email);
    STR_EQ(author_a->href, author_b->href);
    STR_EQ(author_a->lang, author_b->lang);
    STR_EQ(author_a->text, author_b->text);
  }

  INT_EQ(g_list_length(packageA->description),
         g_list_length(packageB->description));
  for (GList *a = packageA->description, *b = packageB->description; a && b;
       a = a->next, b = b->next) {
    description_x* description_a = reinterpret_cast<description_x*>(a->data);
    description_x* description_b = reinterpret_cast<description_x*>(b->data);
    STR_EQ(description_a->name, description_b->name);
  }

  INT_EQ(g_list_length(packageA->provides_appdefined_privileges),
         g_list_length(packageB->provides_appdefined_privileges));
  for (GList *a = packageA->provides_appdefined_privileges,
             *b = packageB->provides_appdefined_privileges;
       a && b; a = a->next, b = b->next) {
    appdefined_privilege_x* privilege_a =
        reinterpret_cast<appdefined_privilege_x*>(a->data);
    appdefined_privilege_x* privilege_b =
        reinterpret_cast<appdefined_privilege_x*>(b->data);
    STR_EQ(privilege_a->license, privilege_b->license);
    STR_EQ(privilege_a->type, privilege_b->type);
    STR_EQ(privilege_a->value, privilege_b->value);
  }

  INT_EQ(g_list_length(packageA->plugin), g_list_length(packageB->plugin));
  for (GList *a = packageA->plugin, *b = packageB->plugin; a && b;
       a = a->next, b = b->next) {
    plugin_x* plugin_a = reinterpret_cast<plugin_x*>(a->data);
    plugin_x* plugin_b = reinterpret_cast<plugin_x*>(b->data);
    STR_EQ(plugin_a->appid, plugin_b->appid);
    STR_EQ(plugin_a->pkgid, plugin_b->pkgid);
    STR_EQ(plugin_a->plugin_name, plugin_b->plugin_name);
    STR_EQ(plugin_a->plugin_type, plugin_b->plugin_type);
  }

  INT_EQ(g_list_length(packageA->application),
         g_list_length(packageB->application));
  for (GList *a = packageA->application, *b = packageB->application; a && b;
       a = a->next, b = b->next) {
    application_x* application_a = reinterpret_cast<application_x*>(a->data);
    application_x* application_b = reinterpret_cast<application_x*>(b->data);

    if (!IsEqualApplication(application_a, application_b)) return false;
    if (!IsEqualApplicationExtraInfo(application_a, application_b))
      return false;
  }

  return true;
}

bool IsEqualPackage(package_x* packageA, package_x* packageB) {
  STR_EQ(packageA->for_all_users, packageB->for_all_users);
  STR_EQ(packageA->package, packageB->package);
  STR_EQ(packageA->version, packageB->version);
  STR_EQ(packageA->installlocation, packageB->installlocation);
  STR_EQ(packageA->removable, packageB->removable);
  STR_EQ(packageA->preload, packageB->preload);
  STR_EQ(packageA->readonly, packageB->readonly);
  STR_EQ(packageA->update, packageB->update);
  STR_EQ(packageA->appsetting, packageB->appsetting);
  STR_EQ(packageA->system, packageB->system);
  STR_EQ(packageA->type, packageB->type);
  STR_EQ(packageA->package_size, packageB->package_size);
  STR_EQ(packageA->installed_time, packageB->installed_time);
  STR_EQ(packageA->installed_storage, packageB->installed_storage);
  STR_EQ(packageA->storeclient_id, packageB->storeclient_id);
  STR_EQ(packageA->mainapp_id, packageB->mainapp_id);
  STR_EQ(packageA->package_url, packageB->package_url);
  STR_EQ(packageA->root_path, packageB->root_path);
  STR_EQ(packageA->csc_path, packageB->csc_path);
  STR_EQ(packageA->nodisplay_setting, packageB->nodisplay_setting);
  STR_EQ(packageA->support_mode, packageB->support_mode);
  STR_EQ(packageA->support_disable, packageB->support_disable);
  STR_EQ(packageA->api_version, packageB->api_version);
  STR_EQ(packageA->tep_name, packageB->tep_name);
  STR_EQ(packageA->zip_mount_file, packageB->zip_mount_file);
  STR_EQ(packageA->external_path, packageB->external_path);
  STR_EQ(packageA->light_user_switch_mode, packageB->light_user_switch_mode);
  STR_EQ(packageA->first_installed_time, packageB->first_installed_time);

  INT_EQ(g_list_length(packageA->icon), g_list_length(packageB->icon));
  for (GList *a = packageA->icon, *b = packageB->icon; a && b;
       a = a->next, b = b->next) {
    icon_x* icon_a = reinterpret_cast<icon_x*>(a->data);
    icon_x* icon_b = reinterpret_cast<icon_x*>(b->data);
    STR_EQ(icon_a->lang, icon_b->lang);
    STR_EQ(icon_a->text, icon_b->text);
  }

  INT_EQ(g_list_length(packageA->label), g_list_length(packageB->label));
  for (GList *a = packageA->label, *b = packageB->label; a && b;
       a = a->next, b = b->next) {
    label_x* label_a = reinterpret_cast<label_x*>(a->data);
    label_x* label_b = reinterpret_cast<label_x*>(b->data);
    STR_EQ(label_a->lang, label_b->lang);
    STR_EQ(label_a->text, label_b->text);
  }

  INT_EQ(g_list_length(packageA->description),
         g_list_length(packageB->description));
  for (GList *a = packageA->description, *b = packageB->description; a && b;
       a = a->next, b = b->next) {
    description_x* description_a = reinterpret_cast<description_x*>(a->data);
    description_x* description_b = reinterpret_cast<description_x*>(b->data);
    STR_EQ(description_a->lang, description_b->lang);
    STR_EQ(description_a->text, description_b->text);
  }

  INT_EQ(g_list_length(packageA->privileges),
         g_list_length(packageB->privileges));
  for (GList *a = packageA->privileges, *b = packageB->privileges; a && b;
       a = a->next, b = b->next) {
    privilege_x* privilege_a = reinterpret_cast<privilege_x*>(a->data);
    privilege_x* privilege_b = reinterpret_cast<privilege_x*>(b->data);
    STR_EQ(privilege_a->type, privilege_b->type);
    STR_EQ(privilege_a->value, privilege_b->value);
  }

  INT_EQ(g_list_length(packageA->appdefined_privileges),
         g_list_length(packageB->appdefined_privileges));
  for (GList *a = packageA->appdefined_privileges,
             *b = packageB->appdefined_privileges;
       a && b; a = a->next, b = b->next) {
    appdefined_privilege_x* privilege_a =
        reinterpret_cast<appdefined_privilege_x*>(a->data);
    appdefined_privilege_x* privilege_b =
        reinterpret_cast<appdefined_privilege_x*>(b->data);
    STR_EQ(privilege_a->license, privilege_b->license);
    STR_EQ(privilege_a->type, privilege_b->type);
    STR_EQ(privilege_a->value, privilege_b->value);
  }

  INT_EQ(g_list_length(packageA->dependencies),
         g_list_length(packageB->dependencies));
  for (GList *a = packageA->dependencies, *b = packageB->dependencies; a && b;
       a = a->next, b = b->next) {
    dependency_x* dependency_a = reinterpret_cast<dependency_x*>(a->data);
    dependency_x* dependency_b = reinterpret_cast<dependency_x*>(b->data);
    STR_EQ(dependency_a->depends_on, dependency_b->depends_on);
    STR_EQ(dependency_a->required_version, dependency_b->required_version);
    STR_EQ(dependency_a->type, dependency_b->type);
  }

  INT_EQ(g_list_length(packageA->res_allowed_packages),
         g_list_length(packageB->res_allowed_packages));
  for (GList *a = packageA->res_allowed_packages,
             *b = packageB->res_allowed_packages;
       a && b; a = a->next, b = b->next) {
    res_allowed_package_x* allowed_package_a =
        reinterpret_cast<res_allowed_package_x*>(a->data);
    res_allowed_package_x* allowed_package_b =
        reinterpret_cast<res_allowed_package_x*>(b->data);
    STR_EQ(allowed_package_a->allowed_package,
           allowed_package_b->allowed_package);

    INT_EQ(g_list_length(allowed_package_a->required_privileges),
           g_list_length(allowed_package_b->required_privileges));

    for (GList *a = allowed_package_a->required_privileges,
               *b = allowed_package_b->required_privileges;
         a && b; a = a->next, b = b->next) {
      STR_EQ(reinterpret_cast<char*>(a->data),
             reinterpret_cast<char*>(b->data));
    }
  }

  return true;
}

bool IsEqualPackagesStructure(
    const std::vector<std::shared_ptr<package_x>>& packagesA,
    const std::vector<std::shared_ptr<package_x>>& packagesB) {
  if (packagesA.size() != packagesB.size()) return false;

  for (unsigned int i = 0; i < packagesA.size(); ++i) {
    if (!IsEqualPackage(packagesA[i].get(), packagesB[i].get())) return false;
    if (!IsEqualPackageExtraInfo(packagesA[i].get(), packagesB[i].get()))
      return false;
  }

  return true;
}

package_x* PkgInfoHandleToPackageX(const pkgmgr_common::PkgInfoHandle& handle) {
  package_x* package =
      reinterpret_cast<package_x*>(calloc(1, sizeof(package_x)));
  if (!package) return nullptr;
  std::unique_ptr<package_x, decltype(pkgmgrinfo_basic_free_package)*>
      package_auto(package, pkgmgrinfo_basic_free_package);

  package->for_all_users = STRDUP_IF_NOT_NULL(handle.GetForAllUsers());
  package->package = STRDUP_IF_NOT_NULL(handle.GetPackage());
  package->version = STRDUP_IF_NOT_NULL(handle.GetVersion());
  package->installlocation = STRDUP_IF_NOT_NULL(handle.GetInstallLocation());
  package->ns = handle.GetNameSpace()
                    ? STRDUP_IF_NOT_NULL(handle.GetNameSpace())
                    : nullptr;
  package->removable = STRDUP_IF_NOT_NULL(handle.GetRemovable());
  package->preload = STRDUP_IF_NOT_NULL(handle.GetPreload());
  package->readonly = STRDUP_IF_NOT_NULL(handle.GetReadonly());
  package->update = STRDUP_IF_NOT_NULL(handle.GetUpdate());
  package->appsetting = STRDUP_IF_NOT_NULL(handle.GetAppSetting());
  package->system = STRDUP_IF_NOT_NULL(handle.GetSystem());
  package->type = STRDUP_IF_NOT_NULL(handle.GetType());
  package->package_size = STRDUP_IF_NOT_NULL(handle.GetPackageSize());
  package->installed_time = STRDUP_IF_NOT_NULL(handle.GetInstalledTime());
  package->installed_storage = STRDUP_IF_NOT_NULL(handle.GetInstalledStorage());
  package->storeclient_id = STRDUP_IF_NOT_NULL(handle.GetStoreClientId());
  package->mainapp_id = STRDUP_IF_NOT_NULL(handle.GetMainAppId());
  package->package_url = STRDUP_IF_NOT_NULL(handle.GetPackageUrl());
  package->root_path = STRDUP_IF_NOT_NULL(handle.GetRootPath());
  package->csc_path = STRDUP_IF_NOT_NULL(handle.GetCscPath());
  package->nodisplay_setting = STRDUP_IF_NOT_NULL(handle.GetNoDisplaySetting());
  package->support_mode = STRDUP_IF_NOT_NULL(handle.GetSupportMode());
  package->support_disable = STRDUP_IF_NOT_NULL(handle.GetSupportDisable());
  package->api_version = STRDUP_IF_NOT_NULL(handle.GetApiVersion());
  package->tep_name = STRDUP_IF_NOT_NULL(handle.GetTepName());
  package->zip_mount_file = STRDUP_IF_NOT_NULL(handle.GetZipMountFile());
  package->backend_installer = STRDUP_IF_NOT_NULL(handle.GetBackendInstaller());
  package->external_path = STRDUP_IF_NOT_NULL(handle.GetExternalPath());
  package->use_system_certs = STRDUP_IF_NOT_NULL(handle.GetUseSystemCerts());
  package->res_type = STRDUP_IF_NOT_NULL(handle.GetResType());
  package->res_version = STRDUP_IF_NOT_NULL(handle.GetResVersion());
  package->lib = STRDUP_IF_NOT_NULL(handle.GetLib());
  package->light_user_switch_mode =
      STRDUP_IF_NOT_NULL(handle.GetLightUserSwitchMode());
  package->first_installed_time =
      STRDUP_IF_NOT_NULL(handle.GetFirstInstalledTime());

  for (auto item : handle.GetIcon()) {
    icon_x* icon = reinterpret_cast<icon_x*>(calloc(1, sizeof(icon_x)));
    if (!icon) return nullptr;
    icon->text = STRDUP_IF_NOT_NULL(item.Text());
    icon->lang = STRDUP_IF_NOT_NULL(item.Lang());
    icon->section = STRDUP_IF_NOT_NULL(item.Section());
    icon->size = STRDUP_IF_NOT_NULL(item.Size());
    icon->resolution = STRDUP_IF_NOT_NULL(item.Resolution());
    icon->dpi = STRDUP_IF_NOT_NULL(item.Dpi());
    package->icon = g_list_append(package->icon, icon);
  }

  for (auto item : handle.GetLabel()) {
    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
    if (!label) return nullptr;
    label->lang = STRDUP_IF_NOT_NULL(item.Lang());
    label->name = STRDUP_IF_NOT_NULL(item.Name());
    label->text = STRDUP_IF_NOT_NULL(item.Text());
    package->label = g_list_append(package->label, label);
  }

  for (auto item : handle.GetAuthor()) {
    author_x* author = reinterpret_cast<author_x*>(calloc(1, sizeof(author_x)));
    if (!author) return nullptr;
    author->email = STRDUP_IF_NOT_NULL(item.Email());
    author->href = STRDUP_IF_NOT_NULL(item.Href());
    author->text = STRDUP_IF_NOT_NULL(item.Text());
    author->lang = STRDUP_IF_NOT_NULL(item.Lang());
    package->author = g_list_append(package->author, author);
  }

  for (auto item : handle.GetDescription()) {
    description_x* description =
        reinterpret_cast<description_x*>(calloc(1, sizeof(description_x)));
    if (!description) return nullptr;
    description->name = STRDUP_IF_NOT_NULL(item.Name());
    description->text = STRDUP_IF_NOT_NULL(item.Text());
    description->lang = STRDUP_IF_NOT_NULL(item.Lang());
    package->description = g_list_append(package->description, description);
  }

  for (auto item : handle.GetPrivileges()) {
    privilege_x* privilege =
        reinterpret_cast<privilege_x*>(calloc(1, sizeof(privilege_x)));
    if (!privilege) return nullptr;
    privilege->type = STRDUP_IF_NOT_NULL(item.Type());
    privilege->value = STRDUP_IF_NOT_NULL(item.Value());
    package->privileges = g_list_append(package->privileges, privilege);
  }

  for (auto item : handle.GetAppdefinedPrivileges()) {
    appdefined_privilege_x* appdefined_privilege =
        reinterpret_cast<appdefined_privilege_x*>(
            calloc(1, sizeof(appdefined_privilege_x)));
    if (!appdefined_privilege) return nullptr;
    appdefined_privilege->type = STRDUP_IF_NOT_NULL(item.Type());
    appdefined_privilege->value = STRDUP_IF_NOT_NULL(item.Value());
    appdefined_privilege->license = STRDUP_IF_NOT_NULL(item.License());
    package->appdefined_privileges =
        g_list_append(package->appdefined_privileges, appdefined_privilege);
  }

  for (auto item : handle.GetProvidesAppDefinedPrivileges()) {
    appdefined_privilege_x* provides_appdefined_privileges =
        reinterpret_cast<appdefined_privilege_x*>(
            calloc(1, sizeof(appdefined_privilege_x)));
    if (!provides_appdefined_privileges) return nullptr;
    provides_appdefined_privileges->type = STRDUP_IF_NOT_NULL(item.Type());
    provides_appdefined_privileges->value = STRDUP_IF_NOT_NULL(item.Value());
    provides_appdefined_privileges->license =
        STRDUP_IF_NOT_NULL(item.License());
    package->provides_appdefined_privileges =
        g_list_append(package->provides_appdefined_privileges,
                      provides_appdefined_privileges);
  }

  for (auto item : handle.GetDependencies()) {
    dependency_x* dependency =
        reinterpret_cast<dependency_x*>(calloc(1, sizeof(dependency_x)));
    if (!dependency) return nullptr;
    dependency->pkgid = STRDUP_IF_NOT_NULL(item.Pkgid());
    dependency->depends_on = STRDUP_IF_NOT_NULL(item.DependsOn());
    dependency->type = STRDUP_IF_NOT_NULL(item.Type());
    dependency->required_version = STRDUP_IF_NOT_NULL(item.RequiredVersion());
    package->dependencies = g_list_append(package->dependencies, dependency);
  }

  for (auto item : handle.GetPlugin()) {
    plugin_x* plugin = reinterpret_cast<plugin_x*>(calloc(1, sizeof(plugin_x)));
    if (!plugin) return nullptr;
    plugin->pkgid = STRDUP_IF_NOT_NULL(item.Pkgid());
    plugin->appid = STRDUP_IF_NOT_NULL(item.Appid());
    plugin->plugin_type = STRDUP_IF_NOT_NULL(item.PluginType());
    plugin->plugin_name = STRDUP_IF_NOT_NULL(item.PluginName());
    package->plugin = g_list_append(package->plugin, plugin);
  }

  for (auto item : handle.GetResAllowedPackages()) {
    res_allowed_package_x* allowed_package =
        reinterpret_cast<res_allowed_package_x*>(
            calloc(1, sizeof(res_allowed_package_x)));
    if (!allowed_package) return nullptr;
    allowed_package->allowed_package =
        STRDUP_IF_NOT_NULL(item.AllowedPackage());
    for (auto required_privilege : item.GetRequiredPrivileges())
      allowed_package->required_privileges =
          g_list_append(allowed_package->required_privileges,
                        STRDUP_IF_NOT_NULL(required_privilege));

    package->res_allowed_packages =
        g_list_append(package->res_allowed_packages, allowed_package);
  }

  return package_auto.release();
}

bool IsEqualPackagesInfo(
    const std::vector<pkgmgr_common::PkgInfoHandle>& packagesA,
    const std::vector<std::shared_ptr<package_x>>& packagesB) {
  if (packagesA.size() != packagesB.size()) return false;

  for (unsigned int i = 0; i < packagesA.size(); ++i) {
    std::unique_ptr<package_x, decltype(pkgmgrinfo_basic_free_package)*> ptr(
        PkgInfoHandleToPackageX(packagesA[i]), pkgmgrinfo_basic_free_package);
    if (!IsEqualPackage(ptr.get(), packagesB[i].get())) return false;
  }

  return true;
}

pkgmgrinfo_filter_x* GetTestFilter() {
  pkgmgrinfo_filter_x* filter;
  pkgmgrinfo_node_x* node;
  pkgmgrinfo_metadata_node_x* metadata_node;
  filter = reinterpret_cast<pkgmgrinfo_filter_x*>(
      calloc(1, sizeof(pkgmgrinfo_filter_x)));
  if (!filter) return nullptr;
  std::unique_ptr<pkgmgrinfo_filter_x,
                  decltype(pkgmgrinfo_pkginfo_filter_destroy)*>
      filter_auto(filter, pkgmgrinfo_pkginfo_filter_destroy);

  filter->uid = 1234;
  node = reinterpret_cast<pkgmgrinfo_node_x*>(
      calloc(1, sizeof(pkgmgrinfo_node_x)));
  if (!node) return nullptr;
  node->prop = 4321;
  node->key = STRDUP_IF_NOT_NULL("test_key1");
  node->value = STRDUP_IF_NOT_NULL("test_value1");
  filter->list = g_slist_append(filter->list, node);

  node = reinterpret_cast<pkgmgrinfo_node_x*>(
      calloc(1, sizeof(pkgmgrinfo_node_x)));
  if (!node) return nullptr;
  node->prop = 4321;
  node->key = STRDUP_IF_NOT_NULL("test_key2");
  node->value = STRDUP_IF_NOT_NULL("test_value2");
  filter->list = g_slist_append(filter->list, node);

  metadata_node = reinterpret_cast<pkgmgrinfo_metadata_node_x*>(
      calloc(1, sizeof(pkgmgrinfo_metadata_node_x)));
  if (!metadata_node) return nullptr;
  metadata_node->key = STRDUP_IF_NOT_NULL("test_metadata_key1");
  metadata_node->value = STRDUP_IF_NOT_NULL("test_metadata_value1");
  filter->list_metadata = g_slist_append(filter->list_metadata, metadata_node);

  metadata_node = reinterpret_cast<pkgmgrinfo_metadata_node_x*>(
      calloc(1, sizeof(pkgmgrinfo_metadata_node_x)));
  if (!metadata_node) return nullptr;
  metadata_node->key = STRDUP_IF_NOT_NULL("test_metadata_key2");
  metadata_node->value = STRDUP_IF_NOT_NULL("test_metadata_value2");
  filter->list_metadata = g_slist_append(filter->list_metadata, metadata_node);

  return filter_auto.release();
}

bool IsEqualFilter(const pkgmgrinfo_filter_x* filterA,
                   const pkgmgrinfo_filter_x* filterB) {
  INT_EQ(filterA->uid, filterB->uid);

  INT_EQ(g_slist_length(filterA->list), g_slist_length(filterB->list));
  for (GSList *a = filterA->list, *b = filterB->list; a && b;
       a = a->next, b = b->next) {
    pkgmgrinfo_node_x* node_a = reinterpret_cast<pkgmgrinfo_node_x*>(a->data);
    pkgmgrinfo_node_x* node_b = reinterpret_cast<pkgmgrinfo_node_x*>(b->data);
    INT_EQ(node_a->prop, node_b->prop);
    STR_EQ(node_a->key, node_b->key);
    STR_EQ(node_a->value, node_b->value);
  }

  INT_EQ(g_slist_length(filterA->list_metadata),
         g_slist_length(filterB->list_metadata));
  for (GSList *a = filterA->list_metadata, *b = filterB->list_metadata; a && b;
       a = a->next, b = b->next) {
    pkgmgrinfo_metadata_node_x* node_a =
        reinterpret_cast<pkgmgrinfo_metadata_node_x*>(a->data);
    pkgmgrinfo_metadata_node_x* node_b =
        reinterpret_cast<pkgmgrinfo_metadata_node_x*>(b->data);
    STR_EQ(node_a->key, node_b->key);
    STR_EQ(node_a->value, node_b->value);
  }

  return true;
}

pkgmgr_certinfo_x* GetTestCertInfo() {
  pkgmgr_certinfo_x* cert_info;
  cert_info = reinterpret_cast<pkgmgr_certinfo_x*>(
      calloc(1, sizeof(pkgmgr_certinfo_x)));
  if (!cert_info) return nullptr;
  std::unique_ptr<pkgmgr_certinfo_x,
                  decltype(pkgmgrinfo_pkginfo_destroy_certinfo)*>
      cert_info_auto(cert_info, pkgmgrinfo_pkginfo_destroy_certinfo);

  cert_info->for_all_users = 1;
  cert_info->pkgid = STRDUP_IF_NOT_NULL("test_pkgid");
  cert_info->cert_value = STRDUP_IF_NOT_NULL("test_cert_value");
  for (int i = 0; i < MAX_CERT_TYPE; ++i) {
    char buf[1024] = {
        0,
    };
    snprintf(buf, sizeof(buf), "test_cert_info_%d", i);
    cert_info->cert_info[i] = STRDUP_IF_NOT_NULL(buf);
  }
  for (int i = 0; i < MAX_CERT_TYPE; ++i) {
    cert_info->cert_id[i] = i + 1000;
  }

  return cert_info_auto.release();
}

bool IsEqualCertInfoStructure(const pkgmgr_certinfo_x* certA,
                              const pkgmgr_certinfo_x* certB) {
  if (!IsEqualCertInfo(certA, certB)) return false;

  STR_EQ(certA->pkgid, certB->pkgid);
  STR_EQ(certA->cert_value, certB->cert_value);
  INT_EQ(certA->for_all_users, certB->for_all_users);
  return true;
}

bool IsEqualCertInfo(const pkgmgr_certinfo_x* certA,
                     const pkgmgr_certinfo_x* certB) {
  for (int i = 0; i < MAX_CERT_TYPE; ++i)
    STR_EQ(certA->cert_info[i], certB->cert_info[i]);
  for (int i = 0; i < MAX_CERT_TYPE; ++i)
    INT_EQ(certA->cert_id[i], certB->cert_id[i]);

  return true;
}

dependency_x* GetTestDepInfo(std::string pkgid) {
  dependency_x* dependency;
  dependency = reinterpret_cast<dependency_x*>(calloc(1, sizeof(dependency_x)));
  if (!dependency) return nullptr;

  dependency->pkgid = STRDUP_IF_NOT_NULL(pkgid.c_str());
  dependency->depends_on = STRDUP_IF_NOT_NULL("depends_on_pkgid");
  dependency->required_version = STRDUP_IF_NOT_NULL("test_required_version");
  dependency->type = STRDUP_IF_NOT_NULL("test_type");

  return dependency;
}

bool IsEqualDepInfo(const std::vector<dependency_x*>& depA,
                    const std::vector<dependency_x*>& depB) {
  INT_EQ(depA.size(), depB.size());

  for (unsigned int i = 0; i < depA.size(); ++i) {
    dependency_x* A = depA[0];
    dependency_x* B = depB[0];
    STR_EQ(A->depends_on, B->depends_on);
    STR_EQ(A->pkgid, B->pkgid);
    STR_EQ(A->required_version, B->required_version);
    STR_EQ(A->type, B->type);
  }

  return true;
}

pkgmgr_certinfo_x* GetTestCertificate() {
  pkgmgr_certinfo_x* cert_info = reinterpret_cast<pkgmgr_certinfo_x*>(
      calloc(1, sizeof(pkgmgr_certinfo_x)));
  if (!cert_info) return nullptr;

  cert_info->for_all_users = 1;
  cert_info->pkgid = STRDUP_IF_NOT_NULL("test_pkgid");
  cert_info->cert_value = STRDUP_IF_NOT_NULL("test_certvalue");
  for (int i = 0; i < MAX_CERT_TYPE; i++) {
    std::string cert_value(std::to_string(i));
    cert_value += "test_cert_value";
    cert_info->cert_info[i] = STRDUP_IF_NOT_NULL(cert_value.c_str());
    cert_info->cert_id[i] = i + 1;
  }

  return cert_info;
}
