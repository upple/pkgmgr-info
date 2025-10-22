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

#include "pkgmgr-info.h"
#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

CertInfoParcelable::CertInfoParcelable()
    : AbstractParcelable(0, ParcelableType::CertInfo),
      cert_info_(nullptr),
      pkgid_(""),
      auto_release_(true) {}

CertInfoParcelable::CertInfoParcelable(uid_t uid, pkgmgr_certinfo_x* cert_info,
                                       bool auto_release)
    : AbstractParcelable(uid, ParcelableType::CertInfo),
      cert_info_(cert_info),
      pkgid_(""),
      auto_release_(auto_release) {}

CertInfoParcelable::CertInfoParcelable(int ret, pkgmgr_certinfo_x* cert_info,
                                       bool auto_release)
    : AbstractParcelable(0, ParcelableType::CertInfo, ret),
      cert_info_(cert_info),
      pkgid_(""),
      auto_release_(auto_release) {}

CertInfoParcelable::CertInfoParcelable(uid_t uid, std::string pkgid)
    : AbstractParcelable(uid, ParcelableType::CertInfo),
      cert_info_(nullptr),
      pkgid_(std::move(pkgid)),
      auto_release_(true) {}

CertInfoParcelable::CertInfoParcelable(uid_t uid, pkgmgr_certinfo_x* cert_info,
                                       std::string pkgid, bool auto_release)
    : AbstractParcelable(uid, ParcelableType::CertInfo),
      cert_info_(cert_info),
      pkgid_(std::move(pkgid)),
      auto_release_(auto_release) {}

CertInfoParcelable::~CertInfoParcelable() {
  if (!auto_release_) return;

  if (cert_info_ != nullptr) pkgmgrinfo_pkginfo_destroy_certinfo(cert_info_);
}

const pkgmgr_certinfo_x* CertInfoParcelable::GetCertInfo() {
  return cert_info_;
}

pkgmgr_certinfo_x* CertInfoParcelable::ExtractCertInfo() {
  pkgmgr_certinfo_x* cert = cert_info_;

  cert_info_ = nullptr;
  return cert;
}

const std::string& CertInfoParcelable::GetPkgId() { return pkgid_; }

void CertInfoParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);
  WriteCertInfo(parcel);
  WritePkgId(parcel);
}

void CertInfoParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  AbstractParcelable::ReadFromParcel(parcel);
  ReadCertInfo(parcel);
  ReadPkgId(parcel);
}

bool CertInfoParcelable::WriteCertInfo(tizen_base::Parcel* parcel) const {
  if (cert_info_ == nullptr) {
    parcel->WriteBool(true);
    return true;
  }

  parcel->WriteBool(false);
  WriteInt(parcel, cert_info_->for_all_users);
  WriteString(parcel, cert_info_->pkgid);
  WriteString(parcel, cert_info_->cert_value);
  for (int i = 0; i < MAX_CERT_TYPE; ++i)
    WriteString(parcel, cert_info_->cert_info[i]);

  for (int i = 0; i < MAX_CERT_TYPE; ++i)
    WriteInt(parcel, cert_info_->cert_id[i]);

  return true;
}

void CertInfoParcelable::ReadCertInfo(tizen_base::Parcel* parcel) {
  bool is_null = false;

  if (parcel->ReadBool(&is_null) != TIZEN_ERROR_NONE || is_null) return;

  cert_info_ = reinterpret_cast<pkgmgr_certinfo_x*>(
      calloc(1, sizeof(pkgmgr_certinfo_x)));

  ReadInt(parcel, &cert_info_->for_all_users);
  ReadString(parcel, &cert_info_->pkgid);
  ReadString(parcel, &cert_info_->cert_value);

  for (int i = 0; i < MAX_CERT_TYPE; ++i)
    ReadString(parcel, &cert_info_->cert_info[i]);

  for (int i = 0; i < MAX_CERT_TYPE; ++i)
    ReadInt(parcel, &cert_info_->cert_id[i]);
}

bool CertInfoParcelable::WritePkgId(tizen_base::Parcel* parcel) const {
  parcel->WriteString(pkgid_);

  return true;
}

void CertInfoParcelable::ReadPkgId(tizen_base::Parcel* parcel) {
  pkgid_ = parcel->ReadString();
}

}  // namespace parcel
}  // namespace pkgmgr_common
