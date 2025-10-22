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

#include "pkginfo_parcelable.hh"

#include <vector>

#include "appinfo_parcelable.hh"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

void PkgInfoParcelable::WriteIcon(tizen_base::Parcel* parcel,
                                  GList* icon) const {
  WriteInt(parcel, g_list_length(icon));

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

void PkgInfoParcelable::WriteLabel(tizen_base::Parcel* parcel,
                                   GList* label) const {
  WriteInt(parcel, g_list_length(label));

  for (GList* tmp = label; tmp; tmp = tmp->next) {
    label_x* ptr = reinterpret_cast<label_x*>(tmp->data);
    WriteString(parcel, ptr->lang);
    WriteString(parcel, ptr->name);
    WriteString(parcel, ptr->text);
  }
}

void PkgInfoParcelable::WriteAuthor(tizen_base::Parcel* parcel,
                                    GList* author) const {
  WriteInt(parcel, g_list_length(author));

  for (GList* tmp = author; tmp; tmp = tmp->next) {
    author_x* ptr = reinterpret_cast<author_x*>(tmp->data);
    WriteString(parcel, ptr->email);
    WriteString(parcel, ptr->href);
    WriteString(parcel, ptr->text);
    WriteString(parcel, ptr->lang);
  }
}

void PkgInfoParcelable::WriteDescription(tizen_base::Parcel* parcel,
                                         GList* description) const {
  WriteInt(parcel, g_list_length(description));

  for (GList* tmp = description; tmp; tmp = tmp->next) {
    description_x* ptr = reinterpret_cast<description_x*>(tmp->data);
    WriteString(parcel, ptr->name);
    WriteString(parcel, ptr->text);
    WriteString(parcel, ptr->lang);
  }
}

void PkgInfoParcelable::WriteLicense(tizen_base::Parcel* parcel,
                                     GList* license) const {
  return;
}

void PkgInfoParcelable::WritePrivileges(tizen_base::Parcel* parcel,
                                        GList* privileges) const {
  WriteInt(parcel, g_list_length(privileges));

  for (GList* tmp = privileges; tmp; tmp = tmp->next) {
    privilege_x* ptr = reinterpret_cast<privilege_x*>(tmp->data);
    WriteString(parcel, ptr->type);
    WriteString(parcel, ptr->value);
  }
}

void PkgInfoParcelable::WriteAppdefinedPrivileges(
    tizen_base::Parcel* parcel, GList* appdefined_privileges) const {
  WriteInt(parcel, g_list_length(appdefined_privileges));

  for (GList* tmp = appdefined_privileges; tmp; tmp = tmp->next) {
    appdefined_privilege_x* ptr =
        reinterpret_cast<appdefined_privilege_x*>(tmp->data);
    WriteString(parcel, ptr->type);
    WriteString(parcel, ptr->value);
    WriteString(parcel, ptr->license);
  }
}

void PkgInfoParcelable::WriteProvidesAppdefinedPrivileges(
    tizen_base::Parcel* parcel, GList* provides_appdefined_privileges) const {
  WriteInt(parcel, g_list_length(provides_appdefined_privileges));

  for (GList* tmp = provides_appdefined_privileges; tmp; tmp = tmp->next) {
    appdefined_privilege_x* ptr =
        reinterpret_cast<appdefined_privilege_x*>(tmp->data);
    WriteString(parcel, ptr->type);
    WriteString(parcel, ptr->value);
    WriteString(parcel, ptr->license);
  }
}

void PkgInfoParcelable::WriteApplication(tizen_base::Parcel* parcel,
                                         GList* application) const {
  std::vector<std::shared_ptr<application_x>> app_vt;

  for (GList* tmp = application; tmp; tmp = tmp->next) {
    application_x* ptr = reinterpret_cast<application_x*>(tmp->data);
    app_vt.emplace_back(ptr, [](application_x*) -> void {});
  }

  AppInfoParcelable apps(0, std::move(app_vt), false);

  parcel->WriteParcelable(apps);
}

void PkgInfoParcelable::WriteCompatibility(tizen_base::Parcel* parcel,
                                           GList* compatibility) const {
  return;
}

void PkgInfoParcelable::WriteDeviceprofile(tizen_base::Parcel* parcel,
                                           GList* deviceprofile) const {
  WriteInt(parcel, g_list_length(deviceprofile));

  for (GList* tmp = deviceprofile; tmp; tmp = tmp->next)
    WriteString(parcel, reinterpret_cast<char*>(tmp->data));
}

void PkgInfoParcelable::WriteDependencies(tizen_base::Parcel* parcel,
                                          GList* dependencies) const {
  WriteInt(parcel, g_list_length(dependencies));

  for (GList* tmp = dependencies; tmp; tmp = tmp->next) {
    dependency_x* ptr = reinterpret_cast<dependency_x*>(tmp->data);
    WriteString(parcel, ptr->depends_on);
    WriteString(parcel, ptr->type);
    WriteString(parcel, ptr->required_version);
  }
}

void PkgInfoParcelable::WritePlugin(tizen_base::Parcel* parcel,
                                    GList* plugin) const {
  WriteInt(parcel, g_list_length(plugin));

  for (GList* tmp = plugin; tmp; tmp = tmp->next) {
    plugin_x* ptr = reinterpret_cast<plugin_x*>(tmp->data);
    WriteString(parcel, ptr->pkgid);
    WriteString(parcel, ptr->appid);
    WriteString(parcel, ptr->plugin_type);
    WriteString(parcel, ptr->plugin_name);
  }
}

void PkgInfoParcelable::WriteResAllowedPackages(
    tizen_base::Parcel* parcel, GList* res_allowed_packages) const {
  WriteInt(parcel, g_list_length(res_allowed_packages));

  for (GList* tmp = res_allowed_packages; tmp; tmp = tmp->next) {
    res_allowed_package_x* ptr =
        reinterpret_cast<res_allowed_package_x*>(tmp->data);
    WriteString(parcel, ptr->allowed_package);

    WriteInt(parcel, g_list_length(ptr->required_privileges));
    for (GList* priv = ptr->required_privileges; priv; priv = priv->next)
      WriteString(parcel, reinterpret_cast<char*>(priv->data));
  }
}

void PkgInfoParcelable::WriteMetadata(tizen_base::Parcel* parcel,
                                      GList* metadata) const {
  WriteInt(parcel, g_list_length(metadata));

  for (GList* tmp = metadata; tmp; tmp = tmp->next) {
    metadata_x* ptr = reinterpret_cast<metadata_x*>(tmp->data);
    WriteString(parcel, ptr->key);
    WriteString(parcel, ptr->value);
  }
}

void PkgInfoParcelable::WritePackage(tizen_base::Parcel* parcel,
                                     package_x* package) const {
  WriteString(parcel, package->for_all_users);
  WriteString(parcel, package->package);
  WriteString(parcel, package->version);
  WriteString(parcel, package->installlocation);
  WriteString(parcel, package->ns);
  WriteString(parcel, package->removable);
  WriteString(parcel, package->preload);
  WriteString(parcel, package->readonly);
  WriteString(parcel, package->update);
  WriteString(parcel, package->appsetting);
  WriteString(parcel, package->system);
  WriteString(parcel, package->type);
  WriteString(parcel, package->package_size);
  WriteString(parcel, package->installed_time);
  WriteString(parcel, package->installed_storage);
  WriteString(parcel, package->storeclient_id);
  WriteString(parcel, package->mainapp_id);
  WriteString(parcel, package->package_url);
  WriteString(parcel, package->root_path);
  WriteString(parcel, package->csc_path);
  WriteString(parcel, package->nodisplay_setting);
  WriteString(parcel, package->support_mode);
  WriteString(parcel, package->support_disable);
  WriteString(parcel, package->api_version);
  WriteString(parcel, package->tep_name);
  WriteString(parcel, package->zip_mount_file);
  WriteString(parcel, package->backend_installer);
  WriteString(parcel, package->external_path);
  WriteString(parcel, package->use_system_certs);
  WriteString(parcel, package->locale);
  WriteString(parcel, package->res_type);
  WriteString(parcel, package->res_version);
  WriteString(parcel, package->lib);
  WriteString(parcel, package->is_disabled);
  WriteString(parcel, package->light_user_switch_mode);
  WriteString(parcel, package->first_installed_time);
  WriteIcon(parcel, package->icon);
  WriteLabel(parcel, package->label);
  WriteAuthor(parcel, package->author);
  WriteDescription(parcel, package->description);
  WritePrivileges(parcel, package->privileges);
  WriteAppdefinedPrivileges(parcel, package->appdefined_privileges);
  WriteProvidesAppdefinedPrivileges(parcel,
                                    package->provides_appdefined_privileges);
  WriteApplication(parcel, package->application);
  WriteDeviceprofile(parcel, package->deviceprofile);
  WriteDependencies(parcel, package->dependencies);
  WritePlugin(parcel, package->plugin);
  WriteResAllowedPackages(parcel, package->res_allowed_packages);
  WriteMetadata(parcel, package->metadata);
}

void PkgInfoParcelable::ReadIcon(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    icon_x* icon = reinterpret_cast<icon_x*>(calloc(1, sizeof(icon_x)));
    if (!icon) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &icon->text);
    ReadString(parcel, &icon->lang);
    ReadString(parcel, &icon->section);
    ReadString(parcel, &icon->size);
    ReadString(parcel, &icon->resolution);
    ReadString(parcel, &icon->dpi);

    *list = g_list_append(*list, icon);
  }
}

