#ifndef COMMON_PKGMGR_INFO_HANDLE_WRITER_HH_
#define COMMON_PKGMGR_INFO_HANDLE_WRITER_HH_

#include <database.hpp>
#include <optional>
#include <parcel.hh>
#include <vector>

#include "abstract_parcelable.hh"
#include "pkgmgr_info_handle.hh"
#include "pkgmgrinfo_basic.h"
#include "shm_config.hh"

namespace pkgmgr_common {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

template <typename T>
class ListWriter {
 public:
  ListWriter(tizen_base::Parcel& parcel) : parcel_(parcel) {}
  ListWriter(const ListWriter&) = delete;
  ListWriter& operator=(const ListWriter&) = delete;
  ListWriter(ListWriter&&) noexcept = default;
  ListWriter& operator=(ListWriter&&) noexcept = default;

  T& AddItem() {
    items_.emplace_back(parcel_);
    return items_.back();
  }

  int Commit() {
    if (items_.size() == 0) return -1;

    std::vector<int> indexs;
    for (auto& item : items_) indexs.emplace_back(item.Commit());

    int result_index = parcel_.GetDataSize();
    parcel_.WriteInt32(items_.size());
    for (int index : indexs) parcel_.WriteInt32(index);

    return result_index;
  }

 private:
  tizen_base::Parcel& parcel_;
  std::vector<T> items_;
};

template <>
class ListWriter<char*> {
 public:
  ListWriter(tizen_base::Parcel& parcel) : parcel_(parcel) {}
  ListWriter(const ListWriter&) = delete;
  ListWriter& operator=(const ListWriter&) = delete;
  ListWriter(ListWriter&&) noexcept = default;
  ListWriter& operator=(ListWriter&&) noexcept = default;

  ListWriter<char*>& Write(const char* ptr) {
    int index = parcel_.GetDataSize();
    parcel_.Write(ptr, strlen(ptr) + 1);
    indexs_.emplace_back(index);

    return *this;
  }

  int Commit() {
    int index = parcel_.GetDataSize();
    parcel_.WriteInt32(indexs_.size());
    for (int index : indexs_) parcel_.WriteInt32(index);

    return index;
  }

 private:
  tizen_base::Parcel& parcel_;
  std::vector<int> indexs_;
};

class EXPORT_API IconWriter {
 public:
  IconWriter(tizen_base::Parcel& parcel);
  IconWriter(const IconWriter&) = delete;
  IconWriter& operator=(const IconWriter&) = delete;
  IconWriter(IconWriter&&) noexcept = default;
  IconWriter& operator=(IconWriter&&) noexcept = default;

  IconWriter& WriteText(const char* text);
  IconWriter& WriteLang(const char* lang);
  IconWriter& WriteSection(const char* section);
  IconWriter& WriteSize(const char* size);
  IconWriter& WriteResolution(const char* resolution);
  IconWriter& WriteDpi(const char* dpi);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  IconIndex index_;
};

class EXPORT_API LabelWriter {
 public:
  LabelWriter(tizen_base::Parcel& parcel);
  LabelWriter(const LabelWriter&) = delete;
  LabelWriter& operator=(const LabelWriter&) = delete;
  LabelWriter(LabelWriter&&) noexcept = default;
  LabelWriter& operator=(LabelWriter&&) noexcept = default;

  LabelWriter& WriteName(const char* name);
  LabelWriter& WriteText(const char* text);
  LabelWriter& WriteLang(const char* lang);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  LabelIndex index_;
};

class EXPORT_API AuthorWriter {
 public:
  AuthorWriter(tizen_base::Parcel& parcel);
  AuthorWriter(const AuthorWriter&) = delete;
  AuthorWriter& operator=(const AuthorWriter&) = delete;
  AuthorWriter(AuthorWriter&&) noexcept = default;
  AuthorWriter& operator=(AuthorWriter&&) noexcept = default;

  AuthorWriter& WriteEmail(const char* email);
  AuthorWriter& WriteHref(const char* href);
  AuthorWriter& WriteText(const char* text);
  AuthorWriter& WriteLang(const char* lang);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  AuthorIndex index_;
};

class EXPORT_API LicenseWriter {
 public:
  LicenseWriter(tizen_base::Parcel& parcel);
  LicenseWriter(const LicenseWriter&) = delete;
  LicenseWriter& operator=(const LicenseWriter&) = delete;
  LicenseWriter(LicenseWriter&&) noexcept = default;
  LicenseWriter& operator=(LicenseWriter&&) noexcept = default;

