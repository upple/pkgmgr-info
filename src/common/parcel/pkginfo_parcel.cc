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
#include "pkginfo_parcel.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

#include "appinfo_parcel.hh"

namespace pkgmgr_common {
namespace parcel {

void PkgInfoParcel::WriteIcon(GList* icon) {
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

void PkgInfoParcel::WriteLabel(GList* label) {
  int size = g_list_length(label);
  WriteInt(size);

  for (GList* tmp = label; tmp; tmp = tmp->next) {
    label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
    WriteString(ptr->lang);
    WriteString(ptr->name);
    WriteString(ptr->text);
  }
}

void PkgInfoParcel::WriteAuthor(GList* author) {
  int size = g_list_length(author);
  WriteInt(size);

  for (GList* tmp = author; tmp; tmp = tmp->next) {
    author_x* ptr = reinterpret_cast<author_x*>(tmp->data);
    WriteString(ptr->email);
    WriteString(ptr->href);
    WriteString(ptr->text);
    WriteString(ptr->lang);
  }
}

void PkgInfoParcel::WriteDescription(GList* description) {
  int size = g_list_length(description);
  WriteInt(size);

  for (GList* tmp = description; tmp; tmp = tmp->next) {
    description_x* ptr = reinterpret_cast<description_x*>(tmp->data);
    WriteString(ptr->name);
    WriteString(ptr->text);
    WriteString(ptr->lang);
  }
}

void PkgInfoParcel::WriteLicense(GList* license) {
  return;
}

void PkgInfoParcel::WritePrivileges(GList* privileges) {
  int size = g_list_length(privileges);
  WriteInt(size);

  for (GList* tmp = privileges; tmp; tmp = tmp->next) {
    privilege_x* ptr = reinterpret_cast<privilege_x*>(tmp->data);
    WriteString(ptr->type);
    WriteString(ptr->value);
  }
}

void PkgInfoParcel::WriteAppdefinedPrivileges(
    GList* appdefined_privileges) {
  int size = g_list_length(appdefined_privileges);
  WriteInt(size);

  for (GList* tmp = appdefined_privileges; tmp; tmp = tmp->next) {
    appdefined_privilege_x* ptr =
        reinterpret_cast<appdefined_privilege_x*>(tmp->data);
    WriteString(ptr->type);
    WriteString(ptr->value);
    WriteString(ptr->license);
  }
}

void PkgInfoParcel::WriteProvidesAppdefinedPrivileges(
    GList* provides_appdefined_privileges) {
  int size = g_list_length(provides_appdefined_privileges);
  WriteInt(size);

  for (GList* tmp = provides_appdefined_privileges; tmp; tmp = tmp->next) {
    appdefined_privilege_x* ptr =
        reinterpret_cast<appdefined_privilege_x*>(tmp->data);
    WriteString(ptr->type);
    WriteString(ptr->value);
    WriteString(ptr->license);
  }
}

void PkgInfoParcel::WriteApplication(GList* application) {
  std::vector<application_x *> app_vt;

  for (GList* tmp = application; tmp; tmp = tmp->next) {
    application_x* ptr = reinterpret_cast<application_x*>(tmp->data);
    app_vt.push_back(ptr);
  }

  auto app_list = std::make_unique<AppInfoParcel>(std::move(app_vt));

  WriteParcel(std::move(app_list));
}

void PkgInfoParcel::WriteCompatibility(
    GList* compatibility) {
  return;
}

void PkgInfoParcel::WriteDeviceprofile(
    GList* deviceprofile) {
  int size = g_list_length(deviceprofile);
  WriteInt(size);

  for (GList* tmp = deviceprofile; tmp; tmp = tmp->next)
    WriteString(reinterpret_cast<char *>(tmp->data));
}

void PkgInfoParcel::WriteDependencies(GList* dependencies) {
  int size = g_list_length(dependencies);
  WriteInt(size);

  for (GList* tmp = dependencies; tmp; tmp = tmp->next) {
    dependency_x* ptr = reinterpret_cast<dependency_x*>(tmp->data);
    WriteString(ptr->depends_on);
    WriteString(ptr->type);
    WriteString(ptr->required_version);
  }
}

void PkgInfoParcel::WritePlugin(GList* plugin) {
  int size = g_list_length(plugin);
  WriteInt(size);

  for (GList* tmp = plugin; tmp; tmp = tmp->next) {
    plugin_x* ptr = reinterpret_cast<plugin_x*>(tmp->data);
    WriteString(ptr->pkgid);
    WriteString(ptr->appid);
    WriteString(ptr->plugin_type);
    WriteString(ptr->plugin_name);
  }
}

void PkgInfoParcel::WritePackage(package_x *package) {
  WriteString(package->for_all_users);
  WriteString(package->package);
  WriteString(package->version);
  WriteString(package->installlocation);
  WriteString(package->ns);
  WriteString(package->removable);
  WriteString(package->preload);
  WriteString(package->readonly);
  WriteString(package->update);
  WriteString(package->appsetting);
  WriteString(package->system);
  WriteString(package->type);
  WriteString(package->package_size);
  WriteString(package->installed_time);
  WriteString(package->installed_storage);
  WriteString(package->storeclient_id);
  WriteString(package->mainapp_id);
  WriteString(package->package_url);
  WriteString(package->root_path);
  WriteString(package->csc_path);
  WriteString(package->nodisplay_setting);
  WriteString(package->support_mode);
  WriteString(package->support_disable);
  WriteString(package->api_version);
  WriteString(package->tep_name);
  WriteString(package->zip_mount_file);
  WriteString(package->backend_installer);
  WriteString(package->external_path);
  WriteString(package->use_system_certs);
  WriteIcon(package->icon);
  WriteLabel(package->label);
  WriteAuthor(package->author);
  WriteDescription(package->description);
  //WriteLicense(package->license);
  WritePrivileges(package->privileges);
  WriteAppdefinedPrivileges(package->appdefined_privileges);
  WriteProvidesAppdefinedPrivileges(package->provides_appdefined_privileges);
  WriteApplication(package->application);
  //WriteCompatibility(package->compatibility);
  WriteDeviceprofile(package->deviceprofile);
  WriteDependencies(package->dependencies);
  WritePlugin(package->plugin);
}

void PkgInfoParcel::ReadIcon(GList** list) {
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

void PkgInfoParcel::ReadLabel(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
    label->lang = ReadString();
    label->name = ReadString();
    label->text = ReadString();

    *list = g_list_append(*list, label);
  }
}

void PkgInfoParcel::ReadAuthor(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    author_x* author = reinterpret_cast<author_x*>(calloc(1, sizeof(author_x)));
    author->email = ReadString();
    author->href = ReadString();
    author->text = ReadString();
    author->lang = ReadString();

    *list = g_list_append(*list, author);
  }
}

void PkgInfoParcel::ReadDescription(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    description_x* description =
        reinterpret_cast<description_x*>(calloc(1, sizeof(description_x)));
    description->name = ReadString();
    description->text = ReadString();
    description->lang = ReadString();

    *list = g_list_append(*list, description);
  }
}

void PkgInfoParcel::ReadLicense(GList** list) {
  return;
}

void PkgInfoParcel::ReadPrivileges(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    privilege_x* privilege =
        reinterpret_cast<privilege_x*>(calloc(1, sizeof(privilege_x)));
    privilege->type = ReadString();
    privilege->value = ReadString();

    *list = g_list_append(*list, privilege);
  }
}

