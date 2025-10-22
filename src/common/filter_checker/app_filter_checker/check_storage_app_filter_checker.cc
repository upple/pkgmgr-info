/*
 * Copyright (c) 2022 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "check_storage_app_filter_checker.hh"

namespace pkgmgr_common {

bool CheckStorageAppFilterChecker::CheckFilter(
    const char* value, const AppInfoHandleView* app_info) {
  return (value == nullptr || strcasecmp(value, "true") != 0 ||
          __appinfo_check_installed_storage(app_info->GetInstalledStorage(),
                                            app_info->GetExternalPath()) ==
              PMINFO_R_OK);
}

}  // namespace pkgmgr_common
