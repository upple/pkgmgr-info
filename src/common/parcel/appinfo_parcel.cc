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
#include "appinfo_parcel.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

void AppInfoParcel::WriteLabel(GList* label) {
  int size = g_list_length(label);
  WriteInt(size);

  for (GList* tmp = label; tmp; tmp = tmp->next) {
    label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
    WriteString(ptr->lang);
    WriteString(ptr->name);
    WriteString(ptr->text);
  }
}

void AppInfoParcel::WriteIcon(GList* icon) {
  int size = g_list_length(icon);
  WriteInt(size);

  for (GList* tmp = icon; tmp; tmp = tmp->next) {
    icon_x* ptr = reinterpret_cast<icon_x*>(tmp->data);
    WriteString(ptr->text);
    WriteString(ptr->lang);
    WriteString(ptr->section);
    WriteString(ptr->size);
    WriteString(ptr->resolution);
    WriteString(ptr->dpi);
  }
}
void AppInfoParcel::WriteImage(GList* image) {
  int size = g_list_length(image);
  WriteInt(size);

  for (GList* tmp = image; tmp; tmp = tmp->next) {
    image_x* ptr = reinterpret_cast<image_x*>(tmp->data);
    WriteString(ptr->text);
    WriteString(ptr->lang);
    WriteString(ptr->section);
  }
}
void AppInfoParcel::WriteCategory(GList* category) {
  int size = g_list_length(category);
  WriteInt(size);
  for (GList* tmp = category; tmp; tmp = tmp->next) {
    WriteString(reinterpret_cast<char *>(tmp->data));
  }
}
void AppInfoParcel::WriteMetadata(GList* metadata) {
  int size = g_list_length(metadata);
  WriteInt(size);

  for (GList* tmp = metadata; tmp; tmp = tmp->next) {
    metadata_x* ptr = reinterpret_cast<metadata_x*>(tmp->data);
    WriteString(ptr->key);
    WriteString(ptr->value);
  }
}

void AppInfoParcel::WritePermission(GList* permission) {
//   int size = g_list_length(permission);
//    WriteInt(size);
//
//   for (GList* tmp = permission; tmp; tmp = tmp->next) {
//     label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
//     label->lang = ReadString();
//     label->name = ReadString();
//     label->text = ReadString();//
//   }
}

void AppInfoParcel::WriteLaunchConditions(GList* launchconditions) {
//  int size = g_list_length(launchconditions);
//    WriteInt(size);
//
//  for (GList* tmp = launchconditions; tmp; tmp = tmp->next) {
//    label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
//    label->lang = ReadString();
//    label->name = ReadString();
//    label->text = ReadString();//
//  }
}

void AppInfoParcel::WriteNotification(GList* notification) {
//  int size = g_list_length(notification);
//    WriteInt(size);
//
//  for (GList* tmp = notification; tmp; tmp = tmp->next) {
//    label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
//    label->lang = ReadString();
//    label->name = ReadString();
//    label->text = ReadString();//
//  }
}

void AppInfoParcel::WriteDatashare(GList* datashare) {
//  int size = g_list_length(datashare);
//    WriteInt(size);
//
//  for (GList* tmp = datashare; tmp; tmp = tmp->next) {
//    label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
//    label->lang = ReadString();
//    label->name = ReadString();
//    label->text = ReadString();//
//  }
}

void AppInfoParcel::WriteDatacontrol(GList* datacontrol) {
  int size = g_list_length(datacontrol);
  WriteInt(size);

  for (GList* tmp = datacontrol; tmp; tmp = tmp->next) {
    datacontrol_x* ptr = reinterpret_cast<datacontrol_x*>(tmp->data);
    WriteString(ptr->providerid);
    WriteString(ptr->access);
    WriteString(ptr->type);
    WriteString(ptr->trusted);
    WriteInt(g_list_length(ptr->privileges));
    for (GList* tmp = ptr->privileges; tmp; tmp = tmp->next)
      WriteString(reinterpret_cast<char *>(tmp->data));
  }
}