  LicenseWriter& WriteText(const char* text);
  LicenseWriter& WriteLang(const char* lang);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  LicenseIndex index_;
};

class EXPORT_API DescriptionWriter {
 public:
  DescriptionWriter(tizen_base::Parcel& parcel);
  DescriptionWriter(const DescriptionWriter&) = delete;
  DescriptionWriter& operator=(const DescriptionWriter&) = delete;
  DescriptionWriter(DescriptionWriter&&) noexcept = default;
  DescriptionWriter& operator=(DescriptionWriter&&) noexcept = default;

  DescriptionWriter& WriteName(const char* name);
  DescriptionWriter& WriteText(const char* text);
  DescriptionWriter& WriteLang(const char* lang);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  DescriptionIndex index_;
};

class EXPORT_API PrivilegeWriter {
 public:
  PrivilegeWriter(tizen_base::Parcel& parcel);
  PrivilegeWriter(const PrivilegeWriter&) = delete;
  PrivilegeWriter& operator=(const PrivilegeWriter&) = delete;
  PrivilegeWriter(PrivilegeWriter&&) noexcept = default;
  PrivilegeWriter& operator=(PrivilegeWriter&&) noexcept = default;

  PrivilegeWriter& WriteType(const char* type);
  PrivilegeWriter& WriteValue(const char* value);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  PrivilegeIndex index_;
};

class EXPORT_API AppdefinedPrivilegeWriter {
 public:
  AppdefinedPrivilegeWriter(tizen_base::Parcel& parcel);
  AppdefinedPrivilegeWriter(const AppdefinedPrivilegeWriter&) = delete;
  AppdefinedPrivilegeWriter& operator=(const AppdefinedPrivilegeWriter&) =
      delete;
  AppdefinedPrivilegeWriter(AppdefinedPrivilegeWriter&&) noexcept = default;
  AppdefinedPrivilegeWriter& operator=(AppdefinedPrivilegeWriter&&) noexcept =
      default;

  AppdefinedPrivilegeWriter& WriteType(const char* type);
  AppdefinedPrivilegeWriter& WriteValue(const char* value);
  AppdefinedPrivilegeWriter& WriteLicense(const char* license);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  AppdefinedPrivilegeIndex index_;
};

class EXPORT_API DependencyWriter {
 public:
  DependencyWriter(tizen_base::Parcel& parcel);
  DependencyWriter(const DependencyWriter&) = delete;
  DependencyWriter& operator=(const DependencyWriter&) = delete;
  DependencyWriter(DependencyWriter&&) noexcept = default;
  DependencyWriter& operator=(DependencyWriter&&) noexcept = default;

  DependencyWriter& WritePkgid(const char* pkgid);
  DependencyWriter& WriteDependsOn(const char* depends_on);
  DependencyWriter& WriteType(const char* type);
  DependencyWriter& WriteRequiredVersion(const char* required_version);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  DependencyIndex index_;
};

class EXPORT_API PluginWriter {
 public:
  PluginWriter(tizen_base::Parcel& parcel);
  PluginWriter(const PluginWriter&) = delete;
  PluginWriter& operator=(const PluginWriter&) = delete;
  PluginWriter(PluginWriter&&) noexcept = default;
  PluginWriter& operator=(PluginWriter&&) noexcept = default;

  PluginWriter& WritePkgid(const char* pkgid);
  PluginWriter& WriteAppid(const char* appid);
  PluginWriter& WritePluginType(const char* plugin_type);
  PluginWriter& WritePluginName(const char* plugin_name);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  PluginIndex index_;
};

class EXPORT_API ResAllowedPackageWriter {
 public:
  ResAllowedPackageWriter(tizen_base::Parcel& parcel);
  ResAllowedPackageWriter(const ResAllowedPackageWriter&) = delete;
  ResAllowedPackageWriter& operator=(const ResAllowedPackageWriter&) = delete;
  ResAllowedPackageWriter(ResAllowedPackageWriter&&) noexcept = default;
  ResAllowedPackageWriter& operator=(ResAllowedPackageWriter&&) noexcept =
      default;

  ResAllowedPackageWriter& WriteAllowedPackage(const char* allowed_package);
  ListWriter<char*>& GetRequiredPrivilegeWriter();

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  ResAllowedPackageIndex index_;

