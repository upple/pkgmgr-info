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
        return GetCString(index_->ELEMENT_NAME);                               \
    }

#define GET_LIST_ITERATOR(TYPE, FUNC_NAME, CLASS_NAME, ELEMENT_NAME)           \
    Iterable<TYPE> CLASS_NAME::FUNC_NAME() const {                             \
        int index = index_->ELEMENT_NAME;                                      \
        if (index < 0)                                                         \
            return Iterable<TYPE>(data_, data_size_, -1);                      \
        return Iterable<TYPE>(data_, data_size_, index);                       \
    }

namespace pkgmgr_common {

template<typename T>
Iterable<T>::Iterable(const uint8_t* data, size_t data_size, int index)
    : SerializedBase(data, data_size) {
  if (index < 0 || static_cast<size_t>(index) >= data_size_)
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

SerializedBase::SerializedBase(const uint8_t* data, size_t data_size)
    : data_(data), data_size_(data_size) {};

SerializedBase::SerializedBase(SerializedBase&& h) noexcept {
  data_ = h.data_;
  data_size_ = h.data_size_;
  h.data_ = nullptr;
  h.data_size_ = 0;
}

SerializedBase& SerializedBase::operator=(SerializedBase&& h) noexcept {
  if (this != &h) {
    data_ = h.data_;
    data_size_ = h.data_size_;
    h.data_ = nullptr;
    h.data_size_ = 0;
  }
  return *this;
}

const char* SerializedBase::GetCString(int index) const {
  if (index < -1)
    return nullptr;

  if ((size_t)index >= data_size_)
    return nullptr;

  return reinterpret_cast<const char*>(data_ + index);
}

const void* SerializedBase::GetPtr(int index) const {
  if (index < -1)
    return nullptr;

  if ((size_t)index >= data_size_)
    return nullptr;

  return reinterpret_cast<const void*>(data_ + index);
}

bool SerializedBase::GetInt(int index, int* result) const {
  if (index < 0 || result == nullptr)
    return false;

  int32_t tmp = -1;

  if (index + sizeof(tmp) > data_size_)
    return false;

  auto* p = reinterpret_cast<uint8_t*>(&tmp);
  memcpy(p, data_ + index, sizeof(tmp));

  *result = tmp;

  return true;
}

bool SerializedBase::GetBuf(int index, void* buf, uint32_t size) const {
  if (index < 0 || index + size > data_size_)
    return false;

  memcpy(buf, data_ + index, size);

  return true;
}

const uint8_t* SerializedBase::GetData() const {
  return data_;
}

size_t SerializedBase::GetDataSize() const {
  return data_size_;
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

PkgInfoHandleView::PkgInfoHandleView(uint8_t* data, size_t data_size)
    : Serialized<PkgInfoIndex>(data, data_size, data_size - sizeof(*index_)) {}

PkgInfoHandleView& PkgInfoHandleView::operator=(PkgInfoHandleView&& h) noexcept {
  if (this != &h) {
    Serialized<PkgInfoIndex>::operator=(std::move(h));
  }
  return *this;
}

bool PkgInfoHandleView::operator<(const PkgInfoHandleView& h) {
  if (!GetPackage())
    return true;

  if (!h.GetPackage())
    return false;

  return strcmp(GetPackage(), h.GetPackage()) < 0;
}

const char* PkgInfoHandleView::GetKey() const {
  return GetPackage();
}

const uint8_t* PkgInfoHandleView::GetData() const {
  return SerializedBase::GetData();
}

uint32_t PkgInfoHandleView::GetDataSize() const {
  return SerializedBase::GetDataSize();
}

GET_CSTRING(PkgInfoHandleView, GetForAllUsers, for_all_users)
GET_CSTRING(PkgInfoHandleView, GetPackage, package)
GET_CSTRING(PkgInfoHandleView, GetVersion, version)
GET_CSTRING(PkgInfoHandleView, GetInstallLocation, installlocation)
GET_CSTRING(PkgInfoHandleView, GetNameSpace, ns)
GET_CSTRING(PkgInfoHandleView, GetRemovable, removable)
GET_CSTRING(PkgInfoHandleView, GetPreload, preload)
GET_CSTRING(PkgInfoHandleView, GetReadonly, readonly)
GET_CSTRING(PkgInfoHandleView, GetUpdate, update)
GET_CSTRING(PkgInfoHandleView, GetAppSetting, appsetting)
GET_CSTRING(PkgInfoHandleView, GetSystem, system)
GET_CSTRING(PkgInfoHandleView, GetType, type)
GET_CSTRING(PkgInfoHandleView, GetPackageSize, package_size)
GET_CSTRING(PkgInfoHandleView, GetInstalledTime, installed_time)
GET_CSTRING(PkgInfoHandleView, GetInstalledStorage, installed_storage)
GET_CSTRING(PkgInfoHandleView, GetStoreClientId, storeclient_id)
GET_CSTRING(PkgInfoHandleView, GetMainAppId, mainapp_id)
GET_CSTRING(PkgInfoHandleView, GetPackageUrl, package_url)
GET_CSTRING(PkgInfoHandleView, GetRootPath, root_path)
GET_CSTRING(PkgInfoHandleView, GetCscPath, csc_path)
GET_CSTRING(PkgInfoHandleView, GetNoDisplaySetting, nodisplay_setting)
GET_CSTRING(PkgInfoHandleView, GetSupportMode, support_mode)
GET_CSTRING(PkgInfoHandleView, GetSupportDisable, support_disable)
GET_CSTRING(PkgInfoHandleView, GetApiVersion, api_version)
GET_CSTRING(PkgInfoHandleView, GetTepName, tep_name)
GET_CSTRING(PkgInfoHandleView, GetZipMountFile, zip_mount_file)
GET_CSTRING(PkgInfoHandleView, GetBackendInstaller, backend_installer)
GET_CSTRING(PkgInfoHandleView, GetExternalPath, external_path)
GET_CSTRING(PkgInfoHandleView, GetUseSystemCerts, use_system_certs)
GET_CSTRING(PkgInfoHandleView, GetLocale, locale)
GET_CSTRING(PkgInfoHandleView, GetResType, res_type)
GET_CSTRING(PkgInfoHandleView, GetResVersion, res_version)
GET_CSTRING(PkgInfoHandleView, GetLib, lib)
GET_CSTRING(PkgInfoHandleView, GetIsDisabled, is_disabled)
GET_CSTRING(PkgInfoHandleView, GetLightUserSwitchMode, light_user_switch_mode)
GET_CSTRING(PkgInfoHandleView, GetFirstInstalledTime, first_installed_time)

GET_LIST_ITERATOR(const Icon, GetIcon, PkgInfoHandleView, icon)
GET_LIST_ITERATOR(const Label, GetLabel, PkgInfoHandleView, label)
GET_LIST_ITERATOR(const Author, GetAuthor, PkgInfoHandleView, author)
GET_LIST_ITERATOR(const Description, GetDescription, PkgInfoHandleView, description)
GET_LIST_ITERATOR(const Privilege, GetPrivileges, PkgInfoHandleView, privileges)
GET_LIST_ITERATOR(const AppdefinedPrivilege, GetAppdefinedPrivileges, PkgInfoHandleView, appdefined_privileges)
GET_LIST_ITERATOR(const AppdefinedPrivilege, GetProvidesAppDefinedPrivileges, PkgInfoHandleView, provides_appdefined_privileges)
GET_LIST_ITERATOR(const Dependency, GetDependencies, PkgInfoHandleView, dependencies)
GET_LIST_ITERATOR(const Plugin, GetPlugin, PkgInfoHandleView, plugin)
GET_LIST_ITERATOR(const ResAllowedPackage, GetResAllowedPackages, PkgInfoHandleView, res_allowed_packages)
GET_LIST_ITERATOR(const Metadata, GetMetadata, PkgInfoHandleView, metadata)

PkgInfoHandle::PkgInfoHandle(uint8_t* data, size_t data_size)
    : PkgInfoHandleView(data, data_size),
      ptr_(data, &free) {}

PkgInfoHandle& PkgInfoHandle::operator=(PkgInfoHandle&& h) noexcept {
  if (this != &h) {
    Serialized<PkgInfoIndex>::operator=(std::move(h));
    ptr_ = std::move(h.ptr_);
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

std::optional<PkgInfoHandle> PkgInfoHandle::Clone() const {
  uint8_t* raw = (uint8_t*)malloc(data_size_);
  if (!raw)
    return std::nullopt;

  memcpy(raw, data_, data_size_);
  return PkgInfoHandle(raw, data_size_);
}

std::optional<PkgInfoHandle> PkgInfoHandle::FromView(const PkgInfoHandleView& view) {
  uint8_t* raw = (uint8_t*)malloc(view.GetDataSize());
  if (!raw)
    return std::nullopt;

  memcpy(raw, view.GetData(), view.GetDataSize());
  return PkgInfoHandle(raw, view.GetDataSize());
}

AppInfoHandleView::AppInfoHandleView(uint8_t* data, size_t data_size)
    : Serialized<AppInfoIndex>(data, data_size, data_size - sizeof(*index_)) {}

AppInfoHandleView& AppInfoHandleView::operator=(AppInfoHandleView&& h) noexcept {
  if (this != &h) {
    Serialized<AppInfoIndex>::operator=(std::move(h));
  }
  return *this;
}

bool AppInfoHandleView::operator<(const AppInfoHandleView& h) {
  if (!GetAppId())
    return true;

  if (!h.GetAppId())
    return false;

  return strcmp(GetAppId(), h.GetAppId()) < 0;
}

GET_CSTRING(AppInfoHandleView, GetAppId, appid)
GET_CSTRING(AppInfoHandleView, GetExec, exec)
GET_CSTRING(AppInfoHandleView, GetNodisplay, nodisplay)
GET_CSTRING(AppInfoHandleView, GetMultiple, multiple)
GET_CSTRING(AppInfoHandleView, GetTaskManage, taskmanage)
GET_CSTRING(AppInfoHandleView, GetType, type)
GET_CSTRING(AppInfoHandleView, GetCategories, categories)
GET_CSTRING(AppInfoHandleView, GetExtraid, extraid)
GET_CSTRING(AppInfoHandleView, GetHwAcceleration, hwacceleration)
GET_CSTRING(AppInfoHandleView, GetScreenReader, screenreader)
GET_CSTRING(AppInfoHandleView, GetMainApp, mainapp)
GET_CSTRING(AppInfoHandleView, GetPackage, package)
GET_CSTRING(AppInfoHandleView, GetRecentimage, recentimage)
GET_CSTRING(AppInfoHandleView, GetLaunchCondition, launchcondition)
GET_CSTRING(AppInfoHandleView, GetIndicatorDisplay, indicatordisplay)
GET_CSTRING(AppInfoHandleView, GetPortraitImg, portraitimg)
GET_CSTRING(AppInfoHandleView, GetLandscapeImg, landscapeimg)
GET_CSTRING(AppInfoHandleView, GetEffectImageType, effectimage_type)
GET_CSTRING(AppInfoHandleView, GetGuestModeVisibility, guestmode_visibility)
GET_CSTRING(AppInfoHandleView, GetComponent, component)
GET_CSTRING(AppInfoHandleView, GetPermissionType, permission_type)
GET_CSTRING(AppInfoHandleView, GetComponentType, component_type)
GET_CSTRING(AppInfoHandleView, GetPreload, preload)
GET_CSTRING(AppInfoHandleView, GetSubmode, submode)
GET_CSTRING(AppInfoHandleView, GetSubmodeMainId, submode_mainid)
GET_CSTRING(AppInfoHandleView, GetProcessPool, process_pool)
GET_CSTRING(AppInfoHandleView, GetInstalledStorage, installed_storage)
GET_CSTRING(AppInfoHandleView, GetAutoRestart, autorestart)
GET_CSTRING(AppInfoHandleView, GetOnboot, onboot)
GET_CSTRING(AppInfoHandleView, GetSupportDisable, support_disable)
GET_CSTRING(AppInfoHandleView, GetUiGadget, ui_gadget)
GET_CSTRING(AppInfoHandleView, GetLaunchMode, launch_mode)
GET_CSTRING(AppInfoHandleView, GetSupportAmbient, support_ambient)
GET_CSTRING(AppInfoHandleView, GetSetupAppId, setup_appid)
GET_CSTRING(AppInfoHandleView, GetAliasAppid, alias_appid)
GET_CSTRING(AppInfoHandleView, GetEffectiveAppId, effective_appid)
GET_CSTRING(AppInfoHandleView, GetPackageType, package_type)
GET_CSTRING(AppInfoHandleView, GetTepName, tep_name)
GET_CSTRING(AppInfoHandleView, GetZipMountFile, zip_mount_file)
GET_CSTRING(AppInfoHandleView, GetRootPath, root_path)
GET_CSTRING(AppInfoHandleView, GetApiVersion, api_version)
GET_CSTRING(AppInfoHandleView, GetForAllUsers, for_all_users)
GET_CSTRING(AppInfoHandleView, GetIsDisabled, is_disabled)
GET_CSTRING(AppInfoHandleView, GetSplashScreenDisplay, splash_screen_display)
GET_CSTRING(AppInfoHandleView, GetExternalPath, external_path)
GET_CSTRING(AppInfoHandleView, GetPackageSystem, package_system)
GET_CSTRING(AppInfoHandleView, GetRemovable, removable)
GET_CSTRING(AppInfoHandleView, GetPackageInstalledTime, package_installed_time)
GET_CSTRING(AppInfoHandleView, GetSupportMode, support_mode)
GET_CSTRING(AppInfoHandleView, GetLocale, locale)
GET_CSTRING(AppInfoHandleView, GetLightUserSwitchMode, light_user_switch_mode)
GET_CSTRING(AppInfoHandleView, GetIsPackageDisabled, is_package_disabled)

std::optional<shared_memory::HandleMappingData> AppInfoHandleView::GetPkgMappingData() const {
  const void* ptr = GetPtr(index_->pkg_index);
  if (ptr == nullptr)
    return std::nullopt;

  shared_memory::HandleMappingData result;
  memcpy(&result, ptr, sizeof(result));

  return result;
}

GET_LIST_ITERATOR(const Label, GetLabel, AppInfoHandleView, label)
GET_LIST_ITERATOR(const Icon, GetIcon, AppInfoHandleView, icon)
GET_LIST_ITERATOR(const Image, GetImage, AppInfoHandleView, image)
GET_LIST_ITERATOR(const char*, GetCategory, AppInfoHandleView, category)
GET_LIST_ITERATOR(const Metadata, GetMetadata, AppInfoHandleView, metadata)
GET_LIST_ITERATOR(const char*, GetBackgroundCategory, AppInfoHandleView, background_category)
GET_LIST_ITERATOR(const Appcontrol, GetAppcontrol, AppInfoHandleView, appcontrol)
GET_LIST_ITERATOR(const SplashScreen, GetSplashscreens, AppInfoHandleView, splashscreens)
GET_LIST_ITERATOR(const ResControl, GetResControl, AppInfoHandleView, res_control)

const char* AppInfoHandleView::GetKey() const {
  return GetAppId();
}

const uint8_t* AppInfoHandleView::GetData() const {
  return SerializedBase::GetData();
}

uint32_t AppInfoHandleView::GetDataSize() const {
  return SerializedBase::GetDataSize();
}

AppInfoHandle::AppInfoHandle(uint8_t* data, size_t data_size)
    : AppInfoHandleView(data, data_size),
      ptr_(data, &free) {}

AppInfoHandle& AppInfoHandle::operator=(AppInfoHandle&& h) noexcept {
  if (this != &h) {
    Serialized<AppInfoIndex>::operator=(std::move(h));
    ptr_ = std::move(h.ptr_);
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

std::optional<AppInfoHandle> AppInfoHandle::Clone() const {
  uint8_t* raw = (uint8_t*)malloc(data_size_);
  if (!raw)
    return std::nullopt;

  memcpy(raw, data_, data_size_);
  return AppInfoHandle(raw, data_size_);
}

std::optional<AppInfoHandle> AppInfoHandle::FromView(const AppInfoHandleView& view) {
  uint8_t* raw = (uint8_t*)malloc(view.GetDataSize());
  if (!raw)
    return std::nullopt;

  memcpy(raw, view.GetData(), view.GetDataSize());
  return AppInfoHandle(raw, view.GetDataSize());
}

}  // namespace pkgmgr_common
