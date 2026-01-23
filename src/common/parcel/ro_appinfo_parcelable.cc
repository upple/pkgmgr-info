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

#include "ro_appinfo_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

ROAppInfoParcelable::ROAppInfoParcelable()
    : AbstractParcelable(0, ParcelableType::ROAppInfo) {}

ROAppInfoParcelable::ROAppInfoParcelable(int ret,
                                         AppInfoHandleContainer app_container)
    : AbstractParcelable(0, ParcelableType::ROAppInfo, ret),
      app_container_(std::move(app_container)) {}

const std::vector<AppInfoHandleView>& ROAppInfoParcelable::GetAppInfo() const {
  return app_container_.GetHandles();
}

AppInfoHandleContainer ROAppInfoParcelable::ExtractAppContainer() {
  return std::move(app_container_);
}

void ROAppInfoParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);

  const auto& app_list = app_container_.GetHandles();

  WriteInt(parcel, app_list.size());

  for (const auto& app : app_list)
    WriteBuffer(parcel, app.GetData(), app.GetDataSize());
}

void ROAppInfoParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  int len = 0;

  AbstractParcelable::ReadFromParcel(parcel);

  ReadInt(parcel, &len);

  for (int i = 0; i < len; ++i) {
    uint32_t size;
    void* buf;
    if (!ReadBuffer(parcel, &buf, &size)) continue;

    app_container_.AddHandle(AppInfoHandle(static_cast<uint8_t*>(buf), size));
  }
}

}  // namespace parcel
}  // namespace pkgmgr_common
