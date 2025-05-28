#ifndef COMMON_PKGMGR_INFO_HANDLE_HH_
#define COMMON_PKGMGR_INFO_HANDLE_HH_

#include <memory>
#include <optional>
#include <vector>

#include "pkgmgrinfo_basic.h"

#include <database.hpp>
#include <parcel.hh>
#include "pkg_write_type.hh"
#include "pkgmgrinfo_debug.h"

namespace pkgmgr_common {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API SerializedBase {
 public:
  SerializedBase(const tizen_base::Parcel* parcel);
  SerializedBase(const SerializedBase& h) = delete;
  SerializedBase(SerializedBase&& h) noexcept = default;
  SerializedBase& operator=(SerializedBase&& h) noexcept;

  const char* GetCString(int index) const;
  bool GetInt(int index, int* result) const;
  bool GetBuf(int index, void* buf, uint32_t size) const;
  uint8_t* GetRaw() const;
  size_t GetRawSize() const;

 protected:
  const tizen_base::Parcel* parcel_;
};

template<typename T>
class EXPORT_API Serialized : public SerializedBase {
 public:
  Serialized(const tizen_base::Parcel* parcel, int data_index) : SerializedBase(parcel), index_(nullptr) {
    if (size_t(data_index + sizeof(T)) > GetRawSize())
      return;

    if (data_index < 0)
      return;

    index_ = (T*)(GetRaw() + data_index);
  }

  Serialized(const Serialized& h) = delete;
  Serialized(Serialized&& h) noexcept = default;

  Serialized& operator=(Serialized&& h) noexcept {
    if (this != &h) {
      SerializedBase::operator=(std::move(h));
      index_ = h.index_;
      h.index_ = nullptr;
    }
    return *this;
  }

 protected:
  T* index_;
};

template<typename T>
class EXPORT_API Iterable : public SerializedBase {
 public:
  class EXPORT_API Iterator : public SerializedBase {
   public:
    explicit Iterator(const tizen_base::Parcel* parcel, std::vector<int>::const_iterator it) : SerializedBase(parcel), it_(std::move(it)) {}

    T operator*() {
      if constexpr (std::is_same_v<T, const char*>) {
        if (*it_ < 0)
          return nullptr;

        return GetCString(*it_);
      } else {
        return T(parcel_, *it_);
      }
    }

    bool operator!=(const Iterator& rhs) const {
      return it_ != rhs.it_;
    }

    bool operator==(const Iterator& rhs) const {
      return it_ == rhs.it_;
    }

    void operator++() {
      it_++;
    }

   private:
    std::vector<int>::const_iterator it_;
  };

  explicit Iterable(const tizen_base::Parcel* parcel, int index);

  Iterator begin() const {
    return Iterator(SerializedBase::parcel_, indexs_.begin());
  }

  Iterator end() const {
    return Iterator(SerializedBase::parcel_, indexs_.end());
  }

 private:
  std::vector<int> indexs_;
};

class EXPORT_API LabelIndex {
 public:
  int32_t name;
  int32_t text;
  int32_t lang;
};

class EXPORT_API Label : public Serialized<LabelIndex> {
 public:
  using Serialized<LabelIndex>::Serialized;

  const char* Name() const;
  const char* Text() const;
  const char* Lang() const;
};

class EXPORT_API IconIndex {
 public:
  int32_t text;
  int32_t lang;
  int32_t section;
  int32_t size;
  int32_t resolution;
  int32_t dpi;
};

class EXPORT_API Icon : public Serialized<IconIndex> {
 public:
  using Serialized<IconIndex>::Serialized;

  const char* Text() const;
  const char* Lang() const;
  const char* Section() const;
  const char* Size() const;
  const char* Resolution() const;
  const char* Dpi() const;
};

class EXPORT_API ImageIndex {
 public:
  int32_t text;
  int32_t lang;
  int32_t section;
};

class EXPORT_API Image : public Serialized<ImageIndex> {
 public:
  using Serialized<ImageIndex>::Serialized;

  const char* Text() const;
  const char* Lang() const;
  const char* Section() const;
};

class EXPORT_API MetadataIndex {
 public:
  int32_t key;
  int32_t value;
};

class EXPORT_API Metadata : public Serialized<MetadataIndex> {
 public:
  using Serialized<MetadataIndex>::Serialized;

  const char* Key() const;
  const char* Value() const;
};

class EXPORT_API DataControlIndex {
 public:
  int32_t providerid;
  int32_t access;
  int32_t type;
  int32_t trusted;
  int32_t privileges;
};

class EXPORT_API DataControl : public Serialized<DataControlIndex> {
 public:
  using Serialized<DataControlIndex>::Serialized;

