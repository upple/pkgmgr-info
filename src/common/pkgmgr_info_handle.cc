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

#include "pkgmgr_info_handle.hh"

#include <vector>
#include <queue>

#include "pkgmgrinfo_private.h"

#include "utils/logging.hh"

#undef LOG_TAG
#define LOG_TAG "PKGMGR_INFO"

#define GET_CSTRING(CLASS_NAME, FUNC_NAME, ELEMENT_NAME)                       \
    const char* CLASS_NAME::FUNC_NAME() const {                                \
        return GetCString(index_->ELEMENT_NAME);                                \
    }

#define GET_LIST_ITERATOR(TYPE, FUNC_NAME, CLASS_NAME, ELEMENT_NAME)           \
    Iterable<TYPE> CLASS_NAME::FUNC_NAME() const {                             \
        int index = index_->ELEMENT_NAME;                                       \
        if (index < 0)                                                         \
            return Iterable<TYPE>(parcel_, -1);                                \
        return Iterable<TYPE>(parcel_, index);                                 \
    }

namespace pkgmgr_common {

template<typename T>
Iterable<T>::Iterable(const tizen_base::Parcel* parcel, int index)
    : SerializedBase(parcel) {
  if (index < 0 || static_cast<size_t>(index) >= parcel_->GetDataSize())
    return;

  int counts;
  if (!GetInt(index, &counts))
    return;
  index += sizeof(int32_t);

  std::vector<int> indexs;
  for (int i = 0; i < counts; ++i) {
    int ind;
    if (!GetInt(index, &ind))
      return;

    index += sizeof(int32_t);
    indexs.emplace_back(ind);
  }

  indexs_ = std::move(indexs);
}

SerializedBase::SerializedBase(const tizen_base::Parcel* parcel)
    : parcel_(parcel) {};

SerializedBase& SerializedBase::operator=(SerializedBase&& h) noexcept {
  if (this != &h) {
    parcel_ = h.parcel_;
  }
  return *this;
}

const char* SerializedBase::GetCString(int index) const {
  if (index < -1)
    return nullptr;

  if ((size_t)index >= parcel_->GetDataSize())
    return nullptr;

  return reinterpret_cast<const char*>(parcel_->GetData() + index);
}

bool SerializedBase::GetInt(int index, int* result) const {
  if (index < 0 || result == nullptr)
    return false;

  int32_t tmp = -1;

  if (index + sizeof(tmp) > parcel_->GetDataSize())
    return false;

  auto* p = reinterpret_cast<uint8_t*>(&tmp);
  memcpy(p, parcel_->GetData() + index, sizeof(tmp));

  *result = tmp;

  return true;
}

bool SerializedBase::GetBuf(int index, void* buf, uint32_t size) const {
  if (index < 0 || index + size > parcel_->GetDataSize())
    return false;

  memcpy(buf, parcel_->GetData() + index, size);

  return true;
}

uint8_t* SerializedBase::GetRaw() const {
  return parcel_->GetData();
}

size_t SerializedBase::GetRawSize() const {
  return parcel_->GetDataSize();
}

GET_CSTRING(Label, Name, name)
GET_CSTRING(Label, Text, text)
GET_CSTRING(Label, Lang, lang)

GET_CSTRING(Icon, Text, text)
GET_CSTRING(Icon, Lang, lang)
GET_CSTRING(Icon, Section, section)
GET_CSTRING(Icon, Size, size)
GET_CSTRING(Icon, Resolution, resolution)
GET_CSTRING(Icon, Dpi, dpi)

GET_CSTRING(Image, Text, text)
GET_CSTRING(Image, Lang, lang)
GET_CSTRING(Image, Section, section)

GET_CSTRING(Metadata, Key, key)
GET_CSTRING(Metadata, Value, value)

GET_CSTRING(DataControl, ProviderId, providerid)
GET_CSTRING(DataControl, Access, access)
GET_CSTRING(DataControl, Type, type)
GET_CSTRING(DataControl, Trusted, trusted)
GET_LIST_ITERATOR(const char*, Privileges, DataControl, privileges)

GET_CSTRING(Appcontrol, Operation, operation)
GET_CSTRING(Appcontrol, Uri, uri)
GET_CSTRING(Appcontrol, Mime, mime)
GET_CSTRING(Appcontrol, Visibility, visibility)
GET_CSTRING(Appcontrol, Id, id)
GET_LIST_ITERATOR(const char*, Privileges, Appcontrol, privileges)

GET_CSTRING(ResControl, ResType, res_type)
GET_CSTRING(ResControl, MinResVersion, min_res_version)
GET_CSTRING(ResControl, MaxResVersion, max_res_version)
GET_CSTRING(ResControl, AutoClose, auto_close)

GET_CSTRING(SplashScreen, Src, src)
GET_CSTRING(SplashScreen, Type, type)
GET_CSTRING(SplashScreen, Dpi, dpi)
GET_CSTRING(SplashScreen, Orientation, orientation)
GET_CSTRING(SplashScreen, Indicatordisplay, indicatordisplay)
GET_CSTRING(SplashScreen, Operation, operation)
GET_CSTRING(SplashScreen, ColorDepth, color_depth)

GET_CSTRING(Author, Email, email)
GET_CSTRING(Author, Href, href)
GET_CSTRING(Author, Text, text)
GET_CSTRING(Author, Lang, lang)

GET_CSTRING(License, Text, text)
GET_CSTRING(License, Lang, lang)

GET_CSTRING(Description, Name, name)
GET_CSTRING(Description, Text, text)
GET_CSTRING(Description, Lang, lang)

GET_CSTRING(Privilege, Type, type)
GET_CSTRING(Privilege, Value, value)

GET_CSTRING(AppdefinedPrivilege, Type, type)
GET_CSTRING(AppdefinedPrivilege, Value, value)
GET_CSTRING(AppdefinedPrivilege, License, license)

GET_CSTRING(Dependency, Pkgid, pkgid)
GET_CSTRING(Dependency, DependsOn, depends_on)
GET_CSTRING(Dependency, Type, type)
GET_CSTRING(Dependency, RequiredVersion, required_version)

GET_CSTRING(Plugin, Pkgid, pkgid)
GET_CSTRING(Plugin, Appid, appid)
GET_CSTRING(Plugin, PluginType, plugin_type)
GET_CSTRING(Plugin, PluginName, plugin_name)

GET_CSTRING(ResAllowedPackage, AllowedPackage, allowed_package)
GET_LIST_ITERATOR(const char*, GetRequiredPrivileges, ResAllowedPackage, required_privileges)

GET_CSTRING(Medatata, Key, key)
GET_CSTRING(Medatata, Value, value)


std::string PkgInfoHandle::ToString() const {
  std::string result = "";
  result += "[for_all_users]\n";
  result += std::string(GetForAllUsers() ? GetForAllUsers() : "nullptr") + "\n";
  result += "[package]\n";
  result += std::string(GetPackage() ? GetPackage() : "nullptr") + "\n";
  result += "[version]\n";
  result += std::string(GetVersion() ? GetVersion() : "nullptr") + "\n";
  result += "[installlocation]\n";
  result += std::string(GetInstallLocation() ? GetInstallLocation() : "nullptr") + "\n";
  result += "[ns]\n";
  result += std::string(GetNameSpace() ? GetNameSpace() : "nullptr") + "\n";
  result += "[removable]\n";
  result += std::string(GetRemovable() ? GetRemovable() : "nullptr") + "\n";
  result += "[preload]\n";
  result += std::string(GetPreload() ? GetPreload() : "nullptr") + "\n";
  result += "[readonly]\n";
  result += std::string(GetReadonly() ? GetReadonly() : "nullptr") + "\n";
  result += "[update]\n";
  result += std::string(GetUpdate() ? GetUpdate() : "nullptr") + "\n";
  result += "[appsetting]\n";
  result += std::string(GetAppSetting() ? GetAppSetting() : "nullptr") + "\n";
  result += "[system]\n";
  result += std::string(GetSystem() ? GetSystem() : "nullptr") + "\n";
  result += "[type]\n";
  result += std::string(GetType() ? GetType() : "nullptr") + "\n";
  result += "[package_size]\n";
  result += std::string(GetPackageSize() ? GetPackageSize() : "nullptr") + "\n";
  result += "[installed_time]\n";
  result += std::string(GetInstalledTime() ? GetInstalledTime() : "nullptr") + "\n";
  result += "[installed_storage]\n";
  result += std::string(GetInstalledStorage() ? GetInstalledStorage() : "nullptr") + "\n";
  result += "[storeclient_id]\n";
  result += std::string(GetStoreClientId() ? GetStoreClientId() : "nullptr") + "\n";
  result += "[mainapp_id]\n";
  result += std::string(GetMainAppId() ? GetMainAppId() : "nullptr") + "\n";
  result += "[package_url]\n";
  result += std::string(GetPackageUrl() ? GetPackageUrl() : "nullptr") + "\n";
  result += "[root_path]\n";
  result += std::string(GetRootPath() ? GetRootPath() : "nullptr") + "\n";
  result += "[csc_path]\n";
  result += std::string(GetCscPath() ? GetCscPath() : "nullptr") + "\n";
  result += "[nodisplay_setting]\n";
  result += std::string(GetNoDisplaySetting() ? GetNoDisplaySetting() : "nullptr") + "\n";
  result += "[support_mode]\n";
  result += std::string(GetSupportMode() ? GetSupportMode() : "nullptr") + "\n";
  result += "[support_disable]\n";
  result += std::string(GetSupportDisable() ? GetSupportDisable() : "nullptr") + "\n";
  result += "[api_version]\n";
  result += std::string(GetApiVersion() ? GetApiVersion() : "nullptr") + "\n";
  result += "[tep_name]\n";
  result += std::string(GetTepName() ? GetTepName() : "nullptr") + "\n";
  result += "[zip_mount_file]\n";
  result += std::string(GetZipMountFile() ? GetZipMountFile() : "nullptr") + "\n";
  result += "[backend_installer]\n";
  result += std::string(GetBackendInstaller() ? GetBackendInstaller() : "nullptr") + "\n";
  result += "[external_path]\n";
  result += std::string(GetExternalPath() ? GetExternalPath() : "nullptr") + "\n";
  result += "[use_system_certs]\n";
  result += std::string(GetUseSystemCerts() ? GetUseSystemCerts() : "nullptr") + "\n";
  result += "[locale]\n";
  result += std::string(GetLocale() ? GetLocale() : "nullptr") + "\n";
  result += "[res_type]\n";
  result += std::string(GetResType() ? GetResType() : "nullptr") + "\n";
  result += "[res_version]\n";
  result += std::string(GetResVersion() ? GetResVersion() : "nullptr") + "\n";
  result += "[lib]\n";
  result += std::string(GetLib() ? GetLib() : "nullptr") + "\n";
  result += "[is_disabled]\n";
  result += std::string(GetIsDisabled() ? GetIsDisabled() : "nullptr") + "\n";
  result += "[light_user_switch_mode]\n";
  result += std::string(GetLightUserSwitchMode() ? GetLightUserSwitchMode() : "nullptr") + "\n";
  result += "[icon]\n";
  for (Icon icon : GetIcon()) {
    result += std::string("") + "text : " + (icon.Text() ? icon.Text() : "nullptr") +
        " lang : " + (icon.Lang() ? icon.Lang() : "nullptr") +
        " section : " + (icon.Section() ? icon.Section() : "nullptr") +
        " size : " + (icon.Size() ? icon.Size() : "nullptr") +
        " resolution : " + (icon.Resolution() ? icon.Resolution() : "nullptr") +
        " dpi : " + (icon.Dpi() ? icon.Dpi() : "nullptr") +
        "\n";
  }

  result += "[label]\n";
  for (Label label : GetLabel()) {
    result += std::string("") +
        " name : " + (label.Name() ? label.Name() : "nullptr") +
        " text : " + (label.Text() ? label.Text() : "nullptr") +
        " lang : " + (label.Lang() ? label.Lang() : "nullptr") +
        "\n";
  }

  result += "[author]\n";
  for (Author author : GetAuthor()) {
    result += std::string("") +
        " email : " + (author.Email() ? author.Email() : "nullptr") +
        " href : " + (author.Href() ? author.Href() : "nullptr") +
        " text : " + (author.Text() ? author.Text() : "nullptr") +
        " lang : " + (author.Lang() ? author.Lang() : "nullptr") +
        "\n";
  }
  result += "[description]\n";
  for (Description description : GetDescription()) {
    result += std::string("") +
        " name : " + (description.Name() ? description.Name() : "nullptr") +
        " text : " + (description.Text() ? description.Text() : "nullptr") +
        " lang : " + (description.Lang() ? description.Lang() : "nullptr") +
        "\n";
  }
  result += "[privileges]\n";
  for (Privilege priv : GetPrivileges()) {
    result += std::string("") +
        " type : " + (priv.Type() ? priv.Type() : "nullptr") +
        " value : " + (priv.Value() ? priv.Value() : "nullptr") +
        "\n";
  }
  result += "[appdefined_privileges]\n";
  for (AppdefinedPrivilege priv : GetAppdefinedPrivileges()) {
    result += std::string("") +
        " type : " + (priv.Type() ? priv.Type() : "nullptr") +
        " value : " + (priv.Value() ? priv.Value() : "nullptr") +
        " license : " + (priv.License() ? priv.License() : "nullptr") +
        "\n";
  }
  result += "[provides_appdefined_privileges]\n";
  for (AppdefinedPrivilege priv : GetProvidesAppDefinedPrivileges()) {
    result += std::string("") +
        " type : " + (priv.Type() ? priv.Type() : "nullptr") +
        " value : " + (priv.Value() ? priv.Value() : "nullptr") +
        " license : " + (priv.License() ? priv.License() : "nullptr") +
        "\n";
  }
  result += "[dependencies]\n";
  for (Dependency dep : GetDependencies()) {
    result += std::string("") +
        " pkgid : " + (dep.Pkgid() ? dep.Pkgid() : "nullptr") +
        " depends_on : " + (dep.DependsOn() ? dep.DependsOn() : "nullptr") +
        " type : " + (dep.Type() ? dep.Type() : "nullptr") +
        " required_version : " + (dep.RequiredVersion() ? dep.RequiredVersion() : "nullptr") +
        "\n";
  }
  result += "[plugin]\n";
  for (Plugin plugin : GetPlugin()) {
    result += std::string("") +
        " pkgid : " + (plugin.Pkgid() ? plugin.Pkgid() : "nullptr") +
        " appid : " + (plugin.Appid() ? plugin.Appid() : "nullptr") +
        " plugin_type : " + (plugin.PluginType() ? plugin.PluginType() : "nullptr") +
        " plugin_name : " + (plugin.PluginName() ? plugin.PluginName() : "nullptr") +
        "\n";
  }
  result += "[res_allowed_packages]\n";
  for (ResAllowedPackage it : GetResAllowedPackages()) {
    result += std::string("") +
        " allowed_package : " + (it.AllowedPackage() ? it.AllowedPackage() : "nullptr") +
        " required_privileges : " + [&]() -> std::string {
          std::string result = "";
          for (const char* rp : it.GetRequiredPrivileges()) {
            result += (rp ? rp : "nullptr");
            result += " ";
          }
          return result;
        }() +
        "\n";
  }
  result += "[metadata]\n";
  for (Metadata metadata : GetMetadata()) {
    result += std::string("") +
        " key : " + (metadata.Key() ? metadata.Key() : "nullptr") +
        " value : " + (metadata.Value() ? metadata.Value() : "nullptr") +
        "\n";
  }

  return result;
}

std::string PkgInfoHandle::ToString(package_x* info) {
  std::string result = "";
  result += "[for_all_users]\n";
  result += std::string(info->for_all_users ? info->for_all_users : "nullptr") + "\n";
  result += "[package]\n";
  result += std::string(info->package ? info->package : "nullptr") + "\n";
  result += "[version]\n";
  result += std::string(info->version ? info->version : "nullptr") + "\n";
  result += "[installlocation]\n";
  result += std::string(info->installlocation ? info->installlocation : "nullptr") + "\n";
  result += "[ns]\n";
  result += std::string(info->ns ? info->ns : "nullptr") + "\n";
  result += "[removable]\n";
  result += std::string(info->removable ? info->removable : "nullptr") + "\n";
  result += "[preload]\n";
  result += std::string(info->preload ? info->preload : "nullptr") + "\n";
  result += "[readonly]\n";
  result += std::string(info->readonly ? info->readonly : "nullptr") + "\n";
  result += "[update]\n";
  result += std::string(info->update ? info->update : "nullptr") + "\n";
  result += "[appsetting]\n";
  result += std::string(info->appsetting ? info->appsetting : "nullptr") + "\n";
  result += "[system]\n";
  result += std::string(info->system ? info->system : "nullptr") + "\n";
  result += "[type]\n";
  result += std::string(info->type ? info->type : "nullptr") + "\n";
  result += "[package_size]\n";
  result += std::string(info->package_size ? info->package_size : "nullptr") + "\n";
  result += "[installed_time]\n";
  result += std::string(info->installed_time ? info->installed_time : "nullptr") + "\n";
  result += "[installed_storage]\n";
  result += std::string(info->installed_storage ? info->installed_storage : "nullptr") + "\n";
  result += "[storeclient_id]\n";
  result += std::string(info->storeclient_id ? info->storeclient_id : "nullptr") + "\n";
  result += "[mainapp_id]\n";
  result += std::string(info->mainapp_id ? info->mainapp_id : "nullptr") + "\n";
  result += "[package_url]\n";
  result += std::string(info->package_url ? info->package_url : "nullptr") + "\n";
  result += "[root_path]\n";
  result += std::string(info->root_path ? info->root_path : "nullptr") + "\n";
  result += "[csc_path]\n";
  result += std::string(info->csc_path ? info->csc_path : "nullptr") + "\n";
  result += "[nodisplay_setting]\n";
  result += std::string(info->nodisplay_setting ? info->nodisplay_setting : "nullptr") + "\n";
  result += "[support_mode]\n";
  result += std::string(info->support_mode ? info->support_mode : "nullptr") + "\n";
  result += "[support_disable]\n";
  result += std::string(info->support_disable ? info->support_disable : "nullptr") + "\n";
  result += "[api_version]\n";
  result += std::string(info->api_version ? info->api_version : "nullptr") + "\n";
  result += "[tep_name]\n";
  result += std::string(info->tep_name ? info->tep_name : "nullptr") + "\n";
  result += "[zip_mount_file]\n";
  result += std::string(info->zip_mount_file ? info->zip_mount_file : "nullptr") + "\n";
  result += "[backend_installer]\n";
  result += std::string(info->backend_installer ? info->backend_installer : "nullptr") + "\n";
  result += "[external_path]\n";
  result += std::string(info->external_path ? info->external_path : "nullptr") + "\n";
  result += "[use_system_certs]\n";
  result += std::string(info->use_system_certs ? info->use_system_certs : "nullptr") + "\n";
  result += "[locale]\n";
  result += std::string(info->locale ? info->locale : "nullptr") + "\n";
  result += "[res_type]\n";
  result += std::string(info->res_type ? info->res_type : "nullptr") + "\n";
  result += "[res_version]\n";
  result += std::string(info->res_version ? info->res_version : "nullptr") + "\n";
  result += "[lib]\n";
  result += std::string(info->lib ? info->lib : "nullptr") + "\n";
  result += "[is_disabled]\n";
  result += std::string(info->is_disabled ? info->is_disabled : "nullptr") + "\n";
  result += "[light_user_switch_mode]\n";
  result += std::string(info->light_user_switch_mode ? info->light_user_switch_mode : "nullptr") + "\n";
  result += "[icon]\n";
  if (!info->icon)
    result += "nullptr\n";
  else {
    icon_x* icon = (icon_x*)info->icon->data;
    result += std::string("") + "text : " + (icon->text ? icon->text : "nullptr") +
        " lang : " + (icon->lang ? icon->lang : "nullptr") +
        " section : " + (icon->section ? icon->section : "nullptr") +
        " size : " + (icon->size ? icon->size : "nullptr") +
        " resolution : " + (icon->resolution ? icon->resolution : "nullptr") +
        " dpi : " + (icon->dpi ? icon->dpi : "nullptr") +
        "\n";
  }

  result += "[label]\n";
  if (!info->label)
    result += "nullptr\n";
  else {
    label_x* label = (label_x*)info->label->data;
    result += std::string("") +
        " name : " + (label->name ? label->name : "nullptr") +
        " text : " + (label->text ? label->text : "nullptr") +
        " lang : " + (label->lang ? label->lang : "nullptr") +
        "\n";
  }

  result += "[author]\n";
  if (!info->author)
    result += "nullptr\n";
  else {
    author_x* author = (author_x*)info->author->data;
    result += std::string("") +
        " email : " + (author->email ? author->email : "nullptr") +
        " href : " + (author->href ? author->href : "nullptr") +
        " text : " + (author->text ? author->text : "nullptr") +
        " lang : " + (author->lang ? author->lang : "nullptr") +
        "\n";
  }
  result += "[description]\n";
  if (!info->description)
    result += "nullptr\n";
  else {
    description_x* description = (description_x*)info->description->data;
    result += std::string("") +
        " name : " + (description->name ? description->name : "nullptr") +
        " text : " + (description->text ? description->text : "nullptr") +
        " lang : " + (description->lang ? description->lang : "nullptr") +
        "\n";
  }
  result += "[privileges]\n";
  info->privileges = g_list_reverse(info->privileges);
  for (GList* it = info->privileges; it; it = it->next) {
    privilege_x* priv = (privilege_x*)it->data;
    result += std::string("") +
        " type : " + (priv->type ? priv->type : "nullptr") +
        " value : " + (priv->value ? priv->value : "nullptr") +
        "\n";
  }
  info->privileges = g_list_reverse(info->privileges);
  result += "[appdefined_privileges]\n";

  info->appdefined_privileges = g_list_reverse(info->appdefined_privileges);
  for (GList* it = info->appdefined_privileges; it; it = it->next) {
    appdefined_privilege_x* priv = (appdefined_privilege_x*)it->data;
    result += std::string("") +
        " type : " + (priv->type ? priv->type : "nullptr") +
        " value : " + (priv->value ? priv->value : "nullptr") +
        " license : " + (priv->license ? priv->license : "nullptr") +
        "\n";
  }
  info->appdefined_privileges = g_list_reverse(info->appdefined_privileges);
  result += "[provides_appdefined_privileges]\n";
  info->provides_appdefined_privileges = g_list_reverse(info->provides_appdefined_privileges);
  for (GList* it = info->provides_appdefined_privileges; it; it = it->next) {
    appdefined_privilege_x* priv = (appdefined_privilege_x*)it->data;
    result += std::string("") +
        " type : " + (priv->type ? priv->type : "nullptr") +
        " value : " + (priv->value ? priv->value : "nullptr") +
        " license : " + (priv->license ? priv->license : "nullptr") +
        "\n";
  }
  info->provides_appdefined_privileges = g_list_reverse(info->provides_appdefined_privileges);
  result += "[dependencies]\n";
  info->dependencies = g_list_reverse(info->dependencies);
  for (GList* it = info->dependencies; it; it = it->next) {
    dependency_x* dep = (dependency_x*)it->data;
    result += std::string("") +
        " pkgid : " + (dep->pkgid ? dep->pkgid : "nullptr") +
        " depends_on : " + (dep->depends_on ? dep->depends_on : "nullptr") +
        " type : " + (dep->type ? dep->type : "nullptr") +
        " required_version : " + (dep->required_version ? dep->required_version : "nullptr") +
        "\n";
  }
  info->dependencies = g_list_reverse(info->dependencies);
  result += "[plugin]\n";
  info->plugin = g_list_reverse(info->plugin);
  for (GList* it = info->plugin; it; it = it->next) {
    plugin_x* plugin = (plugin_x*)it->data;
    result += std::string("") +
        " pkgid : " + (plugin->pkgid ? plugin->pkgid : "nullptr") +
        " appid : " + (plugin->appid ? plugin->appid : "nullptr") +
        " plugin_type : " + (plugin->plugin_type ? plugin->plugin_type : "nullptr") +
        " plugin_name : " + (plugin->plugin_name ? plugin->plugin_name : "nullptr") +
        "\n";
  }
  info->plugin = g_list_reverse(info->plugin);
  result += "[res_allowed_packages]\n";
  info->res_allowed_packages = g_list_reverse(info->res_allowed_packages);
  for (GList* it = info->res_allowed_packages; it; it = it->next) {
    res_allowed_package_x* allowed_package = (res_allowed_package_x*)it->data;
    result += std::string("") +
        " allowed_package : " + (allowed_package->allowed_package ? allowed_package->allowed_package : "nullptr") +
        " required_privileges : " + [&]() -> std::string {
          std::string result = "";
          allowed_package->required_privileges = g_list_reverse(allowed_package->required_privileges);
          for (GList* it = allowed_package->required_privileges; it; it = it->next) {
            char* rp = (char*)it->data;
            result += (rp ? rp : "nullptr");
            result += " ";
          }
          allowed_package->required_privileges = g_list_reverse(allowed_package->required_privileges);
          return result;
        }() +
        "\n";
  }
  info->res_allowed_packages = g_list_reverse(info->res_allowed_packages);
  result += "[metadata]\n";
  info->metadata = g_list_reverse(info->metadata);
  for (GList* it = info->metadata; it; it = it->next) {
    metadata_x* metadata = (metadata_x*)it->data;
    result += std::string("") +
        " key : " + (metadata->key ? metadata->key : "nullptr") +
        " value : " + (metadata->value ? metadata->value : "nullptr") +
        "\n";
  }
  info->metadata = g_list_reverse(info->metadata);

  return result;
}

PkgInfoHandle::PkgInfoHandle(std::unique_ptr<tizen_base::Parcel> parcel)
    : Serialized<PkgInfoIndex>(parcel.get(), parcel->GetDataSize() - sizeof(*index_)),
      base_parcel_(std::move(parcel)) {}

PkgInfoHandle& PkgInfoHandle::operator=(PkgInfoHandle&& h) noexcept {
  if (this != &h) {
    Serialized<PkgInfoIndex>::operator=(std::move(h));
    base_parcel_ = std::move(h.base_parcel_);
  }
  return *this;
}

bool PkgInfoHandle::operator<(const PkgInfoHandle& h) {
  if (!GetPackage())
    return true;

  if (!h.GetPackage())
    return false;

  return strcmp(GetPackage(), h.GetPackage()) < 0;
}

const char* PkgInfoHandle::GetKey() const {
  return GetPackage();
}

GET_CSTRING(PkgInfoHandle, GetForAllUsers, for_all_users)
GET_CSTRING(PkgInfoHandle, GetPackage, package)
GET_CSTRING(PkgInfoHandle, GetVersion, version)
GET_CSTRING(PkgInfoHandle, GetInstallLocation, installlocation)
GET_CSTRING(PkgInfoHandle, GetNameSpace, ns)
GET_CSTRING(PkgInfoHandle, GetRemovable, removable)
GET_CSTRING(PkgInfoHandle, GetPreload, preload)
GET_CSTRING(PkgInfoHandle, GetReadonly, readonly)
GET_CSTRING(PkgInfoHandle, GetUpdate, update)
GET_CSTRING(PkgInfoHandle, GetAppSetting, appsetting)
GET_CSTRING(PkgInfoHandle, GetSystem, system)
GET_CSTRING(PkgInfoHandle, GetType, type)
GET_CSTRING(PkgInfoHandle, GetPackageSize, package_size)
GET_CSTRING(PkgInfoHandle, GetInstalledTime, installed_time)
GET_CSTRING(PkgInfoHandle, GetInstalledStorage, installed_storage)
GET_CSTRING(PkgInfoHandle, GetStoreClientId, storeclient_id)
GET_CSTRING(PkgInfoHandle, GetMainAppId, mainapp_id)
GET_CSTRING(PkgInfoHandle, GetPackageUrl, package_url)
GET_CSTRING(PkgInfoHandle, GetRootPath, root_path)
GET_CSTRING(PkgInfoHandle, GetCscPath, csc_path)
GET_CSTRING(PkgInfoHandle, GetNoDisplaySetting, nodisplay_setting)
GET_CSTRING(PkgInfoHandle, GetSupportMode, support_mode)
GET_CSTRING(PkgInfoHandle, GetSupportDisable, support_disable)
GET_CSTRING(PkgInfoHandle, GetApiVersion, api_version)
GET_CSTRING(PkgInfoHandle, GetTepName, tep_name)
GET_CSTRING(PkgInfoHandle, GetZipMountFile, zip_mount_file)
GET_CSTRING(PkgInfoHandle, GetBackendInstaller, backend_installer)
GET_CSTRING(PkgInfoHandle, GetExternalPath, external_path)
GET_CSTRING(PkgInfoHandle, GetUseSystemCerts, use_system_certs)
GET_CSTRING(PkgInfoHandle, GetLocale, locale)
GET_CSTRING(PkgInfoHandle, GetResType, res_type)
GET_CSTRING(PkgInfoHandle, GetResVersion, res_version)
GET_CSTRING(PkgInfoHandle, GetLib, lib)
GET_CSTRING(PkgInfoHandle, GetIsDisabled, is_disabled)
GET_CSTRING(PkgInfoHandle, GetLightUserSwitchMode, light_user_switch_mode)

GET_LIST_ITERATOR(Icon, GetIcon, PkgInfoHandle, icon)
GET_LIST_ITERATOR(Label, GetLabel, PkgInfoHandle, label)
GET_LIST_ITERATOR(Author, GetAuthor, PkgInfoHandle, author)
GET_LIST_ITERATOR(Description, GetDescription, PkgInfoHandle, description)
GET_LIST_ITERATOR(Privilege, GetPrivileges, PkgInfoHandle, privileges)
GET_LIST_ITERATOR(AppdefinedPrivilege, GetAppdefinedPrivileges, PkgInfoHandle, appdefined_privileges)
GET_LIST_ITERATOR(AppdefinedPrivilege, GetProvidesAppDefinedPrivileges, PkgInfoHandle, provides_appdefined_privileges)
GET_LIST_ITERATOR(Dependency, GetDependencies, PkgInfoHandle, dependencies)
GET_LIST_ITERATOR(Plugin, GetPlugin, PkgInfoHandle, plugin)
GET_LIST_ITERATOR(ResAllowedPackage, GetResAllowedPackages, PkgInfoHandle, res_allowed_packages)
GET_LIST_ITERATOR(Metadata, GetMetadata, PkgInfoHandle, metadata)

uint8_t* PkgInfoHandle::GetData() const {
  return base_parcel_->GetData();
}

uint32_t PkgInfoHandle::GetDataSize() const {
  return base_parcel_->GetDataSize();
}

PkgInfoHandle PkgInfoHandle::Clone() const {
  return PkgInfoHandle(std::make_unique<tizen_base::Parcel>(base_parcel_->GetData(), base_parcel_->GetDataSize(), true));
}

std::string AppInfoHandle::ToString() const {
  std::string result = "";
  result += "[appid]\n";
  result += std::string(GetAppId() ? GetAppId() : "nullptr") + "\n";
  result += "[exec]\n";
  result += std::string(GetExec() ? GetExec() : "nullptr") + "\n";
  result += "[nodisplay]\n";
  result += std::string(GetNodisplay() ? GetNodisplay() : "nullptr") + "\n";
  result += "[multiple]\n";
  result += std::string(GetMultiple() ? GetMultiple() : "nullptr") + "\n";
  result += "[taskmanage]\n";
  result += std::string(GetTaskManage() ? GetTaskManage() : "nullptr") + "\n";
  result += "[type]\n";
  result += std::string(GetType() ? GetType() : "nullptr") + "\n";
  result += "[categories]\n";
  result += std::string(GetCategories() ? GetCategories() : "nullptr") + "\n";
  result += "[extraid]\n";
  result += std::string(GetExtraid() ? GetExtraid() : "nullptr") + "\n";
  result += "[hwacceleration]\n";
  result += std::string(GetHwAcceleration() ? GetHwAcceleration() : "nullptr") + "\n";
  result += "[screenreader]\n";
  result += std::string(GetScreenReader() ? GetScreenReader() : "nullptr") + "\n";
  result += "[mainapp]\n";
  result += std::string(GetMainApp() ? GetMainApp() : "nullptr") + "\n";
  result += "[package]\n";
  result += std::string(GetPackage() ? GetPackage() : "nullptr") + "\n";
  result += "[recentimage]\n";
  result += std::string(GetRecentimage() ? GetRecentimage() : "nullptr") + "\n";
  result += "[launchcondition]\n";
  result += std::string(GetLaunchCondition() ? GetLaunchCondition() : "nullptr") + "\n";
  result += "[indicatordisplay]\n";
  result += std::string(GetIndicatorDisplay() ? GetIndicatorDisplay() : "nullptr") + "\n";
  result += "[portraitimg]\n";
  result += std::string(GetPortraitImg() ? GetPortraitImg() : "nullptr") + "\n";
  result += "[landscapeimg]\n";
  result += std::string(GetLandscapeImg() ? GetLandscapeImg() : "nullptr") + "\n";
  result += "[effectimage_type]\n";
  result += std::string(GetEffectImageType() ? GetEffectImageType() : "nullptr") + "\n";
  result += "[guestmode_visibility]\n";
  result += std::string(GetGuestModeVisibility() ? GetGuestModeVisibility() : "nullptr") + "\n";
  result += "[component]\n";
  result += std::string(GetComponent() ? GetComponent() : "nullptr") + "\n";
  result += "[permission_type]\n";
  result += std::string(GetPermissionType() ? GetPermissionType() : "nullptr") + "\n";
  result += "[component_type]\n";
  result += std::string(GetComponentType() ? GetComponentType() : "nullptr") + "\n";
  result += "[preload]\n";
  result += std::string(GetPreload() ? GetPreload() : "nullptr") + "\n";
  result += "[submode]\n";
  result += std::string(GetSubmode() ? GetSubmode() : "nullptr") + "\n";
  result += "[submode_mainid]\n";
  result += std::string(GetSubmodeMainId() ? GetSubmodeMainId() : "nullptr") + "\n";
  result += "[process_pool]\n";
  result += std::string(GetProcessPool() ? GetProcessPool() : "nullptr") + "\n";
  result += "[installed_storage]\n";
  result += std::string(GetInstalledStorage() ? GetInstalledStorage() : "nullptr") + "\n";
  result += "[autorestart]\n";
  result += std::string(GetAutoRestart() ? GetAutoRestart() : "nullptr") + "\n";
  result += "[onboot]\n";
  result += std::string(GetOnboot() ? GetOnboot() : "nullptr") + "\n";
  result += "[support_disable]\n";
  result += std::string(GetSupportDisable() ? GetSupportDisable() : "nullptr") + "\n";
  result += "[ui_gadget]\n";
  result += std::string(GetUiGadget() ? GetUiGadget() : "nullptr") + "\n";
  result += "[launch_mode]\n";
  result += std::string(GetLaunchMode() ? GetLaunchMode() : "nullptr") + "\n";
  result += "[support_ambient]\n";
  result += std::string(GetSupportAmbient() ? GetSupportAmbient() : "nullptr") + "\n";
  result += "[setup_appid]\n";
  result += std::string(GetSetupAppId() ? GetSetupAppId() : "nullptr") + "\n";
  result += "[alias_appid]\n";
  result += std::string(GetAliasAppid() ? GetAliasAppid() : "nullptr") + "\n";
  result += "[effective_appid]\n";
  result += std::string(GetEffectiveAppId() ? GetEffectiveAppId() : "nullptr") + "\n";
  result += "[package_type]\n";
  result += std::string(GetPackageType() ? GetPackageType() : "nullptr") + "\n";
  result += "[tep_name]\n";
  result += std::string(GetTepName() ? GetTepName() : "nullptr") + "\n";
  result += "[zip_mount_file]\n";
  result += std::string(GetZipMountFile() ? GetZipMountFile() : "nullptr") + "\n";
  result += "[root_path]\n";
  result += std::string(GetRootPath() ? GetRootPath() : "nullptr") + "\n";
  result += "[api_version]\n";
  result += std::string(GetApiVersion() ? GetApiVersion() : "nullptr") + "\n";
  result += "[for_all_users]\n";
  result += std::string(GetForAllUsers() ? GetForAllUsers() : "nullptr") + "\n";
  result += "[is_disabled]\n";
  result += std::string(GetIsDisabled() ? GetIsDisabled() : "nullptr") + "\n";
  result += "[splash_screen_display]\n";
  result += std::string(GetSplashScreenDisplay() ? GetSplashScreenDisplay() : "nullptr") + "\n";
  result += "[external_path]\n";
  result += std::string(GetExternalPath() ? GetExternalPath() : "nullptr") + "\n";
  result += "[package_system]\n";
  result += std::string(GetPackageSystem() ? GetPackageSystem() : "nullptr") + "\n";
  result += "[removable]\n";
  result += std::string(GetRemovable() ? GetRemovable() : "nullptr") + "\n";
  result += "[package_installed_time]\n";
  result += std::string(GetPackageInstalledTime() ? GetPackageInstalledTime() : "nullptr") + "\n";
  result += "[support_mode]\n";
  result += std::string(GetSupportMode() ? GetSupportMode() : "nullptr") + "\n";
  result += "[locale]\n";
  result += std::string(GetLocale() ? GetLocale() : "nullptr") + "\n";
  result += "[light_user_switch_mode]\n";
  result += std::string(GetLightUserSwitchMode() ? GetLightUserSwitchMode() : "nullptr") + "\n";
  result += "[label]\n";
  for (Label label : GetLabel()) {
    result += std::string("") +
        " name : " + (label.Name() ? label.Name() : "nullptr") +
        " text : " + (label.Text() ? label.Text() : "nullptr") +
        " lang : " + (label.Lang() ? label.Lang() : "nullptr") +
        "\n";
  }

  result += "[icon]\n";
  for (Icon icon : GetIcon()) {
    result += std::string("") + "text : " + (icon.Text() ? icon.Text() : "nullptr") +
        " lang : " + (icon.Lang() ? icon.Lang() : "nullptr") +
        " section : " + (icon.Section() ? icon.Section() : "nullptr") +
        " size : " + (icon.Size() ? icon.Size() : "nullptr") +
        " resolution : " + (icon.Resolution() ? icon.Resolution() : "nullptr") +
        " dpi : " + (icon.Dpi() ? icon.Dpi() : "nullptr") +
        "\n";
  }

  result += "[category]\n";
  for (const char* category : GetCategory()) {
    result += std::string("") +
        " category : " + (category ? category : "nullptr") +
        "\n";
  }
  result += "[metadata]\n";
  for (Metadata metadata : GetMetadata()) {
    result += std::string("") +
        " key : " + (metadata.Key() ? metadata.Key() : "nullptr") +
        " value : " + (metadata.Value() ? metadata.Value() : "nullptr") +
        "\n";
  }
  result += "[background_category]\n";
  for (const char* bg_category : GetBackgroundCategory()) {
    result += std::string("") +
        " bg_category : " + (bg_category ? bg_category : "nullptr") +
        "\n";
  }
  result += "[appcontrol]\n";
  for (Appcontrol appcontrol : GetAppcontrol()) {
    result += std::string("") +
        " operation : " + (appcontrol.Operation() ? appcontrol.Operation() : "nullptr") +
        " uri : " + (appcontrol.Uri() ? appcontrol.Uri() : "nullptr") +
        " mime : " + (appcontrol.Mime() ? appcontrol.Mime() : "nullptr") +
        " visibility : " + (appcontrol.Visibility() ? appcontrol.Visibility() : "nullptr") +
        " id : " + (appcontrol.Id() ? appcontrol.Id() : "nullptr") +
        "\n";
  }
  result += "[splashscreens]\n";
  for (SplashScreen ss : GetSplashscreens()) {
    result += std::string("") +
        " src : " + (ss.Src() ? ss.Src() : "nullptr") +
        " type : " + (ss.Type() ? ss.Type() : "nullptr") +
        " dpi : " + (ss.Dpi() ? ss.Dpi() : "nullptr") +
        " orientation : " + (ss.Orientation() ? ss.Orientation() : "nullptr") +
        " indicatordisplay : " + (ss.Indicatordisplay() ? ss.Indicatordisplay() : "nullptr") +
        " operation : " + (ss.Operation() ? ss.Operation() : "nullptr") +
        " color_depth : " + (ss.ColorDepth() ? ss.ColorDepth() : "nullptr") +
        "\n";
  }
  result += "[res_control]\n";
  for (ResControl res_control : GetResControl()) {
    result += std::string("") +
        " res_type : " + (res_control.ResType() ? res_control.ResType() : "nullptr") +
        " min_res_version : " + (res_control.MinResVersion() ? res_control.MinResVersion() : "nullptr") +
        " max_res_version : " + (res_control.MaxResVersion() ? res_control.MaxResVersion() : "nullptr") +
        " auto_close : " + (res_control.AutoClose() ? res_control.AutoClose() : "nullptr") +
        "\n";
  }

  return result;
}

std::string AppInfoHandle::ToString(application_x* handle) {
  std::string result = "";
  result += "[appid]\n";
  result += std::string(handle->appid ? handle->appid : "nullptr") + "\n";
  result += "[exec]\n";
  result += std::string(handle->exec ? handle->exec : "nullptr") + "\n";
  result += "[nodisplay]\n";
  result += std::string(handle->nodisplay ? handle->nodisplay : "nullptr") + "\n";
  result += "[multiple]\n";
  result += std::string(handle->multiple ? handle->multiple : "nullptr") + "\n";
  result += "[taskmanage]\n";
  result += std::string(handle->taskmanage ? handle->taskmanage : "nullptr") + "\n";
  result += "[type]\n";
  result += std::string(handle->type ? handle->type : "nullptr") + "\n";
  result += "[categories]\n";
  result += std::string(handle->categories ? handle->categories : "nullptr") + "\n";
  result += "[extraid]\n";
  result += std::string(handle->extraid ? handle->extraid : "nullptr") + "\n";
  result += "[hwacceleration]\n";
  result += std::string(handle->hwacceleration ? handle->hwacceleration : "nullptr") + "\n";
  result += "[screenreader]\n";
  result += std::string(handle->screenreader ? handle->screenreader : "nullptr") + "\n";
  result += "[mainapp]\n";
  result += std::string(handle->mainapp ? handle->mainapp : "nullptr") + "\n";
  result += "[package]\n";
  result += std::string(handle->package ? handle->package : "nullptr") + "\n";
  result += "[recentimage]\n";
  result += std::string(handle->recentimage ? handle->recentimage : "nullptr") + "\n";
  result += "[launchcondition]\n";
  result += std::string(handle->launchcondition ? handle->launchcondition : "nullptr") + "\n";
  result += "[indicatordisplay]\n";
  result += std::string(handle->indicatordisplay ? handle->indicatordisplay : "nullptr") + "\n";
  result += "[portraitimg]\n";
  result += std::string(handle->portraitimg ? handle->portraitimg : "nullptr") + "\n";
  result += "[landscapeimg]\n";
  result += std::string(handle->landscapeimg ? handle->landscapeimg : "nullptr") + "\n";
  result += "[effectimage_type]\n";
  result += std::string(handle->effectimage_type ? handle->effectimage_type : "nullptr") + "\n";
  result += "[guestmode_visibility]\n";
  result += std::string(handle->guestmode_visibility ? handle->guestmode_visibility : "nullptr") + "\n";
  result += "[component]\n";
  result += std::string(handle->component ? handle->component : "nullptr") + "\n";
  result += "[permission_type]\n";
  result += std::string(handle->permission_type ? handle->permission_type : "nullptr") + "\n";
  result += "[component_type]\n";
  result += std::string(handle->component_type ? handle->component_type : "nullptr") + "\n";
  result += "[preload]\n";
  result += std::string(handle->preload ? handle->preload : "nullptr") + "\n";
  result += "[submode]\n";
  result += std::string(handle->submode ? handle->submode : "nullptr") + "\n";
  result += "[submode_mainid]\n";
  result += std::string(handle->submode_mainid ? handle->submode_mainid : "nullptr") + "\n";
  result += "[process_pool]\n";
  result += std::string(handle->process_pool ? handle->process_pool : "nullptr") + "\n";
  result += "[installed_storage]\n";
  result += std::string(handle->installed_storage ? handle->installed_storage : "nullptr") + "\n";
  result += "[autorestart]\n";
  result += std::string(handle->autorestart ? handle->autorestart : "nullptr") + "\n";
  result += "[onboot]\n";
  result += std::string(handle->onboot ? handle->onboot : "nullptr") + "\n";
  result += "[support_disable]\n";
  result += std::string(handle->support_disable ? handle->support_disable : "nullptr") + "\n";
  result += "[ui_gadget]\n";
  result += std::string(handle->ui_gadget ? handle->ui_gadget : "nullptr") + "\n";
  result += "[launch_mode]\n";
  result += std::string(handle->launch_mode ? handle->launch_mode : "nullptr") + "\n";
  result += "[support_ambient]\n";
  result += std::string(handle->support_ambient ? handle->support_ambient : "nullptr") + "\n";
  result += "[setup_appid]\n";
  result += std::string(handle->setup_appid ? handle->setup_appid : "nullptr") + "\n";
  result += "[alias_appid]\n";
  result += std::string(handle->alias_appid ? handle->alias_appid : "nullptr") + "\n";
  result += "[effective_appid]\n";
  result += std::string(handle->effective_appid ? handle->effective_appid : "nullptr") + "\n";
  result += "[package_type]\n";
  result += std::string(handle->package_type ? handle->package_type : "nullptr") + "\n";
  result += "[tep_name]\n";
  result += std::string(handle->tep_name ? handle->tep_name : "nullptr") + "\n";
  result += "[zip_mount_file]\n";
  result += std::string(handle->zip_mount_file ? handle->zip_mount_file : "nullptr") + "\n";
  result += "[root_path]\n";
  result += std::string(handle->root_path ? handle->root_path : "nullptr") + "\n";
  result += "[api_version]\n";
  result += std::string(handle->api_version ? handle->api_version : "nullptr") + "\n";
  result += "[for_all_users]\n";
  result += std::string(handle->for_all_users ? handle->for_all_users : "nullptr") + "\n";
  result += "[is_disabled]\n";
  result += std::string(handle->is_disabled ? handle->is_disabled : "nullptr") + "\n";
  result += "[splash_screen_display]\n";
  result += std::string(handle->splash_screen_display ? handle->splash_screen_display : "nullptr") + "\n";
  result += "[external_path]\n";
  result += std::string(handle->external_path ? handle->external_path : "nullptr") + "\n";
  result += "[package_system]\n";
  result += std::string(handle->package_system ? handle->package_system : "nullptr") + "\n";
  result += "[removable]\n";
  result += std::string(handle->removable ? handle->removable : "nullptr") + "\n";
  result += "[package_installed_time]\n";
  result += std::string(handle->package_installed_time ? handle->package_installed_time : "nullptr") + "\n";
  result += "[support_mode]\n";
  result += std::string(handle->support_mode ? handle->support_mode : "nullptr") + "\n";
  result += "[locale]\n";
  result += std::string(handle->locale ? handle->locale : "nullptr") + "\n";
  result += "[light_user_switch_mode]\n";
  result += std::string(handle->light_user_switch_mode ? handle->light_user_switch_mode : "nullptr") + "\n";
  result += "[label]\n";
  if (!handle->label)
    result += "nullptr\n";
  else {
    label_x* label = (label_x*)handle->label->data;
    result += std::string("") +
        " name : " + (label->name ? label->name : "nullptr") +
        " text : " + (label->text ? label->text : "nullptr") +
        " lang : " + (label->lang ? label->lang : "nullptr") +
        "\n";
  }

  result += "[icon]\n";
  if (!handle->icon)
    result += "nullptr\n";
  else {
    icon_x* icon = (icon_x*)handle->icon->data;
    result += std::string("") + "text : " + (icon->text ? icon->text : "nullptr") +
        " lang : " + (icon->lang ? icon->lang : "nullptr") +
        " section : " + (icon->section ? icon->section : "nullptr") +
        " size : " + (icon->size ? icon->size : "nullptr") +
        " resolution : " + (icon->resolution ? icon->resolution : "nullptr") +
        " dpi : " + (icon->dpi ? icon->dpi : "nullptr") +
        "\n";
  }

  result += "[category]\n";
  handle->category = g_list_reverse(handle->category);
  for (GList* it = handle->category; it; it = it->next) {
    char* category = (char*)it->data;
    result += std::string("") +
        " category : " + (category ? category : "nullptr") +
        "\n";
  }
  handle->category = g_list_reverse(handle->category);

  result += "[metadata]\n";
  handle->metadata = g_list_reverse(handle->metadata);
  for (GList* it = handle->metadata; it; it = it->next) {
    metadata_x* metadata = (metadata_x*)it->data;
    result += std::string("") +
        " key : " + (metadata->key ? metadata->key : "nullptr") +
        " value : " + (metadata->value ? metadata->value : "nullptr") +
        "\n";
  }
  handle->metadata = g_list_reverse(handle->metadata);
  result += "[background_category]\n";
  handle->background_category = g_list_reverse(handle->background_category);
  for (GList* it = handle->background_category; it; it = it->next) {
    char* bg_category = (char*)it->data;
    result += std::string("") +
        " bg_category : " + (bg_category ? bg_category : "nullptr") +
        "\n";
  }
  handle->background_category = g_list_reverse(handle->background_category);

  result += "[appcontrol]\n";
  handle->appcontrol = g_list_reverse(handle->appcontrol);
  for (GList* it = handle->appcontrol; it; it = it->next) {
    appcontrol_x* appcontrol = (appcontrol_x*)it->data;
    result += std::string("") +
        " operation : " + (appcontrol->operation ? appcontrol->operation : "nullptr") +
        " uri : " + (appcontrol->uri ? appcontrol->uri : "nullptr") +
        " mime : " + (appcontrol->mime ? appcontrol->mime : "nullptr") +
        " visibility : " + (appcontrol->visibility ? appcontrol->visibility : "nullptr") +
        " id : " + (appcontrol->id ? appcontrol->id : "nullptr") +
        "\n";
  }
  handle->appcontrol = g_list_reverse(handle->appcontrol);

  result += "[splashscreens]\n";
  handle->splashscreens = g_list_reverse(handle->splashscreens);
  for (GList* it = handle->splashscreens; it; it = it->next) {
    splashscreen_x* ss = (splashscreen_x*)it->data;
    result += std::string("") +
        " src : " + (ss->src ? ss->src : "nullptr") +
        " type : " + (ss->type ? ss->type : "nullptr") +
        " dpi : " + (ss->dpi ? ss->dpi : "nullptr") +
        " orientation : " + (ss->orientation ? ss->orientation : "nullptr") +
        " indicatordisplay : " + (ss->indicatordisplay ? ss->indicatordisplay : "nullptr") +
        " operation : " + (ss->operation ? ss->operation : "nullptr") +
        " color_depth : " + (ss->color_depth ? ss->color_depth : "nullptr") +
        "\n";
  }
  handle->splashscreens = g_list_reverse(handle->splashscreens);

  result += "[res_control]\n";
  handle->res_control = g_list_reverse(handle->res_control);
  for (GList* it = handle->res_control; it; it = it->next) {
    res_control_x* res_control = (res_control_x*)it->data;
    result += std::string("") +
        " res_type : " + (res_control->res_type ? res_control->res_type : "nullptr") +
        " min_res_version : " + (res_control->min_res_version ? res_control->min_res_version : "nullptr") +
        " max_res_version : " + (res_control->max_res_version ? res_control->max_res_version : "nullptr") +
        " auto_close : " + (res_control->auto_close ? res_control->auto_close : "nullptr") +
        "\n";
  }
  handle->res_control = g_list_reverse(handle->res_control);

  return result;
}

AppInfoHandle::AppInfoHandle(std::unique_ptr<tizen_base::Parcel> parcel)
    : Serialized<AppInfoIndex>(parcel.get(), parcel->GetDataSize() - sizeof(*index_)),
      base_parcel_(std::move(parcel)) {}

AppInfoHandle& AppInfoHandle::operator=(AppInfoHandle&& h) noexcept {
  if (this != &h) {
    Serialized<AppInfoIndex>::operator=(std::move(h));
    base_parcel_ = std::move(h.base_parcel_);
  }
  return *this;
}

bool AppInfoHandle::operator<(const AppInfoHandle& h) {
  if (!GetAppId())
    return true;

  if (!h.GetAppId())
    return false;

  return strcmp(GetAppId(), h.GetAppId()) < 0;
}

GET_CSTRING(AppInfoHandle, GetAppId, appid)
GET_CSTRING(AppInfoHandle, GetExec, exec)
GET_CSTRING(AppInfoHandle, GetNodisplay, nodisplay)
GET_CSTRING(AppInfoHandle, GetMultiple, multiple)
GET_CSTRING(AppInfoHandle, GetTaskManage, taskmanage)
GET_CSTRING(AppInfoHandle, GetType, type)
GET_CSTRING(AppInfoHandle, GetCategories, categories)
GET_CSTRING(AppInfoHandle, GetExtraid, extraid)
GET_CSTRING(AppInfoHandle, GetHwAcceleration, hwacceleration)
GET_CSTRING(AppInfoHandle, GetScreenReader, screenreader)
GET_CSTRING(AppInfoHandle, GetMainApp, mainapp)
GET_CSTRING(AppInfoHandle, GetPackage, package)
GET_CSTRING(AppInfoHandle, GetRecentimage, recentimage)
GET_CSTRING(AppInfoHandle, GetLaunchCondition, launchcondition)
GET_CSTRING(AppInfoHandle, GetIndicatorDisplay, indicatordisplay)
GET_CSTRING(AppInfoHandle, GetPortraitImg, portraitimg)
GET_CSTRING(AppInfoHandle, GetLandscapeImg, landscapeimg)
GET_CSTRING(AppInfoHandle, GetEffectImageType, effectimage_type)
GET_CSTRING(AppInfoHandle, GetGuestModeVisibility, guestmode_visibility)
GET_CSTRING(AppInfoHandle, GetComponent, component)
GET_CSTRING(AppInfoHandle, GetPermissionType, permission_type)
GET_CSTRING(AppInfoHandle, GetComponentType, component_type)
GET_CSTRING(AppInfoHandle, GetPreload, preload)
GET_CSTRING(AppInfoHandle, GetSubmode, submode)
GET_CSTRING(AppInfoHandle, GetSubmodeMainId, submode_mainid)
GET_CSTRING(AppInfoHandle, GetProcessPool, process_pool)
GET_CSTRING(AppInfoHandle, GetInstalledStorage, installed_storage)
GET_CSTRING(AppInfoHandle, GetAutoRestart, autorestart)
GET_CSTRING(AppInfoHandle, GetOnboot, onboot)
GET_CSTRING(AppInfoHandle, GetSupportDisable, support_disable)
GET_CSTRING(AppInfoHandle, GetUiGadget, ui_gadget)
GET_CSTRING(AppInfoHandle, GetLaunchMode, launch_mode)
GET_CSTRING(AppInfoHandle, GetSupportAmbient, support_ambient)
GET_CSTRING(AppInfoHandle, GetSetupAppId, setup_appid)
GET_CSTRING(AppInfoHandle, GetAliasAppid, alias_appid)
GET_CSTRING(AppInfoHandle, GetEffectiveAppId, effective_appid)
GET_CSTRING(AppInfoHandle, GetPackageType, package_type)
GET_CSTRING(AppInfoHandle, GetTepName, tep_name)
GET_CSTRING(AppInfoHandle, GetZipMountFile, zip_mount_file)
GET_CSTRING(AppInfoHandle, GetRootPath, root_path)
GET_CSTRING(AppInfoHandle, GetApiVersion, api_version)
GET_CSTRING(AppInfoHandle, GetForAllUsers, for_all_users)
GET_CSTRING(AppInfoHandle, GetIsDisabled, is_disabled)
GET_CSTRING(AppInfoHandle, GetSplashScreenDisplay, splash_screen_display)
GET_CSTRING(AppInfoHandle, GetExternalPath, external_path)
GET_CSTRING(AppInfoHandle, GetPackageSystem, package_system)
GET_CSTRING(AppInfoHandle, GetRemovable, removable)
GET_CSTRING(AppInfoHandle, GetPackageInstalledTime, package_installed_time)
GET_CSTRING(AppInfoHandle, GetSupportMode, support_mode)
GET_CSTRING(AppInfoHandle, GetLocale, locale)
GET_CSTRING(AppInfoHandle, GetLightUserSwitchMode, light_user_switch_mode)
GET_CSTRING(AppInfoHandle, GetIsPackageDisabled, is_package_disabled)

GET_LIST_ITERATOR(Label, GetLabel, AppInfoHandle, label)
GET_LIST_ITERATOR(Icon, GetIcon, AppInfoHandle, icon)
GET_LIST_ITERATOR(Image, GetImage, AppInfoHandle, image)
GET_LIST_ITERATOR(const char*, GetCategory, AppInfoHandle, category)
GET_LIST_ITERATOR(Metadata, GetMetadata, AppInfoHandle, metadata)
GET_LIST_ITERATOR(const char*, GetBackgroundCategory, AppInfoHandle, background_category)
GET_LIST_ITERATOR(Appcontrol, GetAppcontrol, AppInfoHandle, appcontrol)
GET_LIST_ITERATOR(SplashScreen, GetSplashscreens, AppInfoHandle, splashscreens)
GET_LIST_ITERATOR(ResControl, GetResControl, AppInfoHandle, res_control)

const char* AppInfoHandle::GetKey() const {
  return GetAppId();
}

uint8_t* AppInfoHandle::GetData() const {
  return base_parcel_->GetData();
}

uint32_t AppInfoHandle::GetDataSize() const {
  return base_parcel_->GetDataSize();
}

AppInfoHandle AppInfoHandle::Clone() const {
  return AppInfoHandle(std::make_unique<tizen_base::Parcel>(base_parcel_->GetData(), base_parcel_->GetDataSize(), true));
}

}  // namespace pkgmgr_common
