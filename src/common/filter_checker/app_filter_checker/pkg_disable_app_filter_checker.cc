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

#include "pkg_disable_app_filter_checker.hh"

#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"
#include "utils/logging.hh"

namespace pkgmgr_common {

bool PkgDisableAppFilterChecker::CheckFilter(
    const char* value, const AppInfoHandleView* app_info) {
  if (value == nullptr || !app_info ||
      app_info->GetIsPackageDisabled() == nullptr)
    return false;

  if (strcasecmp(value, app_info->GetIsPackageDisabled()) != 0) {
    if (strcasecmp(app_info->GetIsPackageDisabled(), "true") == 0)
      LOG(WARNING) << "The pacakge [" << app_info->GetPackage()
                   << "] to which the application [" << app_info->GetAppId()
                   << "] belongs is disabled";
    return false;
  }

  return true;
}

}  // namespace pkgmgr_common