  const char* ProviderId() const;
  const char* Access() const;
  const char* Type() const;
  const char* Trusted() const;
  Iterable<const char*> Privileges() const;
};

class EXPORT_API AppcontrolIndex {
 public:
  int32_t operation;
  int32_t uri;
  int32_t mime;
  int32_t visibility;
  int32_t id;
  int32_t privileges;
};

class EXPORT_API Appcontrol : public Serialized<AppcontrolIndex> {
 public:
  using Serialized<AppcontrolIndex>::Serialized;

  const char* Operation() const;
  const char* Uri() const;
  const char* Mime() const;
  const char* Visibility() const;
  const char* Id() const;
  Iterable<const char*> Privileges() const;
};

class EXPORT_API ResControlIndex {
 public:
  int32_t res_type;
  int32_t min_res_version;
  int32_t max_res_version;
  int32_t auto_close;
};

class EXPORT_API ResControl : public Serialized<ResControlIndex> {
 public:
  using Serialized<ResControlIndex>::Serialized;

  const char* ResType() const;
  const char* MinResVersion() const;
  const char* MaxResVersion() const;
  const char* AutoClose() const;
};

class EXPORT_API SplashScreenIndex {
 public:
  int32_t src;
  int32_t type;
  int32_t dpi;
  int32_t orientation;
  int32_t indicatordisplay;
  int32_t operation;
  int32_t color_depth;
};

class EXPORT_API SplashScreen : public Serialized<SplashScreenIndex> {
 public:
  using Serialized<SplashScreenIndex>::Serialized;

  const char* Src() const;
  const char* Type() const;
  const char* Dpi() const;
  const char* Orientation() const;
  const char* Indicatordisplay() const;
  const char* Operation() const;
  const char* ColorDepth() const;
};

class EXPORT_API AuthorIndex {
 public:
  int32_t email;
  int32_t href;
  int32_t text;
  int32_t lang;
};

class EXPORT_API Author : public Serialized<AuthorIndex> {
 public:
  using Serialized<AuthorIndex>::Serialized;

  const char* Email() const;
  const char* Href() const;
  const char* Text() const;
  const char* Lang() const;
};

class EXPORT_API LicenseIndex {
 public:
  int32_t text;
  int32_t lang;
};

class EXPORT_API License : public Serialized<LicenseIndex> {
 public:
  using Serialized<LicenseIndex>::Serialized;

  const char* Text() const;
  const char* Lang() const;
};

class EXPORT_API DescriptionIndex {
 public:
  int32_t name;
  int32_t text;
  int32_t lang;
};

class EXPORT_API Description : public Serialized<DescriptionIndex> {
 public:
  using Serialized<DescriptionIndex>::Serialized;

  const char* Name() const;
  const char* Text() const;
  const char* Lang() const;
};

class EXPORT_API PrivilegeIndex {
 public:
  int32_t type;
  int32_t value;
};

class EXPORT_API Privilege : public Serialized<PrivilegeIndex> {
 public:
  using Serialized<PrivilegeIndex>::Serialized;

  const char* Type() const;
  const char* Value() const;
};

class EXPORT_API AppdefinedPrivilegeIndex {
 public:
  int32_t type;
  int32_t value;
  int32_t license;
};

class EXPORT_API AppdefinedPrivilege : public Serialized<AppdefinedPrivilegeIndex> {
 public:
  using Serialized<AppdefinedPrivilegeIndex>::Serialized;

  const char* Type() const;
  const char* Value() const;
  const char* License() const;
};

class EXPORT_API DependencyIndex {
 public:
  int32_t pkgid;
  int32_t depends_on;
  int32_t type;
  int32_t required_version;
};

class EXPORT_API Dependency : public Serialized<DependencyIndex> {
 public:
  using Serialized<DependencyIndex>::Serialized;

  const char* Pkgid() const;
  const char* DependsOn() const;
  const char* Type() const;
  const char* RequiredVersion() const;
};

class EXPORT_API PluginIndex {
 public:
  int32_t pkgid;
  int32_t appid;
  int32_t plugin_type;
  int32_t plugin_name;
};

class EXPORT_API Plugin : public Serialized<PluginIndex> {
 public:
  using Serialized<PluginIndex>::Serialized;

  const char* Pkgid() const;
  const char* Appid() const;
  const char* PluginType() const;
  const char* PluginName() const;
};

class EXPORT_API ResAllowedPackageIndex {
 public:
  int32_t allowed_package;
  int32_t required_privileges;
};

class EXPORT_API ResAllowedPackage : public Serialized<ResAllowedPackageIndex> {
 public:
  using Serialized<ResAllowedPackageIndex>::Serialized;

  const char* AllowedPackage() const;
  Iterable<const char*> GetRequiredPrivileges() const;
};

class EXPORT_API MedatataIndex {
 public:
  int32_t key;
  int32_t value;
};

class EXPORT_API Medatata : public Serialized<MedatataIndex> {
 public:
  using Serialized<MedatataIndex>::Serialized;