  ListWriter<char*> required_privilege_list_writer_;
};

class EXPORT_API MetadataWriter {
 public:
  MetadataWriter(tizen_base::Parcel& parcel);
  MetadataWriter(const MetadataWriter&) = delete;
  MetadataWriter& operator=(const MetadataWriter&) = delete;
  MetadataWriter(MetadataWriter&&) noexcept = default;
  MetadataWriter& operator=(MetadataWriter&&) noexcept = default;

  MetadataWriter& WriteKey(const char* key);
  MetadataWriter& WriteValue(const char* value);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  MetadataIndex index_;
};

class EXPORT_API ImageWriter {
 public:
  ImageWriter(tizen_base::Parcel& parcel);
  ImageWriter(const ImageWriter&) = delete;
  ImageWriter& operator=(const ImageWriter&) = delete;
  ImageWriter(ImageWriter&&) noexcept = default;
  ImageWriter& operator=(ImageWriter&&) noexcept = default;

  ImageWriter& WriteText(const char* text);
  ImageWriter& WriteLang(const char* lang);
  ImageWriter& WriteSection(const char* section);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  ImageIndex index_;
};

class EXPORT_API DataControlWriter {
 public:
  DataControlWriter(tizen_base::Parcel& parcel);
  DataControlWriter(const DataControlWriter&) = delete;
  DataControlWriter& operator=(const DataControlWriter&) = delete;
  DataControlWriter(DataControlWriter&&) noexcept = default;
  DataControlWriter& operator=(DataControlWriter&&) noexcept = default;

  DataControlWriter& WriteProviderId(const char* providerid);
  DataControlWriter& WriteAccess(const char* access);
  DataControlWriter& WriteType(const char* type);
  DataControlWriter& WriteTrusted(const char* trusted);
  ListWriter<char*>& GetPrivilegeListWriter();

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  ListWriter<char*> privilege_list_writer_;
  DataControlIndex index_;
};

class EXPORT_API AppcontrolWriter {
 public:
  AppcontrolWriter(tizen_base::Parcel& parcel);
  AppcontrolWriter(const AppcontrolWriter&) = delete;
  AppcontrolWriter& operator=(const AppcontrolWriter&) = delete;
  AppcontrolWriter(AppcontrolWriter&&) noexcept = default;
  AppcontrolWriter& operator=(AppcontrolWriter&&) noexcept = default;

  AppcontrolWriter& WriteOperation(const char* operation);
  AppcontrolWriter& WriteUri(const char* uri);
  AppcontrolWriter& WriteMime(const char* mime);
  AppcontrolWriter& WriteVisibility(const char* visibility);
  AppcontrolWriter& WriteId(const char* id);
  ListWriter<char*>& GetPrivilegeListWriter();

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  ListWriter<char*> privilege_list_writer_;
  AppcontrolIndex index_;
};

class EXPORT_API SplashScreenWriter {
 public:
  SplashScreenWriter(tizen_base::Parcel& parcel);
  SplashScreenWriter(const SplashScreenWriter&) = delete;
  SplashScreenWriter& operator=(const SplashScreenWriter&) = delete;
  SplashScreenWriter(SplashScreenWriter&&) noexcept = default;
  SplashScreenWriter& operator=(SplashScreenWriter&&) noexcept = default;

  SplashScreenWriter& WriteSrc(const char* src);
  SplashScreenWriter& WriteType(const char* type);
  SplashScreenWriter& WriteDpi(const char* dpi);
  SplashScreenWriter& WriteOrientation(const char* orientation);
  SplashScreenWriter& WriteIndicatordisplay(const char* indicatordisplay);
  SplashScreenWriter& WriteOperation(const char* operation);
  SplashScreenWriter& WriteColorDepth(const char* color_depth);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  SplashScreenIndex index_;
};

class EXPORT_API ResControlWriter {
 public:
  ResControlWriter(tizen_base::Parcel& parcel);
  ResControlWriter(const ResControlWriter&) = delete;
  ResControlWriter& operator=(const ResControlWriter&) = delete;
  ResControlWriter(ResControlWriter&&) noexcept = default;
  ResControlWriter& operator=(ResControlWriter&&) noexcept = default;

