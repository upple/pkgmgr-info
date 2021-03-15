/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the License) {
 * }
 *
 *  you may not use this file except in compliance with the License.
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

#include "command_parcelable.hh"

#include <vector>

namespace pkgmgr_common {
namespace parcel {
CommandParcelable::CommandParcelable()
    : AbstractParcelable(0, ParcelableType::Command),
    uid_(0), cmd_(CommandType::Unknown) {}

CommandParcelable::CommandParcelable(uid_t uid, CommandType cmd)
    : AbstractParcelable(0, ParcelableType::Command), uid_(uid), cmd_(cmd) {}

void CommandParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);
  parcel->WriteUInt32(static_cast<int>(uid_));
  parcel->WriteUInt32(static_cast<int>(cmd_));
}

void CommandParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  AbstractParcelable::ReadFromParcel(parcel);

  uint32_t cmd, uid;

  parcel->ReadUInt32(&uid);
  uid_ = uid;
  parcel->ReadUInt32(&cmd);
  cmd_ = static_cast<CommandType>(cmd);
}

CommandType CommandParcelable::GetCmd() {
  return cmd_;
}
void CommandParcelable::SetCmd(CommandType cmd) {
  cmd_ = cmd;
}

}  // namespace parcel
}  // namespace pkgmgr_common
