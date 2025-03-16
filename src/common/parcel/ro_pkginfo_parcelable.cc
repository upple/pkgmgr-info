/*
 * Copyright (c) 2024 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "ro_pkginfo_parcelable.hh"

#include <vector>

#include "pkgmgr_info_handle_writer.hh"

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

ROPkgInfoParcelable::ROPkgInfoParcelable()
    : AbstractParcelable(0, ParcelableType::ROPkgInfo) {}

ROPkgInfoParcelable::ROPkgInfoParcelable(
    int ret, std::vector<PkgInfoHandle> pkg_list)
    : AbstractParcelable(0, ParcelableType::ROPkgInfo, ret),
    pkg_list_(std::move(pkg_list)) {}

const std::vector<PkgInfoHandle>& ROPkgInfoParcelable::GetPkgInfo() {
  return pkg_list_;
}

std::vector<PkgInfoHandle> ROPkgInfoParcelable::ExtractPkgInfo() {
  return std::move(pkg_list_);
}

void ROPkgInfoParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);

  WriteInt(parcel, pkg_list_.size());

  for (const auto& pkg : pkg_list_)
    WriteBuffer(parcel, pkg.GetData(), pkg.GetDataSize());
}

void ROPkgInfoParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  int len = 0;

  AbstractParcelable::ReadFromParcel(parcel);

  ReadInt(parcel, &len);

  for (int i = 0; i < len ; ++i) {
    uint32_t size;
    void* buf;
    if (!ReadBuffer(parcel, &buf, &size))
      continue;

    pkg_list_.emplace_back(std::make_unique<tizen_base::Parcel>(reinterpret_cast<uint8_t*>(buf), size, false));
  }
}

}  // namespace parcel
}  // namespace pkgmgr_common
