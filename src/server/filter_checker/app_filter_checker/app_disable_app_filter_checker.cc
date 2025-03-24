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

#include "app_disable_app_filter_checker.hh"

#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"

#include "utils/logging.hh"

namespace pkgmgr_server {
namespace database {

bool AppDisableAppFilterChecker::CheckFilter(pkgmgrinfo_node_x* node,
    application_x* app_info, package_x* pkg_info) {
  if (node->value == nullptr || app_info->is_disabled == nullptr)
    return false;

  if (strcasecmp(node->value, app_info->is_disabled) != 0) {
    if (strcasecmp(app_info->is_disabled, "true") == 0)
      LOG(WARNING) << "The application [" << app_info->appid << "] is disabled";
    return false;
  }

  return true;
}

}  // namespace database
}  // namespace pkgmgr_server
