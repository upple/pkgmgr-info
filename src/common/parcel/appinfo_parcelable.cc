/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the License);
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "appinfo_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

void AppInfoParcelable::WriteLabel(tizen_base::Parcel* parcel, GList* label) const {
  int size = g_list_length(label);
  WriteInt(parcel, size);

  for (GList* tmp = label; tmp; tmp = tmp->next) {
    label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
    WriteString(parcel, ptr->lang);
    WriteString(parcel, ptr->name);
    WriteString(parcel, ptr->text);
  }
}

void AppInfoParcelable::WriteIcon(tizen_base::Parcel* parcel, GList* icon) const {
  int size = g_list_length(icon);
  WriteInt(parcel, size);

  for (GList* tmp = icon; tmp; tmp = tmp->next) {
    icon_x* ptr = reinterpret_cast<icon_x*>(tmp->data);
    WriteString(parcel, ptr->text);
    WriteString(parcel, ptr->lang);
    WriteString(parcel, ptr->section);
    WriteString(parcel, ptr->size);
    WriteString(parcel, ptr->resolution);
    WriteString(parcel, ptr->dpi);
  }
}
void AppInfoParcelable::WriteImage(tizen_base::Parcel* parcel, GList* image) const {
  int size = g_list_length(image);
  WriteInt(parcel, size);

  for (GList* tmp = image; tmp; tmp = tmp->next) {
    image_x* ptr = reinterpret_cast<image_x*>(tmp->data);
    WriteString(parcel, ptr->text);
    WriteString(parcel, ptr->lang);
    WriteString(parcel, ptr->section);
  }
}
void AppInfoParcelable::WriteCategory(tizen_base::Parcel* parcel, GList* category) const {
  int size = g_list_length(category);
  WriteInt(parcel, size);
  for (GList* tmp = category; tmp; tmp = tmp->next) {
    WriteString(parcel, reinterpret_cast<char *>(tmp->data));
  }
}
void AppInfoParcelable::WriteMetadata(tizen_base::Parcel* parcel, GList* metadata) const {
  int size = g_list_length(metadata);
  WriteInt(parcel, size);

  for (GList* tmp = metadata; tmp; tmp = tmp->next) {
    metadata_x* ptr = reinterpret_cast<metadata_x*>(tmp->data);
    WriteString(parcel, ptr->key);
    WriteString(parcel, ptr->value);
  }
}

void AppInfoParcelable::WritePermission(tizen_base::Parcel* parcel, GList* permission) const {
//   int size = g_list_length(permission);
//    WriteInt(parcel, size);
//
//   for (GList* tmp = permission; tmp; tmp = tmp->next) {
//     label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
//     ReadString(&label->lang);
//     ReadString(&label->name);
//     ReadString(&label->text);
//   }
}

void AppInfoParcelable::WriteLaunchConditions(tizen_base::Parcel* parcel, GList* launchconditions) const {
//  int size = g_list_length(launchconditions);
//    WriteInt(parcel, size);
//
//  for (GList* tmp = launchconditions; tmp; tmp = tmp->next) {
//    label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
//    ReadString(&label->lang);
//    ReadString(&label->name);
//    ReadString(&label->text);
//  }
}

void AppInfoParcelable::WriteNotification(tizen_base::Parcel* parcel, GList* notification) const {
//  int size = g_list_length(notification);
//    WriteInt(parcel, size);
//
//  for (GList* tmp = notification; tmp; tmp = tmp->next) {
//    label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
//    ReadString(&label->lang);
//    ReadString(&label->name);
//    ReadString(&label->text);
//  }
}

void AppInfoParcelable::WriteDatashare(tizen_base::Parcel* parcel, GList* datashare) const {
//  int size = g_list_length(datashare);
//    WriteInt(parcel, size);
//
//  for (GList* tmp = datashare; tmp; tmp = tmp->next) {
//    label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
//    ReadString(&label->lang);
//    ReadString(&label->name);
//    ReadString(&label->text);
//  }
}