  const char* Key() const;
  const char* Value() const;
};

class EXPORT_API PkgInfoIndex {
 public:
  int32_t for_all_users;
  int32_t package;
  int32_t version;
  int32_t installlocation;
  int32_t ns;
  int32_t removable;
  int32_t preload;
  int32_t readonly;
  int32_t update;
  int32_t appsetting;
  int32_t system;
  int32_t type;
  int32_t package_size;
  int32_t installed_time;
  int32_t installed_storage;
  int32_t storeclient_id;
  int32_t mainapp_id;
  int32_t package_url;
  int32_t root_path;
  int32_t csc_path;
  int32_t nodisplay_setting;
  int32_t support_mode;
  int32_t support_disable;
  int32_t api_version;
  int32_t tep_name;
  int32_t zip_mount_file;
  int32_t backend_installer;
  int32_t external_path;
  int32_t use_system_certs;
  int32_t locale;
  int32_t res_type;
  int32_t res_version;
  int32_t lib;
  int32_t is_disabled;
  int32_t light_user_switch_mode;
  int32_t icon;
  int32_t label;
  int32_t author;
  int32_t description;
  int32_t license;
  int32_t privileges;
  int32_t appdefined_privileges;
  int32_t provides_appdefined_privileges;
  int32_t application;
  int32_t compatibility;
  int32_t deviceprofile;
  int32_t dependencies;
  int32_t plugin;
  int32_t res_allowed_packages;
  int32_t metadata;
};

class EXPORT_API PkgInfoHandle : public Serialized<PkgInfoIndex> {
 public:
  PkgInfoHandle(std::unique_ptr<tizen_base::Parcel> parcel);
  PkgInfoHandle(const PkgInfoHandle& h) = delete;
  PkgInfoHandle(PkgInfoHandle&& h) noexcept = default;
  PkgInfoHandle& operator=(PkgInfoHandle&& h) noexcept;
  bool operator<(const PkgInfoHandle& h);

  const char* GetKey() const;
  const char* GetForAllUsers() const;
  const char* GetPackage() const;
  const char* GetVersion() const;
  const char* GetInstallLocation() const;
  const char* GetNameSpace() const;
  const char* GetRemovable() const;
  const char* GetPreload() const;
  const char* GetReadonly() const;
  const char* GetUpdate() const;
  const char* GetAppSetting() const;
  const char* GetSystem() const;
  const char* GetType() const;
  const char* GetPackageSize() const;
  const char* GetInstalledTime() const;
  const char* GetInstalledStorage() const;
  const char* GetStoreClientId() const;
  const char* GetMainAppId() const;
  const char* GetPackageUrl() const;
  const char* GetRootPath() const;
  const char* GetCscPath() const;
  const char* GetNoDisplaySetting() const;
  const char* GetSupportMode() const;
  const char* GetSupportDisable() const;
  const char* GetApiVersion() const;
  const char* GetTepName() const;
  const char* GetZipMountFile() const;
  const char* GetBackendInstaller() const;
  const char* GetExternalPath() const;
  const char* GetUseSystemCerts() const;
  const char* GetLocale() const;
  const char* GetResType() const;
  const char* GetResVersion() const;
  const char* GetLib() const;
  const char* GetIsDisabled() const;
  const char* GetLightUserSwitchMode() const;
  Iterable<Icon> GetIcon() const;
  Iterable<Label> GetLabel() const;
  Iterable<Author> GetAuthor() const;
  Iterable<Description> GetDescription() const;
  Iterable<Privilege> GetPrivileges() const;
  Iterable<AppdefinedPrivilege> GetAppdefinedPrivileges() const;
  Iterable<AppdefinedPrivilege> GetProvidesAppDefinedPrivileges() const;
  Iterable<Dependency> GetDependencies() const;
  Iterable<Plugin> GetPlugin() const;
  Iterable<ResAllowedPackage> GetResAllowedPackages() const;
  Iterable<Metadata> GetMetadata() const;
  uint8_t* GetData() const;
  uint32_t GetDataSize() const;
  PkgInfoHandle Clone() const;

  std::string ToString() const;
  static std::string ToString(package_x* info);

