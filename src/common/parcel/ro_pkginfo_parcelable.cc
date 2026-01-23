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

ROPkgInfoParcelable::ROPkgInfoParcelable(int ret,
                                         PkgInfoHandleContainer pkg_container)
    : AbstractParcelable(0, ParcelableType::ROPkgInfo, ret),
      pkg_container_(std::move(pkg_container)) {}

const std::vector<PkgInfoHandleView>& ROPkgInfoParcelable::GetPkgInfo() const {
  return pkg_container_.GetHandles();
}

PkgInfoHandleContainer ROPkgInfoParcelable::ExtractPkgContainer() {
  return std::move(pkg_container_);
}

void ROPkgInfoParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);

  const auto& pkg_list = pkg_container_.GetHandles();

  WriteInt(parcel, pkg_list.size());

  for (const auto& pkg : pkg_list)
    WriteBuffer(parcel, pkg.GetData(), pkg.GetDataSize());
}

void ROPkgInfoParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  int len = 0;

  AbstractParcelable::ReadFromParcel(parcel);

  ReadInt(parcel, &len);

  for (int i = 0; i < len; ++i) {
    uint32_t size;
    void* buf;
    if (!ReadBuffer(parcel, &buf, &size)) continue;
    pkg_container_.AddHandle(PkgInfoHandle(static_cast<uint8_t*>(buf), size));
  }
}

}  // namespace parcel
}  // namespace pkgmgr_common