void AppInfoParcelable::WriteDatacontrol(tizen_base::Parcel* parcel, GList* datacontrol) const {
  int size = g_list_length(datacontrol);
  WriteInt(parcel, size);

  for (GList* tmp = datacontrol; tmp; tmp = tmp->next) {
    datacontrol_x* ptr = reinterpret_cast<datacontrol_x*>(tmp->data);
    WriteString(parcel, ptr->providerid);
    WriteString(parcel, ptr->access);
    WriteString(parcel, ptr->type);
    WriteString(parcel, ptr->trusted);
    WriteInt(parcel, g_list_length(ptr->privileges));
    for (GList* tmp = ptr->privileges; tmp; tmp = tmp->next)
      WriteString(parcel, reinterpret_cast<char *>(tmp->data));
  }
}

void AppInfoParcelable::WriteBackgroundCategory(tizen_base::Parcel* parcel, GList* backgroundcategory) const {
  int size = g_list_length(backgroundcategory);
  WriteInt(parcel, size);
  for (GList* tmp = backgroundcategory; tmp; tmp = tmp->next)
    WriteString(parcel, reinterpret_cast<char *>(tmp->data));
}

void AppInfoParcelable::WriteAppcontrol(tizen_base::Parcel* parcel, GList* appcontrol) const {
  int size = g_list_length(appcontrol);
  WriteInt(parcel, size);

  for (GList* tmp = appcontrol; tmp; tmp = tmp->next) {
    appcontrol_x* ptr = reinterpret_cast<appcontrol_x*>(tmp->data);
    WriteString(parcel, ptr->operation);
    WriteString(parcel, ptr->uri);
    WriteString(parcel, ptr->mime);
    WriteString(parcel, ptr->visibility);
    WriteString(parcel, ptr->id);
    WriteInt(parcel, g_list_length(ptr->privileges));
    for (GList* tmp = ptr->privileges; tmp; tmp = tmp->next)
      WriteString(parcel, reinterpret_cast<char *>(tmp->data));
  }
}

void AppInfoParcelable::WriteSplashscreens(tizen_base::Parcel* parcel, GList* splashscreens) const {
  int size = g_list_length(splashscreens);
  WriteInt(parcel, size);

  for (GList* tmp = splashscreens; tmp; tmp = tmp->next) {
    splashscreen_x* ptr = reinterpret_cast<splashscreen_x*>(tmp->data);
    WriteString(parcel, ptr->src);
    WriteString(parcel, ptr->type);
    WriteString(parcel, ptr->dpi);
    WriteString(parcel, ptr->orientation);
    WriteString(parcel, ptr->indicatordisplay);
    WriteString(parcel, ptr->operation);
    WriteString(parcel, ptr->color_depth);
  }
}

void AppInfoParcelable::ReadLabel(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
    ReadString(parcel, &label->lang);
    ReadString(parcel, &label->name);
    ReadString(parcel, &label->text);

    *list = g_list_append(*list, label);
  }
}

void AppInfoParcelable::ReadIcon(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    icon_x* icon = reinterpret_cast<icon_x*>(calloc(1, sizeof(icon_x)));
    ReadString(parcel, &icon->text);
    ReadString(parcel, &icon->lang);
    ReadString(parcel, &icon->section);
    ReadString(parcel, &icon->size);
    ReadString(parcel, &icon->resolution);
    ReadString(parcel, &icon->dpi);

    *list = g_list_append(*list, icon);
  }
}

void AppInfoParcelable::ReadImage(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    image_x* image = reinterpret_cast<image_x*>(calloc(1, sizeof(image_x)));
    ReadString(parcel, &image->text);
    ReadString(parcel, &image->lang);
    ReadString(parcel, &image->section);

    *list = g_list_append(*list, image);
  }
}

void AppInfoParcelable::ReadCategory(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    char *category = nullptr;
    ReadString(parcel, &category);
    *list = g_list_append(*list, category);
  }
}