void AppInfoParcel::WriteBackgroundCategory(GList* backgroundcategory) {
  int size = g_list_length(backgroundcategory);
  WriteInt(size);
  for (GList* tmp = backgroundcategory; tmp; tmp = tmp->next)
    WriteString(reinterpret_cast<char *>(tmp->data));
}

void AppInfoParcel::WriteAppcontrol(GList* appcontrol) {
  int size = g_list_length(appcontrol);
  WriteInt(size);

  for (GList* tmp = appcontrol; tmp; tmp = tmp->next) {
    appcontrol_x* ptr = reinterpret_cast<appcontrol_x*>(tmp->data);
    WriteString(ptr->operation);
    WriteString(ptr->uri);
    WriteString(ptr->mime);
    WriteString(ptr->visibility);
    WriteString(ptr->id);
    WriteInt(g_list_length(ptr->privileges));
    for (GList* tmp = ptr->privileges; tmp; tmp = tmp->next)
      WriteString(reinterpret_cast<char *>(tmp->data));
  }
}

void AppInfoParcel::WriteSplashscreens(GList* splashscreens) {
  int size = g_list_length(splashscreens);
  WriteInt(size);

  for (GList* tmp = splashscreens; tmp; tmp = tmp->next) {
    splashscreen_x* ptr = reinterpret_cast<splashscreen_x*>(tmp->data);
    WriteString(ptr->src);
    WriteString(ptr->type);
    WriteString(ptr->dpi);
    WriteString(ptr->orientation);
    WriteString(ptr->indicatordisplay);
    WriteString(ptr->operation);
    WriteString(ptr->color_depth);
  }
}

void AppInfoParcel::ReadLabel(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
    label->lang = ReadString();
    label->name = ReadString();
    label->text = ReadString();

    *list = g_list_append(*list, label);
  }
}

void AppInfoParcel::ReadIcon(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    icon_x* icon = reinterpret_cast<icon_x*>(calloc(1, sizeof(icon_x)));
    icon->text = ReadString();
    icon->lang = ReadString();
    icon->section = ReadString();
    icon->size = ReadString();
    icon->resolution = ReadString();
    icon->dpi = ReadString();

    *list = g_list_append(*list, icon);
  }
}

void AppInfoParcel::ReadImage(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    image_x* image = reinterpret_cast<image_x*>(calloc(1, sizeof(image_x)));
    image->text = ReadString();
    image->lang = ReadString();
    image->section = ReadString();

    *list = g_list_append(*list, image);
  }
}

void AppInfoParcel::ReadCategory(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    *list = g_list_append(*list, ReadString());
  }
}

void AppInfoParcel::ReadMetadata(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    metadata_x* metadata = reinterpret_cast<metadata_x*>(calloc(1, sizeof(metadata_x)));
    metadata->key = ReadString();
    metadata->value = ReadString();

    *list = g_list_append(*list, metadata);
  }
}

void AppInfoParcel::ReadPermission(GList** list) {
//   int size = ReadInt();
//
//   for (int i = 0; i < size; ++i) {
//     label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
//     label->lang = ReadString();
//     label->name = ReadString();
//     label->text = ReadString();
//
//     *list = g_list_append(*list, label);
//   }
}

void AppInfoParcel::ReadLaunchConditions(GList** list) {
//  int size = ReadInt();
//
//  for (int i = 0; i < size; ++i) {
//    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
//    label->lang = ReadString();
//    label->name = ReadString();
//    label->text = ReadString();
//
//    *list = g_list_append(*list, label);
//  }
}

void AppInfoParcel::ReadNotification(GList** list) {
//  int size = ReadInt();
//
//  for (int i = 0; i < size; ++i) {
//    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
//    label->lang = ReadString();
//    label->name = ReadString();
//    label->text = ReadString();
//
//    *list = g_list_append(*list, label);
//  }
}

void AppInfoParcel::ReadDatashare(GList** list) {
//  int size = ReadInt();
//
//  for (int i = 0; i < size; ++i) {
//    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
//    label->lang = ReadString();
//    label->name = ReadString();
//    label->text = ReadString();
//
//    *list = g_list_append(*list, label);
//  }
}