void PkgInfoParcel::ReadAppdefinedPrivileges(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    appdefined_privilege_x* appdefined_privilege =
        reinterpret_cast<appdefined_privilege_x*>(
            calloc(1, sizeof(appdefined_privilege_x)));
    appdefined_privilege->type = ReadString();
    appdefined_privilege->value = ReadString();
    appdefined_privilege->license = ReadString();

    *list = g_list_append(*list, appdefined_privilege);
  }
}

void PkgInfoParcel::ReadProvidesAppdefinedPrivileges(
    GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    appdefined_privilege_x* appdefined_privilege =
        reinterpret_cast<appdefined_privilege_x*>(
            calloc(1, sizeof(appdefined_privilege_x)));
    appdefined_privilege->type = ReadString();
    appdefined_privilege->value = ReadString();
    appdefined_privilege->license = ReadString();

    *list = g_list_append(*list, appdefined_privilege);
  }
}

void PkgInfoParcel::ReadApplication(GList** list) {
  const unsigned char *buf = nullptr;
  unsigned int size = 0;
  ReadParcelRaw(&buf, &size);
  auto appinfo_parcel = AppInfoParcel::Create(buf, size);
  auto appinfo_list = appinfo_parcel->GetAppInfo();

  for (const auto& application : appinfo_list)
    *list = g_list_append(*list, application);
}

