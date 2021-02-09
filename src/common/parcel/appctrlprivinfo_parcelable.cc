/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the License);
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "appctrlprivinfo_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

bool AppCtrlPrivInfoParcelable::SetAppCtrlPrivQuery(std::string app_id) {
  return true;
}

std::string AppCtrlPrivInfoParcelable::GetQueryAppID() { return {}; }

bool AppCtrlPrivInfoParcelable::SetResult(std::string app_control,
                                      std::string privilege) {
  return true;
}

std::vector<std::string> AppCtrlPrivInfoParcelable::GetResultAppControl() {
  return {};
}

std::unique_ptr<AbstractParcelable> AppCtrlPrivInfoParcelable::Deserialize(
    std::vector<unsigned char> data) {
  return nullptr;
}

std::unique_ptr<AbstractParcelable> AppCtrlPrivInfoParcelable::Factory::CreateParcel() {
  return nullptr;
}

}  // namespace parcel
}  // namespace pkgmgr_common