  ResControlWriter& WriteResType(const char* res_type);
  ResControlWriter& WriteMinResVersion(const char* min_res_version);
  ResControlWriter& WriteMaxResVersion(const char* max_res_version);
  ResControlWriter& WriteAutoClose(const char* auto_close);

  int Commit();

 private:
  tizen_base::Parcel& parcel_;
  ResControlIndex index_;
};

class EXPORT_API PkgInfoHandleWriter {
 public:
  PkgInfoHandleWriter();
  void WriteForAllUsers(const char* for_all_users);
  void WritePackage(const char* package);
  void WriteVersion(const char* version);
  void WriteInstallLocation(const char* installlocation);
  void WriteNameSpace(const char* ns);
  void WriteRemovable(const char* removable);
  void WritePreload(const char* preload);
  void WriteReadonly(const char* readonly);
  void WriteUpdate(const char* update);
  void WriteAppSetting(const char* appsetting);
  void WriteSystem(const char* system);
  void WriteType(const char* type);
  void WritePackageSize(const char* package_size);
  void WriteInstalledTime(const char* installed_time);
  void WriteInstalledStorage(const char* installed_storage);
  void WriteStoreClientId(const char* storeclient_id);
  void WriteMainAppId(const char* mainapp_id);
  void WritePackageUrl(const char* package_url);
  void WriteRootPath(const char* root_path);
  void WriteCscPath(const char* csc_path);
  void WriteNoDisplaySetting(const char* nodisplay_setting);
  void WriteSupportMode(const char* support_mode);
  void WriteSupportDisable(const char* support_disable);
  void WriteApiVersion(const char* api_version);
  void WriteTepName(const char* tep_name);
  void WriteZipMountFile(const char* zip_mount_file);
  void WriteBackendInstaller(const char* backend_installer);
  void WriteExternalPath(const char* external_path);
  void WriteUseSystemCerts(const char* use_system_certs);
  void WriteLocale(const char* locale);
  void WriteResType(const char* res_type);
  void WriteResVersion(const char* res_version);
  void WriteLib(const char* lib);
  void WriteIsDisabled(const char* is_disabled);
  void WriteLightUserSwitchMode(const char* light_user_switch_mode);
  void WriteFirstInstalledTime(const char* first_installed_time);
  ListWriter<IconWriter>& GetIconListWriter();
  ListWriter<LabelWriter>& GetLabelListWriter();
  ListWriter<AuthorWriter>& GetAuthorListWriter();
  ListWriter<DescriptionWriter>& GetDescriptionListWriter();
  ListWriter<PrivilegeWriter>& GetPrivilegesListWriter();
  ListWriter<AppdefinedPrivilegeWriter>& GetAppdefinedPrivilegesListWriter();
  ListWriter<AppdefinedPrivilegeWriter>&
  GetProvidesAppDefinedPrivilegesListWriter();
  ListWriter<DependencyWriter>& GetDependenciesListWriter();
  ListWriter<PluginWriter>& GetPluginListWriter();
  ListWriter<ResAllowedPackageWriter>& GetResAllowedPackagesListWriter();
  ListWriter<MetadataWriter>& GetMetadataListWriter();
  ListWriter<char*>& GetDeviceprofileListWriter();

  static PkgInfoHandle FromPackageX(package_x* pkg);
  PkgInfoHandle ExtractPkgInfo();

 private:
  tizen_base::Parcel parcel_;
  PkgInfoIndex index_;

