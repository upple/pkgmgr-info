#ifndef COMMON_PKGMGR_INFO_HANDLE_HH_
#define COMMON_PKGMGR_INFO_HANDLE_HH_

#include <memory>
#include <optional>
#include <vector>

#include "pkgmgrinfo_basic.h"

#include <database.hpp>
#include "pkg_write_type.hh"
#include "pkgmgrinfo_debug.h"
#include "shm_config.hh"

namespace pkgmgr_common {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class PkgInfoHandle;
class PkgInfoHandleView;
class AppInfoHandle;
class AppInfoHandleView;

class EXPORT_API SerializedBase {
 public:
  SerializedBase(const uint8_t* data, size_t data_size);
  SerializedBase(const SerializedBase& h) = delete;
  SerializedBase(SerializedBase&& h) noexcept;
  SerializedBase& operator=(SerializedBase&& h) noexcept;

  const char* GetCString(int index) const;
  const void* GetPtr(int index) const;
  bool GetInt(int index, int* result) const;
  bool GetBuf(int index, void* buf, uint32_t size) const;
  void Reset() {
    data_ = nullptr;
    data_size_ = 0;
  }

 protected:
  const uint8_t* GetData() const;
  size_t GetDataSize() const;

  const uint8_t* data_;
  size_t data_size_;
};

template<typename T>
class EXPORT_API Serialized : public SerializedBase {
 public:
  Serialized(const uint8_t* data, size_t data_size, int data_index)
      : SerializedBase(data, data_size),
        index_((const T*)(data + data_index)) {
    if (data_size < sizeof(T)) {
      index_ = nullptr;
      Reset();
    }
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
  const T* index_;
};

template<typename T>
class EXPORT_API Iterable : public SerializedBase {
 public:
  class EXPORT_API Iterator : public SerializedBase {
   public:
    explicit Iterator(const uint8_t* data, size_t data_size, std::vector<int>::const_iterator it) : SerializedBase(data, data_size), it_(std::move(it)) {}

    const T operator*() {
      if constexpr (std::is_same_v<T, const char*>) {
        if (*it_ < 0)
          return nullptr;

        return GetCString(*it_);
      } else {
        return T(data_, data_size_, *it_);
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

  explicit Iterable(const uint8_t* data, size_t data_size, int index);

  Iterator begin() const {
    return Iterator(data_, data_size_, indexs_.begin());
  }

  Iterator end() const {
    return Iterator(data_, data_size_, indexs_.end());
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
  int32_t first_installed_time;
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

class EXPORT_API PkgInfoHandleView : public Serialized<PkgInfoIndex> {
 public:
  using OwnType = PkgInfoHandle;

  PkgInfoHandleView(uint8_t* data, size_t data_size);
  PkgInfoHandleView(const PkgInfoHandleView& h) = delete;
  PkgInfoHandleView(PkgInfoHandleView&& h) noexcept = default;
  PkgInfoHandleView& operator=(PkgInfoHandleView&& h) noexcept;
  bool operator<(const PkgInfoHandleView& h);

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
  const char* GetFirstInstalledTime() const;
  Iterable<const Icon> GetIcon() const;
  Iterable<const Label> GetLabel() const;
  Iterable<const Author> GetAuthor() const;
  Iterable<const Description> GetDescription() const;
  Iterable<const Privilege> GetPrivileges() const;
  Iterable<const AppdefinedPrivilege> GetAppdefinedPrivileges() const;
  Iterable<const AppdefinedPrivilege> GetProvidesAppDefinedPrivileges() const;
  Iterable<const Dependency> GetDependencies() const;
  Iterable<const Plugin> GetPlugin() const;
  Iterable<const ResAllowedPackage> GetResAllowedPackages() const;
  Iterable<const Metadata> GetMetadata() const;
  const uint8_t* GetData() const;
  uint32_t GetDataSize() const;
};

class EXPORT_API PkgInfoHandle : public PkgInfoHandleView {
 public:
   using ViewType = PkgInfoHandleView;

  PkgInfoHandle(uint8_t* data, size_t data_size);
  PkgInfoHandle(const PkgInfoHandle& h) = delete;
  PkgInfoHandle(PkgInfoHandle&& h) noexcept = default;
  PkgInfoHandle& operator=(PkgInfoHandle&& h) noexcept;
  bool operator<(const PkgInfoHandle& h);

  std::optional<PkgInfoHandle> Clone() const;
  static std::optional<PkgInfoHandle> FromView(const PkgInfoHandleView& view);

 private:
  std::unique_ptr<uint8_t, decltype(&free)> ptr_;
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
  int32_t pkg_index;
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

class EXPORT_API AppInfoHandleView : public Serialized<AppInfoIndex> {
  public:
   using OwnType = AppInfoHandle;

   AppInfoHandleView(uint8_t* data, size_t data_size);
   AppInfoHandleView(const AppInfoHandleView& h) = delete;
   AppInfoHandleView(AppInfoHandleView&& h) noexcept = default;
   AppInfoHandleView& operator=(AppInfoHandleView&& h) noexcept;
   bool operator<(const AppInfoHandleView& h);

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
   std::optional<shared_memory::HandleMappingData> GetPkgMappingData() const;
   Iterable<const Label> GetLabel() const;
   Iterable<const Icon> GetIcon() const;
   Iterable<const Image> GetImage() const;
   Iterable<const char*> GetCategory() const;
   Iterable<const Metadata> GetMetadata() const;
   Iterable<const char*> GetBackgroundCategory() const;
   Iterable<const Appcontrol> GetAppcontrol() const;
   Iterable<const SplashScreen> GetSplashscreens() const;
   Iterable<const ResControl> GetResControl() const;

   const uint8_t* GetData() const;
   uint32_t GetDataSize() const;
};

class EXPORT_API AppInfoHandle : public AppInfoHandleView {
 public:
  using ViewType = AppInfoHandleView;

  AppInfoHandle(uint8_t* data, size_t data_size);
  AppInfoHandle(const AppInfoHandle& h) = delete;
  AppInfoHandle(AppInfoHandle&& h) noexcept = default;
  AppInfoHandle& operator=(AppInfoHandle&& h) noexcept;
  bool operator<(const AppInfoHandle& h);

  std::optional<AppInfoHandle> Clone() const;
  static std::optional<AppInfoHandle> FromView(const AppInfoHandleView& view);

 private:
  std::unique_ptr<uint8_t, decltype(&free)> ptr_;
};

}  // namespace pkgmgr_common

#endif  // COMMON_PKGMGR_INFO_HANDLE_HH_
