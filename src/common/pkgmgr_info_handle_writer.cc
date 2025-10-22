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

#include "pkgmgr_info_handle_writer.hh"

#include <queue>
#include <vector>

#include "appinfo_parcelable.hh"
#include "pkgmgr_info_handle.hh"
#include "pkgmgrinfo_private.h"
#include "shared_memory/shm_config.hh"
#include "utils/logging.hh"

#undef LOG_TAG
#define LOG_TAG "PKGMGR_INFO"

namespace {

int GetIndex(const tizen_base::Parcel& parcel) {
  return (int)parcel.GetDataSize();
}

int WriteCString(tizen_base::Parcel& parcel, const char* str) {
  if (!str) return -1;

  int index = GetIndex(parcel);
  parcel.Write(str, strlen(str) + 1);
  return index;
}

int Write(tizen_base::Parcel& parcel, const void* ptr, size_t len) {
  if (!ptr) return -1;

  int index = GetIndex(parcel);
  parcel.Write(ptr, len);
  return index;
}

}  // namespace

namespace pkgmgr_common {

namespace ps = pkgmgr_common::shared_memory;

IconWriter::IconWriter(tizen_base::Parcel& parcel) : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

IconWriter& IconWriter::WriteText(const char* text) {
  index_.text = WriteCString(parcel_, text);
  return *this;
}

IconWriter& IconWriter::WriteLang(const char* lang) {
  index_.lang = WriteCString(parcel_, lang);
  return *this;
}

IconWriter& IconWriter::WriteSection(const char* section) {
  index_.section = WriteCString(parcel_, section);
  return *this;
}

IconWriter& IconWriter::WriteSize(const char* size) {
  index_.size = WriteCString(parcel_, size);
  return *this;
}

IconWriter& IconWriter::WriteResolution(const char* resolution) {
  index_.resolution = WriteCString(parcel_, resolution);
  return *this;
}

IconWriter& IconWriter::WriteDpi(const char* dpi) {
  index_.dpi = WriteCString(parcel_, dpi);
  return *this;
}

int IconWriter::Commit() { return Write(parcel_, &index_, sizeof(index_)); }

LabelWriter::LabelWriter(tizen_base::Parcel& parcel) : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

LabelWriter& LabelWriter::WriteName(const char* name) {
  index_.name = WriteCString(parcel_, name);
  return *this;
}

LabelWriter& LabelWriter::WriteText(const char* text) {
  index_.text = WriteCString(parcel_, text);
  return *this;
}

LabelWriter& LabelWriter::WriteLang(const char* lang) {
  index_.lang = WriteCString(parcel_, lang);
  return *this;
}

int LabelWriter::Commit() { return Write(parcel_, &index_, sizeof(index_)); }

AuthorWriter::AuthorWriter(tizen_base::Parcel& parcel) : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

AuthorWriter& AuthorWriter::WriteEmail(const char* email) {
  index_.email = WriteCString(parcel_, email);
  return *this;
}

AuthorWriter& AuthorWriter::WriteHref(const char* href) {
  index_.href = WriteCString(parcel_, href);
  return *this;
}

AuthorWriter& AuthorWriter::WriteText(const char* text) {
  index_.text = WriteCString(parcel_, text);
  return *this;
}

AuthorWriter& AuthorWriter::WriteLang(const char* lang) {
  index_.lang = WriteCString(parcel_, lang);
  return *this;
}
int AuthorWriter::Commit() { return Write(parcel_, &index_, sizeof(index_)); }

LicenseWriter::LicenseWriter(tizen_base::Parcel& parcel) : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

LicenseWriter& LicenseWriter::WriteText(const char* text) {
  index_.text = WriteCString(parcel_, text);
  return *this;
}

LicenseWriter& LicenseWriter::WriteLang(const char* lang) {
  index_.lang = WriteCString(parcel_, lang);
  return *this;
}

int LicenseWriter::Commit() { return Write(parcel_, &index_, sizeof(index_)); }

DescriptionWriter::DescriptionWriter(tizen_base::Parcel& parcel)
    : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

DescriptionWriter& DescriptionWriter::WriteName(const char* name) {
  index_.name = WriteCString(parcel_, name);
  return *this;
}

DescriptionWriter& DescriptionWriter::WriteText(const char* text) {
  index_.text = WriteCString(parcel_, text);
  return *this;
}

DescriptionWriter& DescriptionWriter::WriteLang(const char* lang) {
  index_.lang = WriteCString(parcel_, lang);
  return *this;
}

int DescriptionWriter::Commit() {
  return Write(parcel_, &index_, sizeof(index_));
}

PrivilegeWriter::PrivilegeWriter(tizen_base::Parcel& parcel) : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

PrivilegeWriter& PrivilegeWriter::WriteType(const char* type) {
  index_.type = WriteCString(parcel_, type);
  return *this;
}

PrivilegeWriter& PrivilegeWriter::WriteValue(const char* value) {
  index_.value = WriteCString(parcel_, value);
  return *this;
}

int PrivilegeWriter::Commit() {
  return Write(parcel_, &index_, sizeof(index_));
}

AppdefinedPrivilegeWriter::AppdefinedPrivilegeWriter(tizen_base::Parcel& parcel)
    : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

AppdefinedPrivilegeWriter& AppdefinedPrivilegeWriter::WriteType(
    const char* type) {
  index_.type = WriteCString(parcel_, type);
  return *this;
}

AppdefinedPrivilegeWriter& AppdefinedPrivilegeWriter::WriteValue(
    const char* value) {
  index_.value = WriteCString(parcel_, value);
  return *this;
}

AppdefinedPrivilegeWriter& AppdefinedPrivilegeWriter::WriteLicense(
    const char* license) {
  index_.license = WriteCString(parcel_, license);
  return *this;
}

int AppdefinedPrivilegeWriter::Commit() {
  return Write(parcel_, &index_, sizeof(index_));
}

DependencyWriter::DependencyWriter(tizen_base::Parcel& parcel)
    : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

DependencyWriter& DependencyWriter::WritePkgid(const char* pkgid) {
  index_.pkgid = WriteCString(parcel_, pkgid);
  return *this;
}

DependencyWriter& DependencyWriter::WriteDependsOn(const char* depends_on) {
  index_.depends_on = WriteCString(parcel_, depends_on);
  return *this;
}

DependencyWriter& DependencyWriter::WriteType(const char* type) {
  index_.type = WriteCString(parcel_, type);
  return *this;
}

DependencyWriter& DependencyWriter::WriteRequiredVersion(
    const char* required_version) {
  index_.required_version = WriteCString(parcel_, required_version);
  return *this;
}

int DependencyWriter::Commit() {
  return Write(parcel_, &index_, sizeof(index_));
}

PluginWriter::PluginWriter(tizen_base::Parcel& parcel) : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

PluginWriter& PluginWriter::WritePkgid(const char* pkgid) {
  index_.pkgid = WriteCString(parcel_, pkgid);
  return *this;
}

PluginWriter& PluginWriter::WriteAppid(const char* appid) {
  index_.appid = WriteCString(parcel_, appid);
  return *this;
}

PluginWriter& PluginWriter::WritePluginType(const char* plugin_type) {
  index_.plugin_type = WriteCString(parcel_, plugin_type);
  return *this;
}

PluginWriter& PluginWriter::WritePluginName(const char* plugin_name) {
  index_.plugin_name = WriteCString(parcel_, plugin_name);
  return *this;
}

int PluginWriter::Commit() { return Write(parcel_, &index_, sizeof(index_)); }

ResAllowedPackageWriter::ResAllowedPackageWriter(tizen_base::Parcel& parcel)
    : parcel_(parcel), required_privilege_list_writer_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

ResAllowedPackageWriter& ResAllowedPackageWriter::WriteAllowedPackage(
    const char* allowed_package) {
  index_.allowed_package = WriteCString(parcel_, allowed_package);
  return *this;
}

ListWriter<char*>& ResAllowedPackageWriter::GetRequiredPrivilegeWriter() {
  return required_privilege_list_writer_;
}

int ResAllowedPackageWriter::Commit() {
  index_.required_privileges = required_privilege_list_writer_.Commit();
  return Write(parcel_, &index_, sizeof(index_));
}

MetadataWriter::MetadataWriter(tizen_base::Parcel& parcel) : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

MetadataWriter& MetadataWriter::WriteKey(const char* key) {
  index_.key = WriteCString(parcel_, key);
  return *this;
}

MetadataWriter& MetadataWriter::WriteValue(const char* value) {
  index_.value = WriteCString(parcel_, value);
  return *this;
}

int MetadataWriter::Commit() { return Write(parcel_, &index_, sizeof(index_)); }

ImageWriter::ImageWriter(tizen_base::Parcel& parcel) : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

ImageWriter& ImageWriter::WriteText(const char* text) {
  index_.text = WriteCString(parcel_, text);
  return *this;
}

ImageWriter& ImageWriter::WriteLang(const char* lang) {
  index_.lang = WriteCString(parcel_, lang);
  return *this;
}

ImageWriter& ImageWriter::WriteSection(const char* section) {
  index_.section = WriteCString(parcel_, section);
  return *this;
}

int ImageWriter::Commit() { return Write(parcel_, &index_, sizeof(index_)); }

DataControlWriter::DataControlWriter(tizen_base::Parcel& parcel)
    : parcel_(parcel), privilege_list_writer_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

DataControlWriter& DataControlWriter::WriteProviderId(const char* providerid) {
  index_.providerid = WriteCString(parcel_, providerid);
  return *this;
}

DataControlWriter& DataControlWriter::WriteAccess(const char* access) {
  index_.access = WriteCString(parcel_, access);
  return *this;
}

DataControlWriter& DataControlWriter::WriteType(const char* type) {
  index_.type = WriteCString(parcel_, type);
  return *this;
}

DataControlWriter& DataControlWriter::WriteTrusted(const char* trusted) {
  index_.trusted = WriteCString(parcel_, trusted);
  return *this;
}

ListWriter<char*>& DataControlWriter::GetPrivilegeListWriter() {
  return privilege_list_writer_;
}

int DataControlWriter::Commit() {
  index_.privileges = privilege_list_writer_.Commit();
  return Write(parcel_, &index_, sizeof(index_));
}

AppcontrolWriter::AppcontrolWriter(tizen_base::Parcel& parcel)
    : parcel_(parcel), privilege_list_writer_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

AppcontrolWriter& AppcontrolWriter::WriteOperation(const char* operation) {
  index_.operation = WriteCString(parcel_, operation);
  return *this;
}

AppcontrolWriter& AppcontrolWriter::WriteUri(const char* uri) {
  index_.uri = WriteCString(parcel_, uri);
  return *this;
}

AppcontrolWriter& AppcontrolWriter::WriteMime(const char* mime) {
  index_.mime = WriteCString(parcel_, mime);
  return *this;
}

AppcontrolWriter& AppcontrolWriter::WriteVisibility(const char* visibility) {
  index_.visibility = WriteCString(parcel_, visibility);
  return *this;
}

AppcontrolWriter& AppcontrolWriter::WriteId(const char* id) {
  index_.id = WriteCString(parcel_, id);
  return *this;
}

ListWriter<char*>& AppcontrolWriter::GetPrivilegeListWriter() {
  return privilege_list_writer_;
}

int AppcontrolWriter::Commit() {
  index_.privileges = privilege_list_writer_.Commit();
  return Write(parcel_, &index_, sizeof(index_));
}

SplashScreenWriter::SplashScreenWriter(tizen_base::Parcel& parcel)
    : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

SplashScreenWriter& SplashScreenWriter::WriteSrc(const char* src) {
  index_.src = WriteCString(parcel_, src);
  return *this;
}

SplashScreenWriter& SplashScreenWriter::WriteType(const char* type) {
  index_.type = WriteCString(parcel_, type);
  return *this;
}

SplashScreenWriter& SplashScreenWriter::WriteDpi(const char* dpi) {
  index_.dpi = WriteCString(parcel_, dpi);
  return *this;
}

SplashScreenWriter& SplashScreenWriter::WriteOrientation(
    const char* orientation) {
  index_.orientation = WriteCString(parcel_, orientation);
  return *this;
}

SplashScreenWriter& SplashScreenWriter::WriteIndicatordisplay(
    const char* indicatordisplay) {
  index_.indicatordisplay = WriteCString(parcel_, indicatordisplay);
  return *this;
}

SplashScreenWriter& SplashScreenWriter::WriteOperation(const char* operation) {
  index_.operation = WriteCString(parcel_, operation);
  return *this;
}

SplashScreenWriter& SplashScreenWriter::WriteColorDepth(
    const char* color_depth) {
  index_.color_depth = WriteCString(parcel_, color_depth);
  return *this;
}

int SplashScreenWriter::Commit() {
  return Write(parcel_, &index_, sizeof(index_));
}

ResControlWriter::ResControlWriter(tizen_base::Parcel& parcel)
    : parcel_(parcel) {
  memset(&index_, -1, sizeof(index_));
}

ResControlWriter& ResControlWriter::WriteResType(const char* res_type) {
  index_.res_type = WriteCString(parcel_, res_type);
  return *this;
}

ResControlWriter& ResControlWriter::WriteMinResVersion(
    const char* min_res_version) {
  index_.min_res_version = WriteCString(parcel_, min_res_version);
  return *this;
}

ResControlWriter& ResControlWriter::WriteMaxResVersion(
    const char* max_res_version) {
  index_.max_res_version = WriteCString(parcel_, max_res_version);
  return *this;
}

ResControlWriter& ResControlWriter::WriteAutoClose(const char* auto_close) {
  index_.auto_close = WriteCString(parcel_, auto_close);
  return *this;
}

int ResControlWriter::Commit() {
  return Write(parcel_, &index_, sizeof(index_));
}

PkgInfoHandleWriter::PkgInfoHandleWriter()
    : icon_list_writer_(parcel_),
      label_list_writer_(parcel_),
      author_list_writer_(parcel_),
      description_list_writer_(parcel_),
      privileges_list_writer_(parcel_),
      appdefined_privileges_list_writer_(parcel_),
      provides_appdefined_privileges_list_writer_(parcel_),
      dependencies_list_writer_(parcel_),
      plugin_list_writer_(parcel_),
      res_allowed_packages_list_writer_(parcel_),
      metadata_list_writer_(parcel_),
      deviceprofile_list_writer_(parcel_) {
  memset(&index_, -1, sizeof(index_));
}

void PkgInfoHandleWriter::WriteForAllUsers(const char* for_all_users) {
  index_.for_all_users = WriteCString(parcel_, for_all_users);
}

void PkgInfoHandleWriter::WritePackage(const char* package) {
  index_.package = WriteCString(parcel_, package);
}

void PkgInfoHandleWriter::WriteVersion(const char* version) {
  index_.version = WriteCString(parcel_, version);
}

void PkgInfoHandleWriter::WriteInstallLocation(const char* installlocation) {
  index_.installlocation = WriteCString(parcel_, installlocation);
}

void PkgInfoHandleWriter::WriteNameSpace(const char* ns) {
  index_.ns = WriteCString(parcel_, ns);
}

void PkgInfoHandleWriter::WriteRemovable(const char* removable) {
  index_.removable = WriteCString(parcel_, removable);
}

void PkgInfoHandleWriter::WritePreload(const char* preload) {
  index_.preload = WriteCString(parcel_, preload);
}

void PkgInfoHandleWriter::WriteReadonly(const char* readonly) {
  index_.readonly = WriteCString(parcel_, readonly);
}

void PkgInfoHandleWriter::WriteUpdate(const char* update) {
  index_.update = WriteCString(parcel_, update);
}

void PkgInfoHandleWriter::WriteAppSetting(const char* appsetting) {
  index_.appsetting = WriteCString(parcel_, appsetting);
}

void PkgInfoHandleWriter::WriteSystem(const char* system) {
  index_.system = WriteCString(parcel_, system);
}

void PkgInfoHandleWriter::WriteType(const char* type) {
  index_.type = WriteCString(parcel_, type);
}

void PkgInfoHandleWriter::WritePackageSize(const char* package_size) {
  index_.package_size = WriteCString(parcel_, package_size);
}

void PkgInfoHandleWriter::WriteInstalledTime(const char* installed_time) {
  index_.installed_time = WriteCString(parcel_, installed_time);
}

void PkgInfoHandleWriter::WriteInstalledStorage(const char* installed_storage) {
  index_.installed_storage = WriteCString(parcel_, installed_storage);
}

void PkgInfoHandleWriter::WriteStoreClientId(const char* storeclient_id) {
  index_.storeclient_id = WriteCString(parcel_, storeclient_id);
}

void PkgInfoHandleWriter::WriteMainAppId(const char* mainapp_id) {
  index_.mainapp_id = WriteCString(parcel_, mainapp_id);
}

void PkgInfoHandleWriter::WritePackageUrl(const char* package_url) {
  index_.package_url = WriteCString(parcel_, package_url);
}

void PkgInfoHandleWriter::WriteRootPath(const char* root_path) {
  index_.root_path = WriteCString(parcel_, root_path);
}

void PkgInfoHandleWriter::WriteCscPath(const char* csc_path) {
  index_.csc_path = WriteCString(parcel_, csc_path);
}

void PkgInfoHandleWriter::WriteNoDisplaySetting(const char* nodisplay_setting) {
  index_.nodisplay_setting = WriteCString(parcel_, nodisplay_setting);
}

void PkgInfoHandleWriter::WriteSupportMode(const char* support_mode) {
  index_.support_mode = WriteCString(parcel_, support_mode);
}

void PkgInfoHandleWriter::WriteSupportDisable(const char* support_disable) {
  index_.support_disable = WriteCString(parcel_, support_disable);
}

void PkgInfoHandleWriter::WriteApiVersion(const char* api_version) {
  index_.api_version = WriteCString(parcel_, api_version);
}

void PkgInfoHandleWriter::WriteTepName(const char* tep_name) {
  index_.tep_name = WriteCString(parcel_, tep_name);
}

void PkgInfoHandleWriter::WriteZipMountFile(const char* zip_mount_file) {
  index_.zip_mount_file = WriteCString(parcel_, zip_mount_file);
}

void PkgInfoHandleWriter::WriteBackendInstaller(const char* backend_installer) {
  index_.backend_installer = WriteCString(parcel_, backend_installer);
}

void PkgInfoHandleWriter::WriteExternalPath(const char* external_path) {
  index_.external_path = WriteCString(parcel_, external_path);
}

void PkgInfoHandleWriter::WriteUseSystemCerts(const char* use_system_certs) {
  index_.use_system_certs = WriteCString(parcel_, use_system_certs);
}

void PkgInfoHandleWriter::WriteLocale(const char* locale) {
  index_.locale = WriteCString(parcel_, locale);
}

void PkgInfoHandleWriter::WriteResType(const char* res_type) {
  index_.res_type = WriteCString(parcel_, res_type);
}

void PkgInfoHandleWriter::WriteResVersion(const char* res_version) {
  index_.res_version = WriteCString(parcel_, res_version);
}

void PkgInfoHandleWriter::WriteLib(const char* lib) {
  index_.lib = WriteCString(parcel_, lib);
}

void PkgInfoHandleWriter::WriteIsDisabled(const char* is_disabled) {
  index_.is_disabled = WriteCString(parcel_, is_disabled);
}

void PkgInfoHandleWriter::WriteLightUserSwitchMode(
    const char* light_user_switch_mode) {
  index_.light_user_switch_mode = WriteCString(parcel_, light_user_switch_mode);
}

void PkgInfoHandleWriter::WriteFirstInstalledTime(
    const char* first_installed_time) {
  index_.first_installed_time = WriteCString(parcel_, first_installed_time);
}

ListWriter<IconWriter>& PkgInfoHandleWriter::GetIconListWriter() {
  return icon_list_writer_;
}

ListWriter<LabelWriter>& PkgInfoHandleWriter::GetLabelListWriter() {
  return label_list_writer_;
}

ListWriter<AuthorWriter>& PkgInfoHandleWriter::GetAuthorListWriter() {
  return author_list_writer_;
}

ListWriter<DescriptionWriter>& PkgInfoHandleWriter::GetDescriptionListWriter() {
  return description_list_writer_;
}

ListWriter<PrivilegeWriter>& PkgInfoHandleWriter::GetPrivilegesListWriter() {
  return privileges_list_writer_;
}

ListWriter<AppdefinedPrivilegeWriter>&
PkgInfoHandleWriter::GetAppdefinedPrivilegesListWriter() {
  return appdefined_privileges_list_writer_;
}

ListWriter<AppdefinedPrivilegeWriter>&
PkgInfoHandleWriter::GetProvidesAppDefinedPrivilegesListWriter() {
  return provides_appdefined_privileges_list_writer_;
}

ListWriter<DependencyWriter>& PkgInfoHandleWriter::GetDependenciesListWriter() {
  return dependencies_list_writer_;
}

ListWriter<PluginWriter>& PkgInfoHandleWriter::GetPluginListWriter() {
  return plugin_list_writer_;
}

ListWriter<ResAllowedPackageWriter>&
PkgInfoHandleWriter::GetResAllowedPackagesListWriter() {
  return res_allowed_packages_list_writer_;
}

ListWriter<MetadataWriter>& PkgInfoHandleWriter::GetMetadataListWriter() {
  return metadata_list_writer_;
}

ListWriter<char*>& PkgInfoHandleWriter::GetDeviceprofileListWriter() {
  return deviceprofile_list_writer_;
}

PkgInfoHandle PkgInfoHandleWriter::FromPackageX(package_x* package) {
  PkgInfoHandleWriter writer;
  writer.WriteForAllUsers(package->for_all_users);
  writer.WritePackage(package->package);
  writer.WriteVersion(package->version);
  writer.WriteInstallLocation(package->installlocation);
  writer.WriteNameSpace(package->ns);
  writer.WriteRemovable(package->removable);
  writer.WritePreload(package->preload);
  writer.WriteReadonly(package->readonly);
  writer.WriteUpdate(package->update);
  writer.WriteAppSetting(package->appsetting);
  writer.WriteSystem(package->system);
  writer.WriteType(package->type);
  writer.WritePackageSize(package->package_size);
  writer.WriteInstalledTime(package->installed_time);
  writer.WriteInstalledStorage(package->installed_storage);
  writer.WriteStoreClientId(package->storeclient_id);
  writer.WriteMainAppId(package->mainapp_id);
  writer.WritePackageUrl(package->package_url);
  writer.WriteRootPath(package->root_path);
  writer.WriteCscPath(package->csc_path);
  writer.WriteNoDisplaySetting(package->nodisplay_setting);
  writer.WriteSupportMode(package->support_mode);
  writer.WriteSupportDisable(package->support_disable);
  writer.WriteApiVersion(package->api_version);
  writer.WriteTepName(package->tep_name);
  writer.WriteZipMountFile(package->zip_mount_file);
  writer.WriteBackendInstaller(package->backend_installer);
  writer.WriteExternalPath(package->external_path);
  writer.WriteUseSystemCerts(package->use_system_certs);
  writer.WriteLocale(package->locale);
  writer.WriteResType(package->res_type);
  writer.WriteResVersion(package->res_version);
  writer.WriteLib(package->lib);
  writer.WriteIsDisabled(package->is_disabled);
  writer.WriteLightUserSwitchMode(package->light_user_switch_mode);
  writer.WriteFirstInstalledTime(package->first_installed_time);

  return writer.ExtractPkgInfo();
}

PkgInfoHandle PkgInfoHandleWriter::ExtractPkgInfo() {
  index_.icon = icon_list_writer_.Commit();
  index_.label = label_list_writer_.Commit();
  index_.author = author_list_writer_.Commit();
  index_.description = description_list_writer_.Commit();
  index_.privileges = privileges_list_writer_.Commit();
  index_.appdefined_privileges = appdefined_privileges_list_writer_.Commit();
  index_.provides_appdefined_privileges =
      provides_appdefined_privileges_list_writer_.Commit();
  index_.dependencies = dependencies_list_writer_.Commit();
  index_.plugin = plugin_list_writer_.Commit();
  index_.res_allowed_packages = res_allowed_packages_list_writer_.Commit();
  index_.metadata = metadata_list_writer_.Commit();

  parcel_.Write(&index_, sizeof(index_));

  size_t size;
  uint8_t* raw = parcel_.Detach(&size);

  return PkgInfoHandle(raw, size);
}

AppInfoHandleWriter::AppInfoHandleWriter()
    : label_writer_(parcel_),
      icon_writer_(parcel_),
      image_writer_(parcel_),
      category_writer_(parcel_),
      metadata_writer_(parcel_),
      datacontrol_writer_(parcel_),
      background_category_writer_(parcel_),
      appcontrol_writer_(parcel_),
      splash_screens_writer_(parcel_),
      res_control_writer_(parcel_) {
  memset(&index_, -1, sizeof(index_));
}

void AppInfoHandleWriter::WriteAppId(const char* appid) {
  index_.appid = WriteCString(parcel_, appid);
}

void AppInfoHandleWriter::WriteExec(const char* exec) {
  index_.exec = WriteCString(parcel_, exec);
}

void AppInfoHandleWriter::WriteNodisplay(const char* nodisplay) {
  index_.nodisplay = WriteCString(parcel_, nodisplay);
}

void AppInfoHandleWriter::WriteMultiple(const char* multiple) {
  index_.multiple = WriteCString(parcel_, multiple);
}

void AppInfoHandleWriter::WriteTaskManage(const char* taskmanage) {
  index_.taskmanage = WriteCString(parcel_, taskmanage);
}

void AppInfoHandleWriter::WriteType(const char* type) {
  index_.type = WriteCString(parcel_, type);
}

void AppInfoHandleWriter::WriteCategories(const char* categories) {
  index_.categories = WriteCString(parcel_, categories);
}

void AppInfoHandleWriter::WriteExtraid(const char* extraid) {
  index_.extraid = WriteCString(parcel_, extraid);
}

void AppInfoHandleWriter::WriteHwAcceleration(const char* hwacceleration) {
  index_.hwacceleration = WriteCString(parcel_, hwacceleration);
}

void AppInfoHandleWriter::WriteScreenReader(const char* screenreader) {
  index_.screenreader = WriteCString(parcel_, screenreader);
}

void AppInfoHandleWriter::WriteMainApp(const char* mainapp) {
  index_.mainapp = WriteCString(parcel_, mainapp);
}

void AppInfoHandleWriter::WritePackage(const char* package) {
  index_.package = WriteCString(parcel_, package);
}

void AppInfoHandleWriter::WriteRecentimage(const char* recentimage) {
  index_.recentimage = WriteCString(parcel_, recentimage);
}

void AppInfoHandleWriter::WriteLaunchCondition(const char* launchcondition) {
  index_.launchcondition = WriteCString(parcel_, launchcondition);
}

void AppInfoHandleWriter::WriteIndicatorDisplay(const char* indicatordisplay) {
  index_.indicatordisplay = WriteCString(parcel_, indicatordisplay);
}

void AppInfoHandleWriter::WritePortraitImg(const char* portraitimg) {
  index_.portraitimg = WriteCString(parcel_, portraitimg);
}

void AppInfoHandleWriter::WriteLandscapeImg(const char* landscapeimg) {
  index_.landscapeimg = WriteCString(parcel_, landscapeimg);
}

void AppInfoHandleWriter::WriteEffecImageType(const char* effectimage_type) {
  index_.effectimage_type = WriteCString(parcel_, effectimage_type);
}

void AppInfoHandleWriter::WriteGuestModeVisibility(
    const char* guestmode_visibility) {
  index_.guestmode_visibility = WriteCString(parcel_, guestmode_visibility);
}

void AppInfoHandleWriter::WriteComponent(const char* component) {
  index_.component = WriteCString(parcel_, component);
}

void AppInfoHandleWriter::WritePermissionType(const char* permission_type) {
  index_.permission_type = WriteCString(parcel_, permission_type);
}

void AppInfoHandleWriter::WriteComponentType(const char* component_type) {
  index_.component_type = WriteCString(parcel_, component_type);
}

void AppInfoHandleWriter::WritePreload(const char* preload) {
  index_.preload = WriteCString(parcel_, preload);
}

void AppInfoHandleWriter::WriteSubmode(const char* submode) {
  index_.submode = WriteCString(parcel_, submode);
}

void AppInfoHandleWriter::WriteSubmodeMainId(const char* submode_mainid) {
  index_.submode_mainid = WriteCString(parcel_, submode_mainid);
}

void AppInfoHandleWriter::WriteProcessPool(const char* process_pool) {
  index_.process_pool = WriteCString(parcel_, process_pool);
}

void AppInfoHandleWriter::WriteInstalledStorage(const char* installed_storage) {
  index_.installed_storage = WriteCString(parcel_, installed_storage);
}

void AppInfoHandleWriter::WriteAutoRestart(const char* autorestart) {
  index_.autorestart = WriteCString(parcel_, autorestart);
}

void AppInfoHandleWriter::WriteOnboot(const char* onboot) {
  index_.onboot = WriteCString(parcel_, onboot);
}

void AppInfoHandleWriter::WriteSupportDisable(const char* support_disable) {
  index_.support_disable = WriteCString(parcel_, support_disable);
}

void AppInfoHandleWriter::WriteUiGadget(const char* ui_gadget) {
  index_.ui_gadget = WriteCString(parcel_, ui_gadget);
}

void AppInfoHandleWriter::WriteLaunchMode(const char* launch_mode) {
  index_.launch_mode = WriteCString(parcel_, launch_mode);
}

void AppInfoHandleWriter::WriteSupportAmbient(const char* support_ambient) {
  index_.support_ambient = WriteCString(parcel_, support_ambient);
}

void AppInfoHandleWriter::WriteSetupAppId(const char* setup_appid) {
  index_.setup_appid = WriteCString(parcel_, setup_appid);
}

void AppInfoHandleWriter::WriteAliasAppid(const char* alias_appid) {
  index_.alias_appid = WriteCString(parcel_, alias_appid);
}

void AppInfoHandleWriter::WriteEffectiveAppId(const char* effective_appid) {
  index_.effective_appid = WriteCString(parcel_, effective_appid);
}

void AppInfoHandleWriter::WritePackageType(const char* package_type) {
  index_.package_type = WriteCString(parcel_, package_type);
}

void AppInfoHandleWriter::WriteTepName(const char* tep_name) {
  index_.tep_name = WriteCString(parcel_, tep_name);
}

void AppInfoHandleWriter::WriteZipMountFile(const char* zip_mount_file) {
  index_.zip_mount_file = WriteCString(parcel_, zip_mount_file);
}

void AppInfoHandleWriter::WriteRootPath(const char* root_path) {
  index_.root_path = WriteCString(parcel_, root_path);
}

void AppInfoHandleWriter::WriteApiVersion(const char* api_version) {
  index_.api_version = WriteCString(parcel_, api_version);
}

void AppInfoHandleWriter::WriteForAllUsers(const char* for_all_users) {
  index_.for_all_users = WriteCString(parcel_, for_all_users);
}

void AppInfoHandleWriter::WriteIsDisabled(const char* is_disabled) {
  index_.is_disabled = WriteCString(parcel_, is_disabled);
}

void AppInfoHandleWriter::WriteSplashScreenDisplay(
    const char* splash_screen_display) {
  index_.splash_screen_display = WriteCString(parcel_, splash_screen_display);
}

void AppInfoHandleWriter::WriteExternalPath(const char* external_path) {
  index_.external_path = WriteCString(parcel_, external_path);
}

void AppInfoHandleWriter::WritePackageSystem(const char* package_system) {
  index_.package_system = WriteCString(parcel_, package_system);
}

void AppInfoHandleWriter::WriteRemovable(const char* removable) {
  index_.removable = WriteCString(parcel_, removable);
}

void AppInfoHandleWriter::WritePackageInstalledTime(
    const char* package_installed_time) {
  index_.package_installed_time = WriteCString(parcel_, package_installed_time);
}

void AppInfoHandleWriter::WriteSupportMode(const char* support_mode) {
  index_.support_mode = WriteCString(parcel_, support_mode);
}

void AppInfoHandleWriter::WriteLocale(const char* locale) {
  index_.locale = WriteCString(parcel_, locale);
}

void AppInfoHandleWriter::WriteLightUserSwitchMode(
    const char* light_user_switch_mode) {
  index_.light_user_switch_mode = WriteCString(parcel_, light_user_switch_mode);
}

void AppInfoHandleWriter::WriteIsPackageDisabled(
    const char* is_package_disabled) {
  index_.is_package_disabled = WriteCString(parcel_, is_package_disabled);
}

void AppInfoHandleWriter::WritePkgMappingData(
    const shared_memory::HandleMappingData* mapping_data) {
  index_.pkg_index = Write(parcel_, mapping_data, sizeof(*mapping_data));
}

ListWriter<LabelWriter>& AppInfoHandleWriter::GetLabelListWriter() {
  return label_writer_;
}

ListWriter<IconWriter>& AppInfoHandleWriter::GetIconListWriter() {
  return icon_writer_;
}

ListWriter<ImageWriter>& AppInfoHandleWriter::GetImageListWriter() {
  return image_writer_;
}

ListWriter<char*>& AppInfoHandleWriter::GetCategoryListWriter() {
  return category_writer_;
}

ListWriter<MetadataWriter>& AppInfoHandleWriter::GetMetadataListWriter() {
  return metadata_writer_;
}

ListWriter<DataControlWriter>& AppInfoHandleWriter::GetDatacontrolListWriter() {
  return datacontrol_writer_;
}

ListWriter<char*>& AppInfoHandleWriter::GetBackgroundCategoryListWriter() {
  return background_category_writer_;
}

ListWriter<AppcontrolWriter>& AppInfoHandleWriter::GetAppcontrolListWriter() {
  return appcontrol_writer_;
}

ListWriter<SplashScreenWriter>&
AppInfoHandleWriter::GetSplashscreensListWriter() {
  return splash_screens_writer_;
}

ListWriter<ResControlWriter>& AppInfoHandleWriter::GetResControlListWriter() {
  return res_control_writer_;
}

AppInfoHandle AppInfoHandleWriter::FromApplicationX(
    application_x* application) {
  AppInfoHandleWriter writer;

  writer.WriteAppId(application->appid);
  writer.WriteExec(application->exec);
  writer.WriteNodisplay(application->nodisplay);
  writer.WriteMultiple(application->multiple);
  writer.WriteTaskManage(application->taskmanage);
  writer.WriteType(application->type);
  writer.WriteCategories(application->categories);
  writer.WriteExtraid(application->extraid);
  writer.WriteHwAcceleration(application->hwacceleration);
  writer.WriteScreenReader(application->screenreader);
  writer.WriteMainApp(application->mainapp);
  writer.WritePackage(application->package);
  writer.WriteRecentimage(application->recentimage);
  writer.WriteLaunchCondition(application->launchcondition);
  writer.WriteIndicatorDisplay(application->indicatordisplay);
  writer.WritePortraitImg(application->portraitimg);
  writer.WriteLandscapeImg(application->landscapeimg);
  writer.WriteEffecImageType(application->effectimage_type);
  writer.WriteGuestModeVisibility(application->guestmode_visibility);
  writer.WriteComponent(application->component);
  writer.WritePermissionType(application->permission_type);
  writer.WriteComponentType(application->component_type);
  writer.WritePreload(application->preload);
  writer.WriteSubmode(application->submode);
  writer.WriteSubmodeMainId(application->submode_mainid);
  writer.WriteProcessPool(application->process_pool);
  writer.WriteInstalledStorage(application->installed_storage);
  writer.WriteAutoRestart(application->autorestart);
  writer.WriteOnboot(application->onboot);
  writer.WriteSupportDisable(application->support_disable);
  writer.WriteUiGadget(application->ui_gadget);
  writer.WriteLaunchMode(application->launch_mode);
  writer.WriteSupportAmbient(application->support_ambient);
  writer.WriteSetupAppId(application->setup_appid);
  writer.WriteAliasAppid(application->alias_appid);
  writer.WriteEffectiveAppId(application->effective_appid);
  writer.WritePackageType(application->package_type);
  writer.WriteTepName(application->tep_name);
  writer.WriteZipMountFile(application->zip_mount_file);
  writer.WriteRootPath(application->root_path);
  writer.WriteApiVersion(application->api_version);
  writer.WriteForAllUsers(application->for_all_users);
  writer.WriteIsDisabled(application->is_disabled);
  writer.WriteSplashScreenDisplay(application->splash_screen_display);
  writer.WriteExternalPath(application->external_path);
  writer.WritePackageSystem(application->package_system);
  writer.WriteRemovable(application->removable);
  writer.WritePackageInstalledTime(application->package_installed_time);
  writer.WriteSupportMode(application->support_mode);
  writer.WriteLocale(application->locale);
  writer.WriteLightUserSwitchMode(application->light_user_switch_mode);

  return writer.ExtractAppInfo();
}

AppInfoHandle AppInfoHandleWriter::ExtractAppInfo() {
  index_.label = label_writer_.Commit();
  index_.icon = icon_writer_.Commit();
  index_.image = image_writer_.Commit();
  index_.category = category_writer_.Commit();
  index_.metadata = metadata_writer_.Commit();
  index_.datacontrol = datacontrol_writer_.Commit();
  index_.background_category = background_category_writer_.Commit();
  index_.appcontrol = appcontrol_writer_.Commit();
  index_.splashscreens = splash_screens_writer_.Commit();
  index_.res_control = res_control_writer_.Commit();

  parcel_.Write(&index_, sizeof(index_));

  size_t size;
  uint8_t* raw = parcel_.Detach(&size);

  return AppInfoHandle(raw, size);
}

}  // namespace pkgmgr_common
