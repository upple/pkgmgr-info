// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "query_request_handler.hh"

#include <string>

#include "parcelable_factory.hh"
#include "query_handler.hh"
#include "query_parcelable.hh"
#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"

namespace pcp = pkgmgr_common::parcel;
namespace psd = pkgmgr_server::database;

namespace pkgmgr_server {
namespace request_handler {

bool QueryRequestHandler::HandleRequest(const unsigned char* data, int size,
                                        const std::string& locale) {
  auto abstract_parcel =
      pcp::ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != pcp::ParcelableType::Query) {
    LOG(ERROR) << "Invalid parcel or type";
    result_ = std::make_shared<pcp::ResultParcelable>(
        PMINFO_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  auto* parcel = dynamic_cast<pcp::QueryParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    LOG(ERROR) << "Parcel is empty";
    result_ = std::make_shared<pcp::ResultParcelable>(
        PMINFO_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  psd::QueryHandler db(parcel->GetUid(), GetPID());
  db.SetLocale(locale);
  db.SetQueryArgs(parcel->ExtractQueryArgs());
  db.SetDBType(parcel->GetDBType());
  db.SetOpType(parcel->GetOpType());
  int ret = db.Execute();

  result_ = std::make_shared<pcp::ResultParcelable>(ret, db.GetResult());

  return true;
}

std::vector<uint8_t> QueryRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_);
  std::vector<uint8_t> raw = parcel.GetRaw();

  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