void PkgInfoParcelable::ReadLabel(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    label_x* label = reinterpret_cast<label_x*>(calloc(1, sizeof(label_x)));
    if (!label) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &label->lang);
    ReadString(parcel, &label->name);
    ReadString(parcel, &label->text);

    *list = g_list_append(*list, label);
  }
}

void PkgInfoParcelable::ReadAuthor(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    author_x* author = reinterpret_cast<author_x*>(calloc(1, sizeof(author_x)));
    if (!author) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &author->email);
    ReadString(parcel, &author->href);
    ReadString(parcel, &author->text);
    ReadString(parcel, &author->lang);

    *list = g_list_append(*list, author);
  }
}

void PkgInfoParcelable::ReadDescription(tizen_base::Parcel* parcel,
                                        GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    description_x* description =
        reinterpret_cast<description_x*>(calloc(1, sizeof(description_x)));
    if (!description) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &description->name);
    ReadString(parcel, &description->text);
    ReadString(parcel, &description->lang);

    *list = g_list_append(*list, description);
  }
}

void PkgInfoParcelable::ReadLicense(tizen_base::Parcel* parcel, GList** list) {
  return;
}

void PkgInfoParcelable::ReadPrivileges(tizen_base::Parcel* parcel,
                                       GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    privilege_x* privilege =
        reinterpret_cast<privilege_x*>(calloc(1, sizeof(privilege_x)));
    if (!privilege) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &privilege->type);
    ReadString(parcel, &privilege->value);

    *list = g_list_append(*list, privilege);
  }
}

