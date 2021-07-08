// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "get_pkginfo_request_handler.hh"

#include <string>

#include "filter_parcelable.hh"
#include "parcelable_factory.hh"
#include "pkg_get_cache_db_handler.hh"
#include "pkg_get_db_handler.hh"
#include "pkgmgrinfo_debug.h"
#include "utils/logging.hh"

namespace pcp = pkgmgr_common::parcel;
namespace psd = pkgmgr_server::database;

namespace pkgmgr_server {
namespace request_handler {

GetPkginfoRequestHandler::GetPkginfoRequestHandler(bool cache)
    : cache_(cache) {
}

bool GetPkginfoRequestHandler::HandleRequest(unsigned char* data, int size,
    const std::string& locale) {
  auto abstract_parcel =
      pcp::ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != pcp::ParcelableType::Filter) {
    LOG(ERROR) << "Invalid parcel or type";
    result_ = std::make_shared<pcp::PkgInfoParcelable>(
        PMINFO_R_ERROR, std::vector<std::shared_ptr<package_x>>{});
    return false;
  }

  auto* parcel = dynamic_cast<pcp::FilterParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    LOG(ERROR) << "Parcel is empty";
    result_ = std::make_shared<pcp::PkgInfoParcelable>(
        PMINFO_R_ERROR, std::vector<std::shared_ptr<package_x>>{});
    return false;
  }

  psd::PkgGetDBHandler* db;
  if (cache_)
    db = new psd::PkgGetCacheDBHandler(parcel->GetUid(), GetPID());
  else
    db = new psd::PkgGetDBHandler(parcel->GetUid(), GetPID());

  db->SetLocale(locale);
  db->SetFilter(const_cast<pkgmgrinfo_filter_x*>(parcel->GetFilter()));
  int ret = db->Execute();

  result_ = std::make_shared<pcp::PkgInfoParcelable>(ret, db->GetPkgHandle());

  delete db;
  return true;
}

std::vector<uint8_t> GetPkginfoRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_);
  std::vector<uint8_t> raw = parcel.GetRaw();

  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
