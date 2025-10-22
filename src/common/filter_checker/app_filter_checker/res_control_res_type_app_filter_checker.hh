/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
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

#ifndef RES_CONTROL_RES_TYPE_APP_FILTER_CHECKER_HH_
#define RES_CONTROL_RES_TYPE_APP_FILTER_CHECKER_HH_

#include "app_filter_checker_base.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {

class ResControlResTypeAppFilterChecker : public IAppFilterChecker {
 public:
  ResControlResTypeAppFilterChecker() = default;
  ~ResControlResTypeAppFilterChecker() = default;
  bool CheckFilter(const char* value,
                   const AppInfoHandleView* app_info) override;
};

}  // namespace pkgmgr_common

#endif  // RES_CONTROL_RES_TYPE_APP_FILTER_CHECKER_HH_
