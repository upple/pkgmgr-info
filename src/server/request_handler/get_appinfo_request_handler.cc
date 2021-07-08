// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "get_appinfo_request_handler.hh"

#include <string>

#include "appinfo_cache_db_handler.hh"
#include "appinfo_db_handler.hh"
#include "filter_parcelable.hh"
#include "parcelable_factory.hh"
#include "pkgmgrinfo_debug.h"
#include "utils/logging.hh"

namespace pcp = pkgmgr_common::parcel;
namespace psd = pkgmgr_server::database;

namespace pkgmgr_server {
namespace request_handler {

GetAppinfoRequestHandler::GetAppinfoRequestHandler(bool cache)
    : cache_(cache) {
}

bool GetAppinfoRequestHandler::HandleRequest(unsigned char* data, int size,
                                             const std::string& locale) {
  auto abstract_parcel =
      pcp::ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != pcp::ParcelableType::Filter) {
    LOG(ERROR) << "Invalid parcel or type";
    result_ = std::make_shared<pcp::AppInfoParcelable>(
        PMINFO_R_ERROR, std::vector<std::shared_ptr<application_x>>{});
    return false;
  }

  auto* parcel = dynamic_cast<pcp::FilterParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    LOG(ERROR) << "Parcel is empty";
    result_ = std::make_shared<pcp::AppInfoParcelable>(
        PMINFO_R_ERROR, std::vector<std::shared_ptr<application_x>>{});
    return false;
  }

  psd::AppInfoDBHandler* db;
  if (cache_)
    db = new psd::AppInfoCacheDBHandler(parcel->GetUid(), GetPID());
  else
    db = new psd::AppInfoDBHandler(parcel->GetUid(), GetPID());

  db->SetLocale(locale);
  db->SetFilter(const_cast<pkgmgrinfo_filter_x*>(parcel->GetFilter()));
  int ret = db->Execute();

  result_ = std::make_shared<pcp::AppInfoParcelable>(ret, db->GetAppHandle());

  delete db;
  return true;
}

std::vector<uint8_t> GetAppinfoRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_);
  std::vector<uint8_t> raw = parcel.GetRaw();

  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