void PkgInfoParcel::ReadCompatibility(GList** list) {
  return;
}

void PkgInfoParcel::ReadDeviceprofile(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i)
    *list = g_list_append(*list, ReadString());
}

void PkgInfoParcel::ReadDependencies(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    dependency_x* dependendy =
        reinterpret_cast<dependency_x*>(calloc(1, sizeof(dependency_x)));
    dependendy->depends_on = ReadString();
    dependendy->type = ReadString();
    dependendy->required_version = ReadString();

    *list = g_list_append(*list, dependendy);
  }
}

void PkgInfoParcel::ReadPlugin(GList** list) {
  int size = ReadInt();

  for (int i = 0; i < size; ++i) {
    plugin_x* plugin = reinterpret_cast<plugin_x*>(calloc(1, sizeof(plugin_x)));
    plugin->pkgid = ReadString();
    plugin->appid = ReadString();
    plugin->plugin_type = ReadString();
    plugin->plugin_name = ReadString();

    *list = g_list_append(*list, plugin);
  }
}

package_x *PkgInfoParcel::ReadPackage() {
  package_x* package =
      reinterpret_cast<package_x*>(calloc(1, sizeof(package_x)));

  package->for_all_users = ReadString();
  package->package = ReadString();
  package->version = ReadString();
  package->installlocation = ReadString();
  package->ns = ReadString();
  package->removable = ReadString();
  package->preload = ReadString();
  package->readonly = ReadString();
  package->update = ReadString();
  package->appsetting = ReadString();
  package->system = ReadString();
  package->type = ReadString();
  package->package_size = ReadString();
  package->installed_time = ReadString();
  package->installed_storage = ReadString();
  package->storeclient_id = ReadString();
  package->mainapp_id = ReadString();
  package->package_url = ReadString();
  package->root_path = ReadString();
  package->csc_path = ReadString();
  package->nodisplay_setting = ReadString();
  package->support_mode = ReadString();
  package->support_disable = ReadString();
  package->api_version = ReadString();
  package->tep_name = ReadString();
  package->zip_mount_file = ReadString();
  package->backend_installer = ReadString();
  package->external_path = ReadString();
  package->use_system_certs = ReadString();
  ReadIcon(&package->icon);
  ReadLabel(&package->label);
  ReadAuthor(&package->author);
  ReadDescription(&package->description);
  //ReadLicense(&package->license);
  ReadPrivileges(&package->privileges);
  ReadAppdefinedPrivileges(&package->appdefined_privileges);
  ReadProvidesAppdefinedPrivileges(&package->provides_appdefined_privileges);
  ReadApplication(&package->application);
  //ReadCompatibility(&package->compatibility);
  ReadDeviceprofile(&package->deviceprofile);
  ReadDependencies(&package->dependencies);
  ReadPlugin(&package->plugin);

  return package;
}

PkgInfoParcel::PkgInfoParcel(
    const unsigned char* buf, unsigned int size) : AbstractParcel(buf, size) {}

PkgInfoParcel::PkgInfoParcel(std::vector<package_x *>&& pkg_list)
    : pkg_list_(std::move(pkg_list)) {}

const std::vector<unsigned char>& PkgInfoParcel::Serialize() {
  WriteInt(pkg_list_.size());

  for (auto pkg : pkg_list_) {
    WritePackage(pkg);
  }

  return data_;
}

const std::vector<package_x *> PkgInfoParcel::GetPkgInfo() {
  return pkg_list_;
}

std::unique_ptr<PkgInfoParcel> PkgInfoParcel::Create(
    const unsigned char* buf, unsigned int size) {
  PkgInfoParcel parcel(buf, size);
  std::vector<package_x *> pkg_list;

  int len = parcel.ReadInt();

  for (int i = 0; i < len ; ++i) {
    pkg_list.emplace_back(parcel.ReadPackage());
  }

  return std::make_unique<PkgInfoParcel>(std::move(pkg_list));
}

std::unique_ptr<AbstractParcel> PkgInfoParcel::Factory::CreateParcel() {
  return nullptr;
}

}  // namespace parcel
}  // namespace pkgmgr_common