void AppInfoParcelable::ReadMetadata(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    metadata_x* metadata = reinterpret_cast<metadata_x*>(calloc(1, sizeof(metadata_x)));
    ReadString(parcel, &metadata->key);
    ReadString(parcel, &metadata->value);

    *list = g_list_append(*list, metadata);
  }
}

void AppInfoParcelable::ReadPermission(tizen_base::Parcel* parcel, GList** list) {
//  int size = 0;
//  ReadInt(parcel, &size);
//
//   for (int i = 0; i < size; ++i) {
//     label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
//     ReadString(parcel, &label->lang);
//     ReadString(parcel, &label->name);
//     ReadString(parcel, &label->text);
//
//     *list = g_list_append(*list, label);
//   }
}

void AppInfoParcelable::ReadLaunchConditions(tizen_base::Parcel* parcel, GList** list) {
//  int size = 0;
//  ReadInt(parcel, &size);
//
//  for (int i = 0; i < size; ++i) {
//    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
//    ReadString(parcel, &label->lang);
//    ReadString(parcel, &label->name);
//    ReadString(parcel, &label->text);
//
//    *list = g_list_append(*list, label);
//  }
}

void AppInfoParcelable::ReadNotification(tizen_base::Parcel* parcel, GList** list) {
//  int size = 0;
//  ReadInt(parcel, &size);
//
//  for (int i = 0; i < size; ++i) {
//    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
//    ReadString(parcel, &label->lang);
//    ReadString(parcel, &label->name);
//    ReadString(parcel, &label->text);
//
//    *list = g_list_append(*list, label);
//  }
}

void AppInfoParcelable::ReadDatashare(tizen_base::Parcel* parcel, GList** list) {
//  int size = 0;
//  ReadInt(parcel, &size);
//
//  for (int i = 0; i < size; ++i) {
//    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
//    ReadString(parcel, &label->lang);
//    ReadString(parcel, &label->name);
//    ReadString(parcel, &label->text);
//
//    *list = g_list_append(*list, label);
//  }
}

void AppInfoParcelable::ReadDatacontrol(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    datacontrol_x* datacontrol = reinterpret_cast<datacontrol_x*>(calloc(1, sizeof(datacontrol_x)));
    ReadString(parcel, &datacontrol->providerid);
    ReadString(parcel, &datacontrol->access);
    ReadString(parcel, &datacontrol->type);
    ReadString(parcel, &datacontrol->trusted);
    int privilege_size = 0;
    ReadInt(parcel, &privilege_size);
    for (int i = 0; i < privilege_size; ++i) {
      char *privilege = nullptr;
      ReadString(parcel, &privilege);
      datacontrol->privileges = g_list_append(datacontrol->privileges, privilege);
    }

    *list = g_list_append(*list, datacontrol);
  }
}
void AppInfoParcelable::ReadBackgroundCategory(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    char *category = nullptr;
    ReadString(parcel, &category);
    *list = g_list_append(*list, category);
  }
}
void AppInfoParcelable::ReadAppcontrol(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    appcontrol_x* appcontrol = reinterpret_cast<appcontrol_x*>(calloc(1, sizeof(appcontrol_x)));
    ReadString(parcel, &appcontrol->operation);
    ReadString(parcel, &appcontrol->uri);
    ReadString(parcel, &appcontrol->mime);
    ReadString(parcel, &appcontrol->visibility);
    ReadString(parcel, &appcontrol->id);
    int privilege_len = 0;
    ReadInt(parcel, &privilege_len);
    for (int i = 0; i < privilege_len; ++i) {
      char *privilege = nullptr;
      ReadString(parcel, &privilege);
      appcontrol->privileges = g_list_append(appcontrol->privileges, privilege);
    }

    *list = g_list_append(*list, appcontrol);
  }
}
void AppInfoParcelable::ReadSplashscreens(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    splashscreen_x* splashscreen = reinterpret_cast<splashscreen_x*>(calloc(1, sizeof(splashscreen_x)));
    ReadString(parcel, &splashscreen->src);
    ReadString(parcel, &splashscreen->type);
    ReadString(parcel, &splashscreen->dpi);
    ReadString(parcel, &splashscreen->orientation);
    ReadString(parcel, &splashscreen->indicatordisplay);
    ReadString(parcel, &splashscreen->operation);
    ReadString(parcel, &splashscreen->color_depth);

    *list = g_list_append(*list, splashscreen);
  }
}

