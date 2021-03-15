// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "query_request_handler.hh"
#include "parcelable_factory.hh"
#include "query_parcelable.hh"
#include "query_handler.hh"

#include "pkgmgrinfo_debug.h"

#include <string>

using namespace pkgmgr_common::parcel;
using namespace pkgmgr_common::database;

namespace pkgmgr_server {
namespace request_handler {

bool QueryRequestHandler::HandleRequest(unsigned char* data, int size,
                                        std::string locale) {
  auto abstract_parcel = ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != ParcelableType::Query) {
    _LOGE("Invalid parcel or type");
    result_ = std::make_shared<ResultParcelable>(
        PMINFO_R_ERROR, std::vector<std::vector<std::string>>{});
    return false;
  }

  auto* parcel = dynamic_cast<QueryParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    _LOGE("Parcel is empty");
    result_ = std::make_shared<ResultParcelable>(
        PMINFO_R_ERROR, std::vector<std::vector<std::string>>{});
    return false;
  }

  QueryHandler db(parcel->GetUid(), GetPID());
  db.SetLocale(locale);
  db.SetQuery(parcel->GetQueries());
  db.SetDBType(parcel->GetDBType());
  db.SetOpType(parcel->GetOpType());
  int ret = db.Execute();

  result_ = std::make_shared<ResultParcelable>(ret, db.GetResult());

  return true;
}

std::vector<uint8_t> QueryRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_.get());
  std::vector<uint8_t> raw = parcel.GetRaw();

  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
