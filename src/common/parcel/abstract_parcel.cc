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

#include <cstring>

namespace pkgmgr_common {
namespace parcel {

AbstractParcel::AbstractParcel(const unsigned char* buf, unsigned int size)
    : data_(buf, buf + size) {}

AbstractParcel::~AbstractParcel() {}

int AbstractParcel::ReadInt() {
  int d = 0;
  unsigned char* p = reinterpret_cast<unsigned char*>(&d);

  if (reader_ + sizeof(int) > data_.size())
    return d;
  std::copy(&data_[reader_], &data_[reader_] + sizeof(int), p);
  reader_ += sizeof(int);
  return d;
}

char* AbstractParcel::ReadString() {
  int l = ReadInt();

  if (l < 0)
    return nullptr;
  if (l == 0)
    return strdup("");
  if (reader_ + l > data_.size())
      return nullptr;
  if (data_[reader_ + l - 1] != 0)
    return nullptr;
  const char* str = reinterpret_cast<const char*>(&data_[reader_]);
  reader_ += l;

  return strdup(str);
}
bool AbstractParcel::ReadParcelRaw(const unsigned char **buf,
    unsigned int *size) {
  int l = ReadInt();

  if (l <= 0)
    return true;
  if (reader_ + l > data_.size())
      return false;
  const unsigned char* str =
      reinterpret_cast<const unsigned char*>(&data_[reader_]);
  reader_ += l;

  *buf = str;
  *size = l;

  return true;
}

void AbstractParcel::Write(const unsigned char* buf, unsigned int size) {
  std::copy(buf, buf + size, std::back_inserter(data_));
}

void AbstractParcel::WriteInt(int i) {
  unsigned char* p = reinterpret_cast<unsigned char*>(&i);

  std::copy(p, p + sizeof(int), std::back_inserter(data_));
}

void AbstractParcel::WriteString(const char* str) {
  int l;
  if (str == nullptr)
    l = -1;
  else if (std::strlen(str) == 0)
    l = 0;
  else
    l = std::strlen(str) + 1;

  WriteInt(l);
  if (l > 0)
    std::copy(str, str + l, std::back_inserter(data_));
}

void AbstractParcel::WriteParcel(std::unique_ptr<AbstractParcel> parcel) {
  auto serialized = parcel->Serialize();
  const unsigned char *ptr = &serialized[0];
  int len = serialized.size();
  WriteInt(len);
  if (len > 0)
    Write(ptr, len);
}

uid_t AbstractParcel::GetUid() { return uid_; }

void AbstractParcel::SetUid(uid_t uid) { uid_ = uid; }

ReqType AbstractParcel::GetReqType() { return req_type_; }

}  // namespace parcel
}  // namespace pkgmgr_common
