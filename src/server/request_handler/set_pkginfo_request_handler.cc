// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "set_pkginfo_request_handler.hh"

#include <string>

#include "parcelable_factory.hh"
#include "pkginfo_parcelable.hh"
#include "pkg_set_db_handler.hh"
#include "utils/logging.hh"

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
    LOG(ERROR) << "Invalid parcel or type";
    result_ = std::make_shared<pcp::ResultParcelable>(
        PM_PARSER_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  auto* parcel = dynamic_cast<pcp::PkgInfoParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    LOG(ERROR) << "Parcel is empty";
    result_ = std::make_shared<pcp::ResultParcelable>(
        PM_PARSER_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  psd::PkgSetDBHandler db(parcel->GetUid(), GetPID(), is_offline_);
  db.SetLocale(locale);
  db.SetWriteType(parcel->GetWriteType());

  int ret = PM_PARSER_R_ERROR;

  for (auto& i : parcel->GetPkgInfo()) {
    db.SetPkgInfo(i.get());
    ret = db.Execute();
    if (ret != PM_PARSER_R_OK) {
      LOG(ERROR) << "Failed to set pkginfo";
      break;
    }
  }

  for (auto& i : parcel->GetPkgInfo())
    pkgmgrinfo_basic_free_package(i.get());

  result_ = std::make_shared<pcp::ResultParcelable>(
      ret, std::vector<pcp::StrArgs>{});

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
