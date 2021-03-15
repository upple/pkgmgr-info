// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "set_cert_request_handler.hh"
#include "parcelable_factory.hh"
#include "certinfo_parcelable.hh"
#include "cert_set_db_handler.hh"

#include <string>

using namespace pkgmgr_common::parcel;
using namespace pkgmgr_common::database;

namespace pkgmgr_server {
namespace request_handler {

bool SetCertRequestHandler::HandleRequest(unsigned char* data, int size,
                                          std::string locale) {
  auto abstract_parcel = ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != ParcelableType::CertInfo) {
    //need to set result
    return false;
  }

  auto* parcel = dynamic_cast<CertInfoParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    //need to set result
    return false;
  }

  CertSetDBHandler db(parcel->GetUid(), GetPID());
  db.SetLocale(locale);
  db.SetCertHandle(const_cast<pkgmgr_certinfo_x*>(parcel->GetCertInfo()));

  int ret = db.Execute();
  result_ = std::make_shared<ResultParcelable>(ret, std::vector<std::vector<std::string>>{});
  //need to set result

  return true;
}

std::vector<uint8_t> SetCertRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_.get());
  std::vector<uint8_t> raw = parcel.GetRaw();

  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