void AppInfoParcel::ReadDatacontrol(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    datacontrol_x* datacontrol = reinterpret_cast<datacontrol_x*>(calloc(1, sizeof(datacontrol_x)));
    datacontrol->providerid = ReadString();
    datacontrol->access = ReadString();
    datacontrol->type = ReadString();
    datacontrol->trusted = ReadString();
    int privilege_size = ReadInt();
    for (int i = 0; i < privilege_size; ++i) {
      datacontrol->privileges = g_list_append(datacontrol->privileges, ReadString());
    }

    *list = g_list_append(*list, datacontrol);
  }
}
void AppInfoParcel::ReadBackgroundCategory(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    *list = g_list_append(*list, ReadString());
  }
}
void AppInfoParcel::ReadAppcontrol(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    appcontrol_x* appcontrol = reinterpret_cast<appcontrol_x*>(calloc(1, sizeof(appcontrol_x)));
    appcontrol->operation = ReadString();
    appcontrol->uri = ReadString();
    appcontrol->mime = ReadString();
    appcontrol->visibility = ReadString();
    appcontrol->id = ReadString();
    int privilege_len = ReadInt();
    for (int i = 0; i < privilege_len; ++i)
      appcontrol->privileges = g_list_append(appcontrol->privileges, ReadString());

    *list = g_list_append(*list, appcontrol);
  }
}
void AppInfoParcel::ReadSplashscreens(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    splashscreen_x* splashscreen = reinterpret_cast<splashscreen_x*>(calloc(1, sizeof(splashscreen_x)));
    splashscreen->src = ReadString();
    splashscreen->type = ReadString();
    splashscreen->dpi = ReadString();
    splashscreen->orientation = ReadString();
    splashscreen->indicatordisplay = ReadString();
    splashscreen->operation = ReadString();
    splashscreen->color_depth = ReadString();

    *list = g_list_append(*list, splashscreen);
  }
}

AppInfoParcel::AppInfoParcel(
    const unsigned char* buf, unsigned int size) : AbstractParcel(buf, size) {}

AppInfoParcel::AppInfoParcel(std::vector<application_x *>&& app_list)
    : app_list_(std::move(app_list)) {}

const std::vector<application_x *> AppInfoParcel::GetAppInfo() {
  return app_list_;
}

const std::vector<unsigned char>& AppInfoParcel::Serialize() {
  WriteInt(app_list_.size());

  for (auto app : app_list_) {
    WriteApplication(app);
  }

  return data_;
}

application_x *AppInfoParcel::ReadApplication() {
  application_x* application =
      reinterpret_cast<application_x*>(calloc(1, sizeof(application_x)));

  application->appid = ReadString();
  application->exec = ReadString();
  application->nodisplay = ReadString();
  application->multiple = ReadString();
  application->taskmanage = ReadString();
  application->type = ReadString();
  application->categories = ReadString();
  application->extraid = ReadString();
  application->hwacceleration = ReadString();
  application->screenreader = ReadString();
  application->mainapp = ReadString();
  application->package = ReadString();
  application->recentimage = ReadString();
  application->launchcondition = ReadString();
  application->indicatordisplay = ReadString();
  application->portraitimg = ReadString();
  application->landscapeimg = ReadString();
  application->effectimage_type = ReadString();
  application->guestmode_visibility = ReadString();
  application->component = ReadString();
  application->permission_type = ReadString();
  application->component_type = ReadString();
  application->preload = ReadString();
  application->submode = ReadString();
  application->submode_mainid = ReadString();
  application->process_pool = ReadString();
  application->installed_storage = ReadString();
  application->autorestart = ReadString();
  application->onboot = ReadString();
  application->support_disable = ReadString();
  application->ui_gadget = ReadString();
  application->launch_mode = ReadString();
  application->support_ambient = ReadString();
  application->setup_appid = ReadString();
  application->alias_appid = ReadString();
  application->effective_appid = ReadString();
  application->package_type = ReadString();
  application->tep_name = ReadString();
  application->zip_mount_file = ReadString();
  application->root_path = ReadString();
  application->api_version = ReadString();
  application->for_all_users = ReadString();
  application->is_disabled = ReadString();
  application->splash_screen_display = ReadString();
  application->external_path = ReadString();
  application->package_system = ReadString();
  application->removable = ReadString();
  application->package_installed_time = ReadString();
  application->support_mode = ReadString();
  ReadLabel(&application->label);
  ReadIcon(&application->icon);
  ReadImage(&application->image);
  ReadCategory(&application->category);
  ReadMetadata(&application->metadata);
  //ReadPermission(&application->permission);
  //ReadLaunchConditions(&application->launchconditions);
  //ReadNotification(&application->notification);
  //ReadDatashare(&application->datashare);
  ReadDatacontrol(&application->datacontrol);
  ReadBackgroundCategory(&application->background_category);
  ReadAppcontrol(&application->appcontrol);
  ReadSplashscreens(&application->splashscreens);

  return application;
}