AppInfoParcelable::AppInfoParcelable()
    : AbstractParcelable(0, ParcelableType::AppInfo), auto_release_(true) {}

AppInfoParcelable::AppInfoParcelable(int ret, std::vector<application_x *>&& app_list, bool auto_release)
    : AbstractParcelable(0, ParcelableType::AppInfo, ret), app_list_(std::move(app_list)), auto_release_(auto_release) {}

AppInfoParcelable::~AppInfoParcelable() {
  if (!auto_release_)
    return;

  for (auto app : app_list_) {
    pkgmgrinfo_basic_free_application(app);
  }
}

const std::vector<application_x *>& AppInfoParcelable::GetAppInfo() {
  return app_list_;
}

std::vector<application_x *>&& AppInfoParcelable::ExtractAppInfo() {
  return std::move(app_list_);
}

application_x *AppInfoParcelable::ReadApplication(tizen_base::Parcel* parcel) {
  application_x* application =
      reinterpret_cast<application_x*>(calloc(1, sizeof(application_x)));

  ReadString(parcel, &application->appid);
  ReadString(parcel, &application->exec);
  ReadString(parcel, &application->nodisplay);
  ReadString(parcel, &application->multiple);
  ReadString(parcel, &application->taskmanage);
  ReadString(parcel, &application->type);
  ReadString(parcel, &application->categories);
  ReadString(parcel, &application->extraid);
  ReadString(parcel, &application->hwacceleration);
  ReadString(parcel, &application->screenreader);
  ReadString(parcel, &application->mainapp);
  ReadString(parcel, &application->package);
  ReadString(parcel, &application->recentimage);
  ReadString(parcel, &application->launchcondition);
  ReadString(parcel, &application->indicatordisplay);
  ReadString(parcel, &application->portraitimg);
  ReadString(parcel, &application->landscapeimg);
  ReadString(parcel, &application->effectimage_type);
  ReadString(parcel, &application->guestmode_visibility);
  ReadString(parcel, &application->component);
  ReadString(parcel, &application->permission_type);
  ReadString(parcel, &application->component_type);
  ReadString(parcel, &application->preload);
  ReadString(parcel, &application->submode);
  ReadString(parcel, &application->submode_mainid);
  ReadString(parcel, &application->process_pool);
  ReadString(parcel, &application->installed_storage);
  ReadString(parcel, &application->autorestart);
  ReadString(parcel, &application->onboot);
  ReadString(parcel, &application->support_disable);
  ReadString(parcel, &application->ui_gadget);
  ReadString(parcel, &application->launch_mode);
  ReadString(parcel, &application->support_ambient);
  ReadString(parcel, &application->setup_appid);
  ReadString(parcel, &application->alias_appid);
  ReadString(parcel, &application->effective_appid);
  ReadString(parcel, &application->package_type);
  ReadString(parcel, &application->tep_name);
  ReadString(parcel, &application->zip_mount_file);
  ReadString(parcel, &application->root_path);
  ReadString(parcel, &application->api_version);
  ReadString(parcel, &application->for_all_users);
  ReadString(parcel, &application->is_disabled);
  ReadString(parcel, &application->splash_screen_display);
  ReadString(parcel, &application->external_path);
  ReadString(parcel, &application->package_system);
  ReadString(parcel, &application->removable);
  ReadString(parcel, &application->package_installed_time);
  ReadString(parcel, &application->support_mode);
  ReadString(parcel, &application->locale);
  ReadLabel(parcel, &application->label);
  ReadIcon(parcel, &application->icon);
  ReadImage(parcel, &application->image);
  ReadCategory(parcel, &application->category);
  ReadMetadata(parcel, &application->metadata);
  //ReadPermission(parcel, &application->permission);
  //ReadLaunchConditions(parcel, &application->launchconditions);
  //ReadNotification(parcel, &application->notification);
  //ReadDatashare(parcel, &application->datashare);
  ReadDatacontrol(parcel, &application->datacontrol);
  ReadBackgroundCategory(parcel, &application->background_category);
  ReadAppcontrol(parcel, &application->appcontrol);
  ReadSplashscreens(parcel, &application->splashscreens);

  return application;
}

