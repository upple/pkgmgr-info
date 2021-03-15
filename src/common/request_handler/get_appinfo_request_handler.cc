// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "get_appinfo_request_handler.hh"

#include <string>

#include "parcelable_factory.hh"
#include "filter_parcelable.hh"
#include "appinfo_db_handler.hh"

#include "pkgmgrinfo_debug.h"

namespace pcp = pkgmgr_common::parcel;
namespace pcd = pkgmgr_common::database;

namespace pkgmgr_server {
namespace request_handler {

bool GetAppinfoRequestHandler::HandleRequest(unsigned char* data, int size,
                                             std::string locale) {
  auto abstract_parcel =
      pcp::ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != pcp::ParcelableType::Filter) {
    _LOGE("Invalid parcel or type");
    result_ = std::make_shared<pcp::AppInfoParcelable>(
        PMINFO_R_ERROR, std::vector<application_x*>{});
    return false;
  }

  auto* parcel = dynamic_cast<pcp::FilterParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    _LOGE("Parcel is empty");
    result_ = std::make_shared<pcp::AppInfoParcelable>(
        PMINFO_R_ERROR, std::vector<application_x*>{});
    return false;
  }

  pcd::AppInfoDBHandler db(parcel->GetUid(), GetPID());
  db.SetLocale(locale);
  db.SetFilter(const_cast<pkgmgrinfo_filter_x*>(parcel->GetFilter()));
  int ret = db.Execute();
  if (ret < 0)
    _LOGE("Failed to execute");

  result_ = std::make_shared<pcp::AppInfoParcelable>(ret, db.GetAppHandle());

  return true;
}

std::vector<uint8_t> GetAppinfoRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_.get());
  std::vector<uint8_t> raw = parcel.GetRaw();

  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
