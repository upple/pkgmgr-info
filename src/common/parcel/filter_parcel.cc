/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the License) {
 * }
 *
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
#include "filter_parcel.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

std::unique_ptr<pkgmgrinfo_filter_x> FilterParcel::GetFilter() { return {}; }

bool FilterParcel::SetFilter(std::unique_ptr<pkgmgrinfo_filter_x> filter) {
  return true;
}

std::unique_ptr<AbstractParcel> FilterParcel::Deserialize(
    std::vector<unsigned char> data) {
  return nullptr;
}

const std::vector<unsigned char>& FilterParcel::Serialize() { return data_; }

std::unique_ptr<AbstractParcel> FilterParcel::Factory::CreateParcel() {
  return nullptr;
}

}  // namespace parcel
}  // namespace pkgmgr_common
