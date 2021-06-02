// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "set_pkginfo_request_handler.hh"

#include <string>

#include "parcelable_factory.hh"
#include "pkginfo_parcelable.hh"
#include "pkg_set_db_handler.hh"

#include "pkgmgr_parser.h"

#include "pkgmgrinfo_debug.h"

namespace pcp = pkgmgr_common::parcel;
namespace psd = pkgmgr_server::database;

namespace pkgmgr_server {
namespace request_handler {

bool SetPkginfoRequestHandler::HandleRequest(unsigned char* data, int size,
                                             const std::string& locale) {
  auto abstract_parcel =
      pcp::ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != pcp::ParcelableType::PkgInfo) {
    _LOGE("Invalid parcel or type");
    result_ = std::make_shared<pcp::ResultParcelable>(
        PM_PARSER_R_ERROR, std::vector<std::vector<std::string>>{});
    return false;
  }

  auto* parcel = dynamic_cast<pcp::PkgInfoParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    _LOGE("Parcel is empty");
    result_ = std::make_shared<pcp::ResultParcelable>(
        PM_PARSER_R_ERROR, std::vector<std::vector<std::string>>{});
    return false;
  }

  psd::PkgSetDBHandler db(parcel->GetUid(), GetPID());
  db.SetLocale(locale);
  db.SetWriteType(parcel->GetWriteType());

  int ret = PM_PARSER_R_ERROR;

  for (auto& i : parcel->GetPkgInfo()) {
    db.SetPkgInfo(i);
    ret = db.Execute();
    if (ret != PM_PARSER_R_OK) {
      _LOGE("Failed to set pkginfo");
      break;
    }
  }

  result_ = std::make_shared<pcp::ResultParcelable>(
      ret, std::vector<std::vector<std::string>>{});

  return true;
}

std::vector<uint8_t> SetPkginfoRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_);
  std::vector<uint8_t> raw = parcel.GetRaw();

  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