  ListWriter<IconWriter> icon_list_writer_;
  ListWriter<LabelWriter> label_list_writer_;
  ListWriter<AuthorWriter> author_list_writer_;
  ListWriter<DescriptionWriter> description_list_writer_;
  ListWriter<PrivilegeWriter> privileges_list_writer_;
  ListWriter<AppdefinedPrivilegeWriter> appdefined_privileges_list_writer_;
  ListWriter<AppdefinedPrivilegeWriter>
      provides_appdefined_privileges_list_writer_;
  ListWriter<DependencyWriter> dependencies_list_writer_;
  ListWriter<PluginWriter> plugin_list_writer_;
  ListWriter<ResAllowedPackageWriter> res_allowed_packages_list_writer_;
  ListWriter<MetadataWriter> metadata_list_writer_;
  ListWriter<char*> deviceprofile_list_writer_;
};

class EXPORT_API AppInfoHandleWriter {
 public:
  AppInfoHandleWriter();
  void WriteAppId(const char* appid);
  void WriteExec(const char* exec);
  void WriteNodisplay(const char* nodisplay);
  void WriteMultiple(const char* multiple);
  void WriteTaskManage(const char* taskmanage);
  void WriteType(const char* type);
  void WriteCategories(const char* categories);
  void WriteExtraid(const char* extraid);
  void WriteHwAcceleration(const char* hwacceleration);
  void WriteScreenReader(const char* screenreader);
  void WriteMainApp(const char* mainapp);
  void WritePackage(const char* package);
  void WriteRecentimage(const char* recentimage);
  void WriteLaunchCondition(const char* launchcondition);
  void WriteIndicatorDisplay(const char* indicatordisplay);
  void WritePortraitImg(const char* portraitimg);
  void WriteLandscapeImg(const char* landscapeimg);
  void WriteEffecImageType(const char* effectimage_type);
  void WriteGuestModeVisibility(const char* guestmode_visibility);
  void WriteComponent(const char* component);
  void WritePermissionType(const char* permission_type);
  void WriteComponentType(const char* component_type);
  void WritePreload(const char* preload);
  void WriteSubmode(const char* submode);
  void WriteSubmodeMainId(const char* submode_mainid);
  void WriteProcessPool(const char* process_pool);
  void WriteInstalledStorage(const char* installed_storage);
  void WriteAutoRestart(const char* autorestart);
  void WriteOnboot(const char* onboot);
  void WriteSupportDisable(const char* support_disable);
  void WriteUiGadget(const char* ui_gadget);
  void WriteLaunchMode(const char* launch_mode);
  void WriteSupportAmbient(const char* support_ambient);
  void WriteSetupAppId(const char* setup_appid);
  void WriteAliasAppid(const char* alias_appid);
  void WriteEffectiveAppId(const char* effective_appid);
  void WritePackageType(const char* package_type);
  void WriteTepName(const char* tep_name);
  void WriteZipMountFile(const char* zip_mount_file);
  void WriteRootPath(const char* root_path);
  void WriteApiVersion(const char* api_version);
  void WriteForAllUsers(const char* for_all_users);
  void WriteIsDisabled(const char* is_disabled);
  void WriteSplashScreenDisplay(const char* splash_screen_display);
  void WriteExternalPath(const char* external_path);
  void WritePackageSystem(const char* package_system);
  void WriteRemovable(const char* removable);
  void WritePackageInstalledTime(const char* package_installed_time);
  void WriteSupportMode(const char* support_mode);
  void WriteLocale(const char* locale);
  void WriteLightUserSwitchMode(const char* light_user_switch_mode);
  void WriteIsPackageDisabled(const char* is_package_disabled);
  void WritePkgMappingData(
      const shared_memory::HandleMappingData* mapping_data);
  ListWriter<LabelWriter>& GetLabelListWriter();
  ListWriter<IconWriter>& GetIconListWriter();
  ListWriter<ImageWriter>& GetImageListWriter();
  ListWriter<char*>& GetCategoryListWriter();
  ListWriter<MetadataWriter>& GetMetadataListWriter();
  ListWriter<DataControlWriter>& GetDatacontrolListWriter();
  ListWriter<char*>& GetBackgroundCategoryListWriter();
  ListWriter<AppcontrolWriter>& GetAppcontrolListWriter();
  ListWriter<SplashScreenWriter>& GetSplashscreensListWriter();
  ListWriter<ResControlWriter>& GetResControlListWriter();

  static AppInfoHandle FromApplicationX(application_x* application);
  AppInfoHandle ExtractAppInfo();
  AppInfoHandle GetAppInfo();

 private:
  tizen_base::Parcel parcel_;
  AppInfoIndex index_;

  ListWriter<LabelWriter> label_writer_;
  ListWriter<IconWriter> icon_writer_;
  ListWriter<ImageWriter> image_writer_;
  ListWriter<char*> category_writer_;
  ListWriter<MetadataWriter> metadata_writer_;
  ListWriter<DataControlWriter> datacontrol_writer_;
  ListWriter<char*> background_category_writer_;
  ListWriter<AppcontrolWriter> appcontrol_writer_;
  ListWriter<SplashScreenWriter> splash_screens_writer_;
  ListWriter<ResControlWriter> res_control_writer_;
};

}  // namespace pkgmgr_common

#endif  // COMMON_PKGMGR_INFO_HANDLE_WRITER_HH_
