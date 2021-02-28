// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "query_request_handler.hh"
#include "parcelable_factory.hh"
#include "query_parcelable.hh"
#include "query_handler.hh"

#include <string>

using namespace pkgmgr_common::parcel;
using namespace pkgmgr_common::database;

namespace pkgmgr_server {
namespace request_handler {

bool QueryRequestHandler::HandleRequest(unsigned char* data, int size,
                                        std::string locale) {
  auto abstract_parcel = ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != ParcelableType::Query)
    return false;

  auto* parcel = dynamic_cast<QueryParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) return false;

  QueryHandler db(parcel->GetUid());
  db.SetLocale(locale);
  db.SetQuery(parcel->GetQueries());
  db.SetDBType(parcel->GetDBType());
  db.SetOpType(parcel->GetOpType());
  if (db.Execute() == false) return false;

  result_ = std::make_shared<ResultParcelable>(db.GetResult());

  return true;
}

std::vector<uint8_t> QueryRequestHandler::GetResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_.get());
  std::vector<uint8_t> raw = parcel.GetRaw();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
