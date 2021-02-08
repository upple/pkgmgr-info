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
#include "certinfo_parcel.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

std::unique_ptr<pkgmgr_certinfo_x> CertInfoParcel::GetCertInfo() {
  return nullptr;
}

bool CertInfoParcel::SetCertInfo(std::unique_ptr<pkgmgr_certinfo_x> certinfo) {
  return true;
}

std::unique_ptr<AbstractParcel> CertInfoParcel::Deserialize(
    std::vector<unsigned char> data) {
  return nullptr;
}

const std::vector<unsigned char>& CertInfoParcel::Serialize() { return data_; }

std::unique_ptr<AbstractParcel> CertInfoParcel::Factory::CreateParcel() {
  return nullptr;
}

}  // namespace parcel
}  // namespace pkgmgr_common
