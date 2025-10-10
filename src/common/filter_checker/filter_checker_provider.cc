/*
 * Copyright (c) 2021 - 2022 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "filter_checker_provider.hh"

#include <memory>

#include "filter_checker_list.hh"
#include "pkgmgrinfo_debug.h"

namespace pkgmgr_common {

FilterCheckerProvider::FilterCheckerProvider() {
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_ID] =
      std::make_unique<PkgIdPkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_TYPE] =
      std::make_unique<PkgTypePkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_VERSION] =
      std::make_unique<VersionPkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_INSTALL_LOCATION] =
      std::make_unique<InstallLocationPkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_INSTALLED_STORAGE] =
      std::make_unique<InstalledStorageFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_NAME] =
      std::make_unique<AuthorNamePkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_EMAIL] =
      std::make_unique<AuthorEmailPkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_AUTHOR_HREF] =
      std::make_unique<AuthorHrefPkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_PRIVILEGE] =
      std::make_unique<PrivilegePkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_REMOVABLE] =
      std::make_unique<RemovablePkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_PRELOAD] =
      std::make_unique<PreloadPkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_DISABLE] =
      std::make_unique<DisablePkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_RES_TYPE] =
      std::make_unique<ResTypePkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE] =
      std::make_unique<CheckStoragePkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_SIZE] =
      std::make_unique<PkgSizePkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_READONLY] =
      std::make_unique<ReadOnlyPkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_UPDATE] =
      std::make_unique<UpdatePkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_APPSETTING] =
      std::make_unique<AppSettingPkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_NODISPLAY_SETTING] =
      std::make_unique<NoDisplayPkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_SUPPORT_DISABLE] =
      std::make_unique<SupportDisablePkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_SYSTEM] =
      std::make_unique<SystemPkgFilterChecker>();
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_SUPPORT_LIGHT_USER] =
      std::make_unique<SupportLightUserPkgFilterChecker>();

  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_ID] =
      std::make_unique<AppIdAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_COMPONENT] =
      std::make_unique<ComponentAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_EXEC] =
      std::make_unique<ExecAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_TYPE] =
      std::make_unique<TypeAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_OPERATION] =
      std::make_unique<OperationAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_CATEGORY] =
      std::make_unique<CategoryAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_PACKAGE] =
      std::make_unique<PkgIdAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_INSTALLED_STORAGE] =
      std::make_unique<StorageAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_NODISPLAY] =
      std::make_unique<NoDisplayAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_DISABLE] =
      std::make_unique<AppDisableAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_PKG_DISABLE] =
      std::make_unique<PkgDisableAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_ICON] =
      std::make_unique<IconAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_URI] =
      std::make_unique<URIAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_MIME] =
      std::make_unique<MimeAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_MULTIPLE] =
      std::make_unique<MultipleAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_ONBOOT] =
      std::make_unique<OnBootAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_AUTORESTART] =
      std::make_unique<AutoRestartAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_TASKMANAGE] =
      std::make_unique<TaskManageAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_HWACCELERATION] =
      std::make_unique<HWAccelerationAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_SCREENREADER] =
      std::make_unique<ScreenReaderAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_LAUNCHCONDITION] =
      std::make_unique<LaunchConditionAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_UI_GADGET] =
      std::make_unique<UIGadgetAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_SUPPORT_DISABLE] =
      std::make_unique<SupportDisableAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_SUPPORT_MODE] =
      std::make_unique<SupportModeAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_CHECK_STORAGE] =
      std::make_unique<CheckStorageAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_RES_CONTROL_RES_TYPE] =
      std::make_unique<ResControlResTypeAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_SUPPORT_LIGHT_USER] =
      std::make_unique<SupportLightUserAppFilterChecker>();

  default_pkg_checker = std::make_unique<DefaultPkgFilterChecker>();
  default_app_checker = std::make_unique<DefaultAppFilterChecker>();
}

FilterCheckerProvider& FilterCheckerProvider::GetInst() {
  static FilterCheckerProvider* inst = new FilterCheckerProvider();
  return *inst;
}

IPkgFilterChecker* FilterCheckerProvider::GetPkgFilterChecker(int id) {
  auto it = pkg_checker_map_.find(id);
  if (it == pkg_checker_map_.end()) {
    _LOGE("Invalid filter id %d", id);
    return default_pkg_checker.get();
  }
  return it->second.get();
}

IAppFilterChecker* FilterCheckerProvider::GetAppFilterChecker(int id) {
  auto it = app_checker_map_.find(id);
  if (it == app_checker_map_.end()) {
    _LOGE("Invalid filter id %d", id);
    return default_app_checker.get();
  }
  return it->second.get();
}

}  // namespace pkgmgr_common
