/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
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

namespace pkgmgr_server {
namespace database {

FilterCheckerProvider::FilterCheckerProvider() {
  pkg_checker_map_[E_PMINFO_PKGINFO_PROP_PACKAGE_ID] =
      std::make_unique<PkgIdPkgFilterChecker>();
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
  app_checker_map_[E_PMINFO_APPINFO_PROP_PRIVILEGE] =
      std::make_unique<PrivilegeAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_NODISPLAY] =
      std::make_unique<NoDisplayAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_APP_DISABLE] =
      std::make_unique<AppDisableAppFilterChecker>();
  app_checker_map_[E_PMINFO_APPINFO_PROP_PKG_DISABLE] =
      std::make_unique<PkgDisableAppFilterChecker>();

  default_pkg_checker = std::make_unique<DefaultPkgFilterChecker>();
  default_app_checker = std::make_unique<DefaultAppFilterChecker>();
}

FilterCheckerProvider& FilterCheckerProvider::GetInst() {
  static FilterCheckerProvider inst;
  return inst;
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

}  // namespace database
}  // namespace pkgmgr_server
