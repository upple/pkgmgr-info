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
#include "abstract_parcel.hh"

namespace pkgmgr_common {
namespace parcel {

bool AbstractParcel::WriteInt(int i) { return true; }

bool AbstractParcel::WriteString(const char* str) { return true; }

bool AbstractParcel::ReadInt() { return true; }

bool AbstractParcel::ReadString() { return true; }

const std::vector<unsigned char>& AbstractParcel::Serialize() { return data_; }

std::unique_ptr<AbstractParcel> AbstractParcel::Deserialize(
    std::vector<unsigned char> data) {
  return nullptr;
}

uid_t AbstractParcel::GetUid() { return uid_; }

void AbstractParcel::SetUid(uid_t uid) { uid_ = uid; }

ReqType AbstractParcel::GetReqType() { return req_type_; }

}  // namespace parcel
}  // namespace pkgmgr_common