 private:
  std::unique_ptr<tizen_base::Parcel> base_parcel_;
};

class EXPORT_API AppInfoIndex {
 public:
  int32_t appid;
  int32_t exec;
  int32_t nodisplay;
  int32_t multiple;
  int32_t taskmanage;
  int32_t type;
  int32_t categories;
  int32_t extraid;
  int32_t hwacceleration;
  int32_t screenreader;
  int32_t mainapp;
  int32_t package;
  int32_t recentimage;
  int32_t launchcondition;
  int32_t indicatordisplay;
  int32_t portraitimg;
  int32_t landscapeimg;
  int32_t effectimage_type;
  int32_t guestmode_visibility;
  int32_t component;
  int32_t permission_type;
  int32_t component_type;
  int32_t preload;
  int32_t submode;
  int32_t submode_mainid;
  int32_t process_pool;
  int32_t installed_storage;
  int32_t autorestart;
  int32_t onboot;
  int32_t support_disable;
  int32_t ui_gadget;
  int32_t launch_mode;
  int32_t support_ambient;
  int32_t setup_appid;
  int32_t alias_appid;
  int32_t effective_appid;
  int32_t package_type;
  int32_t tep_name;
  int32_t zip_mount_file;
  int32_t root_path;
  int32_t api_version;
  int32_t for_all_users;
  int32_t is_disabled;
  int32_t splash_screen_display;
  int32_t external_path;
  int32_t package_system;
  int32_t removable;
  int32_t package_installed_time;
  int32_t support_mode;
  int32_t locale;
  int32_t light_user_switch_mode;
  int32_t is_package_disabled;
  int32_t label;
  int32_t icon;
  int32_t image;
  int32_t category;
  int32_t metadata;
  int32_t permission;
  int32_t launchconditions;
  int32_t notification;
  int32_t datashare;
  int32_t datacontrol;
  int32_t background_category;
  int32_t appcontrol;
  int32_t splashscreens;
  int32_t res_control;
  int32_t privileges;
};

class EXPORT_API AppInfoHandle : public Serialized<AppInfoIndex> {
 public:
  AppInfoHandle(std::unique_ptr<tizen_base::Parcel> parcel);
  AppInfoHandle(const AppInfoHandle& h) = delete;
  AppInfoHandle(AppInfoHandle&& h) noexcept = default;
  AppInfoHandle& operator=(AppInfoHandle&& h) noexcept;
  bool operator<(const AppInfoHandle& h);

  const char* GetKey() const;
  const char* GetAppId() const;
  const char* GetExec() const;
  const char* GetNodisplay() const;
  const char* GetMultiple() const;
  const char* GetTaskManage() const;
  const char* GetType() const;
  const char* GetCategories() const;
  const char* GetExtraid() const;
  const char* GetHwAcceleration() const;
  const char* GetScreenReader() const;
  const char* GetMainApp() const;
  const char* GetPackage() const;
  const char* GetRecentimage() const;
  const char* GetLaunchCondition() const;
  const char* GetIndicatorDisplay() const;
  const char* GetPortraitImg() const;
  const char* GetLandscapeImg() const;
  const char* GetEffectImageType() const;
  const char* GetGuestModeVisibility() const;
  const char* GetComponent() const;
  const char* GetPermissionType() const;
  const char* GetComponentType() const;
  const char* GetPreload() const;
  const char* GetSubmode() const;
  const char* GetSubmodeMainId() const;
  const char* GetProcessPool() const;
  const char* GetInstalledStorage() const;
  const char* GetAutoRestart() const;
  const char* GetOnboot() const;
  const char* GetSupportDisable() const;
  const char* GetUiGadget() const;
  const char* GetLaunchMode() const;
  const char* GetSupportAmbient() const;
  const char* GetSetupAppId() const;
  const char* GetAliasAppid() const;
  const char* GetEffectiveAppId() const;
  const char* GetPackageType() const;
  const char* GetTepName() const;
  const char* GetZipMountFile() const;
  const char* GetRootPath() const;
  const char* GetApiVersion() const;
  const char* GetForAllUsers() const;
  const char* GetIsDisabled() const;
  const char* GetSplashScreenDisplay() const;
  const char* GetExternalPath() const;
  const char* GetPackageSystem() const;
  const char* GetRemovable() const;
  const char* GetPackageInstalledTime() const;
  const char* GetSupportMode() const;
  const char* GetLocale() const;
  const char* GetLightUserSwitchMode() const;
  const char* GetIsPackageDisabled() const;
  Iterable<Label> GetLabel() const;
  Iterable<Icon> GetIcon() const;
  Iterable<Image> GetImage() const;
  Iterable<const char*> GetCategory() const;
  Iterable<Metadata> GetMetadata() const;
  Iterable<const char*> GetBackgroundCategory() const;
  Iterable<Appcontrol> GetAppcontrol() const;
  Iterable<SplashScreen> GetSplashscreens() const;
  Iterable<ResControl> GetResControl() const;

  uint8_t* GetData() const;
  uint32_t GetDataSize() const;
  AppInfoHandle Clone() const;

  std::string ToString() const;
  static std::string ToString(application_x* info);

 private:
  std::unique_ptr<tizen_base::Parcel> base_parcel_;
};

}  // namespace pkgmgr_common

#endif  // COMMON_PKGMGR_INFO_HANDLE_HH_
