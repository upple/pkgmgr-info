// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "get_cert_request_handler.hh"
#include "parcelable_factory.hh"
#include "cert_get_db_handler.hh"

#include "pkgmgrinfo_debug.h"

#include <string>

using namespace pkgmgr_common::parcel;
using namespace pkgmgr_common::database;

namespace pkgmgr_server {
namespace request_handler {

bool GetCertRequestHandler::HandleRequest(unsigned char* data, int size,
                                          std::string locale) {
  auto abstract_parcel = ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != ParcelableType::CertInfo) {
    _LOGE("Invalid parcel or type");
    result_ = std::make_shared<CertInfoParcelable>(
        PMINFO_R_ERROR, nullptr);
    return false;
  }

  auto* parcel = dynamic_cast<CertInfoParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    _LOGE("Parcel is empty");
    result_ = std::make_shared<CertInfoParcelable>(
        PMINFO_R_ERROR, nullptr);
    return false;
  }

  CertGetDBHandler db(parcel->GetUid(), GetPID());
  db.SetLocale(locale);
  db.SetPkgID(parcel->GetPkgId());

  int ret = db.Execute();

  result_ = std::make_shared<CertInfoParcelable>(ret, db.GetCertHandle());

  return true;
}

std::vector<uint8_t> GetCertRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_.get());
  std::vector<uint8_t> raw = parcel.GetRaw();

  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