bool AppInfoParcel::WriteApplication(application_x *application) {
  WriteString(application->appid);
  WriteString(application->exec);
  WriteString(application->nodisplay);
  WriteString(application->multiple);
  WriteString(application->taskmanage);
  WriteString(application->type);
  WriteString(application->categories);
  WriteString(application->extraid);
  WriteString(application->hwacceleration);
  WriteString(application->screenreader);
  WriteString(application->mainapp);
  WriteString(application->package);
  WriteString(application->recentimage);
  WriteString(application->launchcondition);
  WriteString(application->indicatordisplay);
  WriteString(application->portraitimg);
  WriteString(application->landscapeimg);
  WriteString(application->effectimage_type);
  WriteString(application->guestmode_visibility);
  WriteString(application->component);
  WriteString(application->permission_type);
  WriteString(application->component_type);
  WriteString(application->preload);
  WriteString(application->submode);
  WriteString(application->submode_mainid);
  WriteString(application->process_pool);
  WriteString(application->installed_storage);
  WriteString(application->autorestart);
  WriteString(application->onboot);
  WriteString(application->support_disable);
  WriteString(application->ui_gadget);
  WriteString(application->launch_mode);
  WriteString(application->support_ambient);
  WriteString(application->setup_appid);
  WriteString(application->alias_appid);
  WriteString(application->effective_appid);
  WriteString(application->package_type);
  WriteString(application->tep_name);
  WriteString(application->zip_mount_file);
  WriteString(application->root_path);
  WriteString(application->api_version);
  WriteString(application->for_all_users);
  WriteString(application->is_disabled);
  WriteString(application->splash_screen_display);
  WriteString(application->external_path);
  WriteString(application->package_system);
  WriteString(application->removable);
  WriteString(application->package_installed_time);
  WriteString(application->support_mode);

  WriteLabel(application->label);
  WriteIcon(application->icon);
  WriteImage(application->image);
  WriteCategory(application->category);
  WriteMetadata(application->metadata);
  //WritePermission(application->permission);
  //WriteLaunchConditions(application->launchconditions);
  //WriteNotification(application->notification);
  //WriteDatashare(application->datashare);
  WriteDatacontrol(application->datacontrol);
  WriteBackgroundCategory(application->background_category);
  WriteAppcontrol(application->appcontrol);
  WriteSplashscreens(application->splashscreens);

  return true;
}

std::unique_ptr<AppInfoParcel>
    AppInfoParcel::Create(const unsigned char* buf, unsigned int size) {
  AppInfoParcel parcel(buf, size);
  std::vector<application_x *> app_list;

  int len = parcel.ReadInt();

  for (int i = 0; i < len ; ++i) {
    app_list.emplace_back(parcel.ReadApplication());
  }

  return std::make_unique<AppInfoParcel>(std::move(app_list));
}

std::unique_ptr<AbstractParcel> AppInfoParcel::Factory::CreateParcel() {
  return nullptr;
}

}  // namespace parcel
}  // namespace pkgmgr_common