void PkgInfoParcelable::ReadAppdefinedPrivileges(tizen_base::Parcel* parcel,
                                                 GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    appdefined_privilege_x* appdefined_privilege =
        reinterpret_cast<appdefined_privilege_x*>(
            calloc(1, sizeof(appdefined_privilege_x)));
    if (!appdefined_privilege) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &appdefined_privilege->type);
    ReadString(parcel, &appdefined_privilege->value);
    ReadString(parcel, &appdefined_privilege->license);

    *list = g_list_append(*list, appdefined_privilege);
  }
}

void PkgInfoParcelable::ReadProvidesAppdefinedPrivileges(
    tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    appdefined_privilege_x* appdefined_privilege =
        reinterpret_cast<appdefined_privilege_x*>(
            calloc(1, sizeof(appdefined_privilege_x)));
    if (!appdefined_privilege) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &appdefined_privilege->type);
    ReadString(parcel, &appdefined_privilege->value);
    ReadString(parcel, &appdefined_privilege->license);

    *list = g_list_append(*list, appdefined_privilege);
  }
}

void PkgInfoParcelable::ReadApplication(tizen_base::Parcel* parcel,
                                        GList** list) {
  AppInfoParcelable apps;
  parcel->ReadParcelable(&apps);

  std::vector<std::shared_ptr<application_x>> vt = apps.ExtractAppInfo();

  for (auto& application : vt) *list = g_list_append(*list, application.get());
}

