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

#include <tzplatform_config.h>

#include <cstring>

namespace {

uid_t ConvertUID(uid_t uid) {
  constexpr uid_t REGULAR_USER = 5000;
  constexpr uid_t REGULAR_APP_UID_MIN = 10000;
  const static uid_t defaultuser_uid = tzplatform_getuid(TZ_SYS_DEFAULT_USER);
  const static uid_t globaluser_uid = tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);

  if (uid < REGULAR_USER) return globaluser_uid;

  if (uid >= REGULAR_APP_UID_MIN) return defaultuser_uid;

  return uid;
}

}  // namespace

namespace pkgmgr_common {
namespace parcel {

AbstractParcelable::AbstractParcelable()
    : uid_(0), type_(ParcelableType::Unknown), ret_(0) {}

AbstractParcelable::AbstractParcelable(uid_t uid, ParcelableType type, int ret)
    : uid_(ConvertUID(uid)), type_(type), ret_(ret) {}

AbstractParcelable::~AbstractParcelable() {}

bool AbstractParcelable::ReadInt(tizen_base::Parcel* parcel, int* val) {
  return parcel->ReadInt32(val);
}

bool AbstractParcelable::ReadBuffer(tizen_base::Parcel* parcel, void** buf,
                                    uint32_t* size) {
  uint32_t buf_size;
  if (parcel->ReadUInt32(&buf_size) != TIZEN_ERROR_NONE) return false;

  if (buf_size == 0) return false;

  void* ptr = malloc(buf_size);
  if (ptr == nullptr) return false;

  if (parcel->Read(ptr, buf_size) != TIZEN_ERROR_NONE) {
    free(ptr);
    return false;
  }

  *buf = ptr;
  *size = buf_size;

  return true;
}

bool AbstractParcelable::ReadString(tizen_base::Parcel* parcel, char** val) {
  bool is_null;
  if (parcel->ReadBool(&is_null) != TIZEN_ERROR_NONE) return false;

  if (is_null) {
    *val = nullptr;
    return true;
  }

  return parcel->ReadCString(val);
}

std::optional<std::string> AbstractParcelable::ReadString(
    tizen_base::Parcel* parcel) {
  bool is_null;

  if (parcel->ReadBool(&is_null) != TIZEN_ERROR_NONE) return std::nullopt;

  if (is_null) return std::nullopt;

  return parcel->ReadString();
}

void AbstractParcelable::WriteInt(tizen_base::Parcel* parcel, int i) const {
  parcel->WriteInt32(i);
}

void AbstractParcelable::WriteBuffer(tizen_base::Parcel* parcel,
                                     const void* buf, uint32_t size) const {
  parcel->WriteUInt32(size);
  parcel->Write(buf, size);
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

void AbstractParcelable::WriteString(
    tizen_base::Parcel* parcel, const std::optional<std::string>& str) const {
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

uid_t AbstractParcelable::GetUid() const { return uid_; }

void AbstractParcelable::SetUid(uid_t uid) { uid_ = ConvertUID(uid); }

ParcelableType AbstractParcelable::GetType() const { return type_; }

int AbstractParcelable::GetRequestResult() const { return ret_; }

}  // namespace parcel
}  // namespace pkgmgr_common
