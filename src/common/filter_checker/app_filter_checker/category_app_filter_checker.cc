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

#include "category_app_filter_checker.hh"

#include <glib.h>

#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {

bool CategoryAppFilterChecker::CheckFilter(const char* value,
                                           const AppInfoHandleView* app_info) {
  for (const char* category : app_info->GetCategory()) {
    if (value != nullptr && category != nullptr && strcmp(value, category) == 0)
      return true;
  }

  return false;
}

}  // namespace pkgmgr_common
