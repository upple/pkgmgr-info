// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "set_cert_request_handler.hh"

#include <string>

#include "certinfo_parcelable.hh"
#include "cert_set_db_handler.hh"
#include "utils/logging.hh"
#include "parcelable_factory.hh"

#include "pkgmgrinfo_debug.h"

namespace pcp = pkgmgr_common::parcel;
namespace psd = pkgmgr_server::database;

namespace pkgmgr_server {
namespace request_handler {

bool SetCertRequestHandler::HandleRequest(const unsigned char* data, int size,
                                          const std::string& locale) {
  auto abstract_parcel =
      pcp::ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != pcp::ParcelableType::CertInfo) {
    LOG(ERROR) << "Invalid parcel";
    result_ = std::make_shared<pcp::ResultParcelable>(
        PMINFO_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  auto* parcel = dynamic_cast<pcp::CertInfoParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    LOG(ERROR) << "Parcel is empty";
    result_ = std::make_shared<pcp::ResultParcelable>(
        PMINFO_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  psd::CertSetDBHandler db(parcel->GetUid(), GetPID(), is_offline_);
  db.SetLocale(locale);
  db.SetCertHandle(const_cast<pkgmgr_certinfo_x*>(parcel->GetCertInfo()));

  int ret = db.Execute();
  result_ = std::make_shared<pcp::ResultParcelable>(
      ret, std::vector<pcp::StrArgs>{});

  return true;
}

std::vector<uint8_t> SetCertRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_);
  std::vector<uint8_t> raw = parcel.GetRaw();

  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