bool AppInfoParcelable::WriteApplication(tizen_base::Parcel* parcel, application_x *application) const {
  WriteString(parcel, application->appid);
  WriteString(parcel, application->exec);
  WriteString(parcel, application->nodisplay);
  WriteString(parcel, application->multiple);
  WriteString(parcel, application->taskmanage);
  WriteString(parcel, application->type);
  WriteString(parcel, application->categories);
  WriteString(parcel, application->extraid);
  WriteString(parcel, application->hwacceleration);
  WriteString(parcel, application->screenreader);
  WriteString(parcel, application->mainapp);
  WriteString(parcel, application->package);
  WriteString(parcel, application->recentimage);
  WriteString(parcel, application->launchcondition);
  WriteString(parcel, application->indicatordisplay);
  WriteString(parcel, application->portraitimg);
  WriteString(parcel, application->landscapeimg);
  WriteString(parcel, application->effectimage_type);
  WriteString(parcel, application->guestmode_visibility);
  WriteString(parcel, application->component);
  WriteString(parcel, application->permission_type);
  WriteString(parcel, application->component_type);
  WriteString(parcel, application->preload);
  WriteString(parcel, application->submode);
  WriteString(parcel, application->submode_mainid);
  WriteString(parcel, application->process_pool);
  WriteString(parcel, application->installed_storage);
  WriteString(parcel, application->autorestart);
  WriteString(parcel, application->onboot);
  WriteString(parcel, application->support_disable);
  WriteString(parcel, application->ui_gadget);
  WriteString(parcel, application->launch_mode);
  WriteString(parcel, application->support_ambient);
  WriteString(parcel, application->setup_appid);
  WriteString(parcel, application->alias_appid);
  WriteString(parcel, application->effective_appid);
  WriteString(parcel, application->package_type);
  WriteString(parcel, application->tep_name);
  WriteString(parcel, application->zip_mount_file);
  WriteString(parcel, application->root_path);
  WriteString(parcel, application->api_version);
  WriteString(parcel, application->for_all_users);
  WriteString(parcel, application->is_disabled);
  WriteString(parcel, application->splash_screen_display);
  WriteString(parcel, application->external_path);
  WriteString(parcel, application->package_system);
  WriteString(parcel, application->removable);
  WriteString(parcel, application->package_installed_time);
  WriteString(parcel, application->support_mode);
  WriteString(parcel, application->locale);

  WriteLabel(parcel, application->label);
  WriteIcon(parcel, application->icon);
  WriteImage(parcel, application->image);
  WriteCategory(parcel, application->category);
  WriteMetadata(parcel, application->metadata);
  //WritePermission(parcel, application->permission);
  //WriteLaunchConditions(parcel, application->launchconditions);
  //WriteNotification(parcel, application->notification);
  //WriteDatashare(parcel, application->datashare);
  WriteDatacontrol(parcel, application->datacontrol);
  WriteBackgroundCategory(parcel, application->background_category);
  WriteAppcontrol(parcel, application->appcontrol);
  WriteSplashscreens(parcel, application->splashscreens);

  return true;
}

void AppInfoParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);
  WriteInt(parcel, app_list_.size());

  for (const auto app : app_list_) {
    WriteApplication(parcel, app);
  }
}

void AppInfoParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  AbstractParcelable::ReadFromParcel(parcel);
  int len = 0;

  ReadInt(parcel, &len);

  for (int i = 0; i < len ; ++i) {
    app_list_.emplace_back(ReadApplication(parcel));
  }
}

}  // namespace parcel
}  // namespace pkgmgr_common