void PkgInfoParcelable::ReadCompatibility(tizen_base::Parcel* parcel,
                                          GList** list) {
  return;
}

void PkgInfoParcelable::ReadDeviceprofile(tizen_base::Parcel* parcel,
                                          GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    char* device_profile = nullptr;
    ReadString(parcel, &device_profile);
    *list = g_list_append(*list, device_profile);
  }
}

void PkgInfoParcelable::ReadDependencies(tizen_base::Parcel* parcel,
                                         GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    dependency_x* dependendy =
        reinterpret_cast<dependency_x*>(calloc(1, sizeof(dependency_x)));
    if (!dependendy) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &dependendy->depends_on);
    ReadString(parcel, &dependendy->type);
    ReadString(parcel, &dependendy->required_version);

    *list = g_list_append(*list, dependendy);
  }
}

void PkgInfoParcelable::ReadPlugin(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    plugin_x* plugin = reinterpret_cast<plugin_x*>(calloc(1, sizeof(plugin_x)));
    if (!plugin) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &plugin->pkgid);
    ReadString(parcel, &plugin->appid);
    ReadString(parcel, &plugin->plugin_type);
    ReadString(parcel, &plugin->plugin_name);

    *list = g_list_append(*list, plugin);
  }
}

void PkgInfoParcelable::ReadResAllowedPackages(tizen_base::Parcel* parcel,
                                               GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    res_allowed_package_x* res_allowed_package =
        reinterpret_cast<res_allowed_package_x*>(
            calloc(1, sizeof(res_allowed_package_x)));
    if (!res_allowed_package) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &res_allowed_package->allowed_package);

    int priv_len;
    GList* priv_list = nullptr;
    ReadInt(parcel, &priv_len);
    for (int i = 0; i < priv_len; ++i) {
      char* priv = nullptr;
      ReadString(parcel, &priv);
      priv_list = g_list_prepend(priv_list, priv);
    }
    res_allowed_package->required_privileges = priv_list;

    *list = g_list_prepend(*list, res_allowed_package);
  }
}

void PkgInfoParcelable::ReadMetadata(tizen_base::Parcel* parcel, GList** list) {
  int size = 0;
  ReadInt(parcel, &size);

  for (int i = 0; i < size; ++i) {
    metadata_x* metadata =
        reinterpret_cast<metadata_x*>(calloc(1, sizeof(metadata_x)));
    if (!metadata) {
      _LOGE("Out of memory");
      return;
    }
    ReadString(parcel, &metadata->key);
    ReadString(parcel, &metadata->value);

    *list = g_list_append(*list, metadata);
  }
}

