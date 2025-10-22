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

#include "privilege_pkg_filter_checker.hh"

#include <glib.h>

namespace pkgmgr_common {

bool PrivilegePkgFilterChecker::CheckFilter(const char* value,
                                            const PkgInfoHandleView* info) {
  for (auto priv : info->GetPrivileges())
    if (priv.Value() != nullptr && strcmp(priv.Value(), value) == 0)
      return true;

  return false;
}

}  // namespace pkgmgr_common
