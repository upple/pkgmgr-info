// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "../common/parcel/parcelable_factory.hh"
#include "../common/parcel/filter_parcelable.hh"
#include "../common/database/appinfo_db_handler.hh"
#include "get_appinfo_request_handler.hh"

#include <string>

using namespace pkgmgr_common::parcel;
using namespace pkgmgr_common::database;

namespace pkgmgr_server {
namespace request_handler {

bool GetAppinfoRequestHandler::HandleRequest(unsigned char* data, int size,
                                             std::string locale) {
  auto abstract_parcel = ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != ParcelableType::Filter)
    return false;

  auto* parcel = dynamic_cast<FilterParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) return false;

  AppInfoDBHandler db(parcel->GetUid());
  db.SetLocale(locale);
  db.SetFilter(const_cast<pkgmgrinfo_filter_x*>(parcel->GetFilter()));
  if (db.Execute() == false) return false;

  result_ = std::make_shared<AppInfoParcelable>(db.GetAppHandle());

  return true;
}

std::vector<uint8_t> GetAppinfoRequestHandler::GetResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_.get());
  std::vector<uint8_t> raw = parcel.GetRaw();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