package_x* PkgInfoParcelable::ReadPackage(tizen_base::Parcel* parcel) {
  package_x* package =
      reinterpret_cast<package_x*>(calloc(1, sizeof(package_x)));
  if (!package) {
    _LOGE("Out of memory");
    return nullptr;
  }

  ReadString(parcel, &package->for_all_users);
  ReadString(parcel, &package->package);
  ReadString(parcel, &package->version);
  ReadString(parcel, &package->installlocation);
  ReadString(parcel, &package->ns);
  ReadString(parcel, &package->removable);
  ReadString(parcel, &package->preload);
  ReadString(parcel, &package->readonly);
  ReadString(parcel, &package->update);
  ReadString(parcel, &package->appsetting);
  ReadString(parcel, &package->system);
  ReadString(parcel, &package->type);
  ReadString(parcel, &package->package_size);
  ReadString(parcel, &package->installed_time);
  ReadString(parcel, &package->installed_storage);
  ReadString(parcel, &package->storeclient_id);
  ReadString(parcel, &package->mainapp_id);
  ReadString(parcel, &package->package_url);
  ReadString(parcel, &package->root_path);
  ReadString(parcel, &package->csc_path);
  ReadString(parcel, &package->nodisplay_setting);
  ReadString(parcel, &package->support_mode);
  ReadString(parcel, &package->support_disable);
  ReadString(parcel, &package->api_version);
  ReadString(parcel, &package->tep_name);
  ReadString(parcel, &package->zip_mount_file);
  ReadString(parcel, &package->backend_installer);
  ReadString(parcel, &package->external_path);
  ReadString(parcel, &package->use_system_certs);
  ReadString(parcel, &package->locale);
  ReadString(parcel, &package->res_type);
  ReadString(parcel, &package->res_version);
  ReadString(parcel, &package->lib);
  ReadString(parcel, &package->is_disabled);
  ReadString(parcel, &package->light_user_switch_mode);
  ReadString(parcel, &package->first_installed_time);
  ReadIcon(parcel, &package->icon);
  ReadLabel(parcel, &package->label);
  ReadAuthor(parcel, &package->author);
  ReadDescription(parcel, &package->description);
  ReadPrivileges(parcel, &package->privileges);
  ReadAppdefinedPrivileges(parcel, &package->appdefined_privileges);
  ReadProvidesAppdefinedPrivileges(parcel,
                                   &package->provides_appdefined_privileges);
  ReadApplication(parcel, &package->application);
  ReadDeviceprofile(parcel, &package->deviceprofile);
  ReadDependencies(parcel, &package->dependencies);
  ReadPlugin(parcel, &package->plugin);
  ReadResAllowedPackages(parcel, &package->res_allowed_packages);
  ReadMetadata(parcel, &package->metadata);

  return package;
}

PkgInfoParcelable::PkgInfoParcelable()
    : AbstractParcelable(0, ParcelableType::PkgInfo),
      write_type_(PkgWriteType::None),
      auto_release_(true) {}

PkgInfoParcelable::PkgInfoParcelable(
    uid_t uid, std::vector<std::shared_ptr<package_x>> pkg_list,
    PkgWriteType write_type, bool auto_release)
    : AbstractParcelable(uid, ParcelableType::PkgInfo),
      pkg_list_(std::move(pkg_list)),
      write_type_(write_type),
      auto_release_(auto_release) {}

PkgInfoParcelable::PkgInfoParcelable(
    int ret, std::vector<std::shared_ptr<package_x>> pkg_list,
    bool auto_release)
    : AbstractParcelable(0, ParcelableType::PkgInfo, ret),
      pkg_list_(std::move(pkg_list)),
      write_type_(PkgWriteType::None),
      auto_release_(auto_release) {}

PkgInfoParcelable::~PkgInfoParcelable() {}

const std::vector<std::shared_ptr<package_x>>& PkgInfoParcelable::GetPkgInfo() {
  return pkg_list_;
}

std::vector<std::shared_ptr<package_x>> PkgInfoParcelable::ExtractPkgInfo() {
  return std::move(pkg_list_);
}

PkgWriteType PkgInfoParcelable::GetWriteType() { return write_type_; }

void PkgInfoParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);
  WriteInt(parcel, static_cast<int>(write_type_));

  WriteInt(parcel, pkg_list_.size());

  for (auto& pkg : pkg_list_) WritePackage(parcel, pkg.get());
}

void PkgInfoParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  int len = 0;
  int write_type = 0;

  AbstractParcelable::ReadFromParcel(parcel);

  ReadInt(parcel, &write_type);
  write_type_ = static_cast<PkgWriteType>(write_type);

  ReadInt(parcel, &len);

  for (int i = 0; i < len; ++i)
    pkg_list_.emplace_back(ReadPackage(parcel), [](package_x*) -> void {});
}

}  // namespace parcel
}  // namespace pkgmgr_common
