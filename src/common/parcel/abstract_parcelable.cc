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

#include "abstract_parcelable.hh"

#include <cstring>

namespace pkgmgr_common {
namespace parcel {

AbstractParcelable::~AbstractParcelable() {}

bool AbstractParcelable::ReadInt(tizen_base::Parcel* parcel, int* val) {
  return parcel->ReadInt32(val);
}

bool AbstractParcelable::ReadString(tizen_base::Parcel* parcel, char** val) {
  bool is_null;
  if (parcel->ReadBool(&is_null) != TIZEN_ERROR_NONE)
    return false;

  if (is_null) {
    *val = nullptr;
    return true;
  }

  return parcel->ReadCString(val);
}

std::optional<std::string> AbstractParcelable::ReadString(
    tizen_base::Parcel* parcel) {
  bool is_null;

  if (parcel->ReadBool(&is_null) != TIZEN_ERROR_NONE)
    return std::nullopt;

  if (is_null)
    return std::nullopt;

  return parcel->ReadString();
}

void AbstractParcelable::WriteInt(tizen_base::Parcel* parcel, int i) const {
  parcel->WriteInt32(i);
}

void AbstractParcelable::WriteString(tizen_base::Parcel* parcel,
    const char* str) const {
  if (str == nullptr) {
    parcel->WriteBool(true);
    return;
  }

  parcel->WriteBool(false);
  parcel->WriteCString(str);
}

void AbstractParcelable::WriteString(tizen_base::Parcel* parcel,
    const std::optional<std::string>& str) const {
  if (!str) {
    parcel->WriteBool(true);
    return;
  }

  parcel->WriteBool(false);
  parcel->WriteString(*str);
}

void AbstractParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  WriteInt(parcel, type_);
  WriteInt(parcel, uid_);
  WriteInt(parcel, ret_);
}

void AbstractParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  int uid, type, ret;
  ReadInt(parcel, &type);
  ReadInt(parcel, &uid);
  ReadInt(parcel, &ret);

  uid_ = uid;
  type_ = static_cast<ParcelableType>(type);
  ret_ = ret;
}

uid_t AbstractParcelable::GetUid() {
  return uid_;
}

void AbstractParcelable::SetUid(uid_t uid) {
  uid_ = uid;
}

ParcelableType AbstractParcelable::GetType() {
  return type_;
}

int AbstractParcelable::GetRequestResult() {
  return ret_;
}

}  // namespace parcel
}  // namespace pkgmgr_common
