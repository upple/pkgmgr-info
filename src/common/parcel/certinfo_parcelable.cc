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
#include "certinfo_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"
#include "pkgmgr-info.h"

namespace pkgmgr_common {
namespace parcel {

CertInfoParcelable::CertInfoParcelable()
    : AbstractParcelable(0, ParcelableType::CertInfo),
        cert_info_(nullptr), pkgid_("") {}

CertInfoParcelable::CertInfoParcelable(uid_t uid, pkgmgr_certinfo_x *cert_info)
    : AbstractParcelable(uid, ParcelableType::CertInfo),
        cert_info_(cert_info), pkgid_("") {}

CertInfoParcelable::CertInfoParcelable(uid_t uid, std::string pkgid)
    : AbstractParcelable(uid, ParcelableType::CertInfo),
        cert_info_(nullptr), pkgid_(pkgid) {}

CertInfoParcelable::~CertInfoParcelable() {
  pkgmgrinfo_pkginfo_destroy_certinfo(cert_info_);
}

const pkgmgr_certinfo_x *CertInfoParcelable::GetCertInfo() {
  return cert_info_;
}

const std::string& CertInfoParcelable::GetPkgId() {
  return pkgid_;
}

void CertInfoParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);
  WriteCertInfo(parcel, cert_info_);
}

void CertInfoParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  AbstractParcelable::ReadFromParcel(parcel);
  ReadCertInfo(parcel);
}

bool CertInfoParcelable::WriteCertInfo(tizen_base::Parcel* parcel, pkgmgr_certinfo_x *cert_info) const {
  if (cert_info == nullptr) {
    parcel->WriteBool(true);
    return true;
  }
  parcel->WriteBool(false);
  WriteInt(parcel, cert_info->for_all_users);
  WriteString(parcel, cert_info->pkgid);
  WriteString(parcel, cert_info->cert_value);
  for (int i = 0; i < MAX_CERT_TYPE; ++i)
    WriteString(parcel, cert_info->cert_info[i]);
  for (int i = 0; i < MAX_CERT_TYPE; ++i)
    WriteInt(parcel, cert_info->cert_id[i]);

  return true;
}

void CertInfoParcelable::ReadCertInfo(tizen_base::Parcel* parcel) {
  bool is_null = false;
  if (parcel->ReadBool(&is_null) != TIZEN_ERROR_NONE)
    return;

  if (is_null)
    return;

  cert_info_ = reinterpret_cast<pkgmgr_certinfo_x *>(calloc(1, sizeof(pkgmgr_certinfo_x)));
  ReadInt(parcel, &cert_info_->for_all_users);
  ReadString(parcel, &cert_info_->pkgid);
  ReadString(parcel, &cert_info_->cert_value);
  for (int i = 0; i < MAX_CERT_TYPE; ++i)
    ReadString(parcel, &cert_info_->cert_info[i]);
  for (int i = 0; i < MAX_CERT_TYPE; ++i)
    ReadInt(parcel, &cert_info_->cert_id[i]);
}

bool CertInfoParcelable::WritePkgId(tizen_base::Parcel* parcel) {
  if (pkgid_.empty()) {
    // what is this for?
    parcel->WriteBool(true);
    return true;
  }
  // what is this for?
  parcel->WriteBool(false);
  WriteString(parcel, pkgid_.c_str());

  return true;
}

void CertInfoParcelable::ReadPkgId(tizen_base::Parcel* parcel) {
  bool is_null = false;
  if (parcel->ReadBool(&is_null) != TIZEN_ERROR_NONE || is_null)
    return;
  char *tmp_char;
  ReadString(parcel, &tmp_char);
  pkgid_ = tmp_char;
}

std::unique_ptr<AbstractParcelable> CertInfoParcelable::Factory::CreateParcel() {
  return nullptr;
}

}  // namespace parcel
}  // namespace pkgmgr_common
