// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "create_db_request_handler.hh"

#include <string>

#include "create_db_parcelable.hh"
#include "create_db_handler.hh"
#include "db_type.hh"
#include "parcelable_factory.hh"
#include "utils/logging.hh"

#include "pkgmgr_parser.h"

#include "pkgmgrinfo_debug.h"

namespace pcp = pkgmgr_common::parcel;
namespace psd = pkgmgr_server::database;

namespace pkgmgr_server {
namespace request_handler {

bool CreateDBRequestHandler::HandleRequest(const unsigned char* data, int size,
                                           const std::string& locale) {
  auto abstract_parcel =
      pcp::ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != pcp::ParcelableType::CreateDB) {
    LOG(ERROR) << "Invalid parcel or type";
    result_ = std::make_shared<pcp::ResultParcelable>(
        PM_PARSER_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  auto* parcel = dynamic_cast<pcp::CreateDBParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    LOG(ERROR) << "Parcel is empty";
    result_ = std::make_shared<pcp::ResultParcelable>(
        PM_PARSER_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  psd::CreateDBHandler db(parcel->GetUid(), GetPID());
  db.SetOpType(pkgmgr_common::DBOperationType::OPERATION_TYPE_CREATE);

  int ret = PM_PARSER_R_ERROR;

  ret = db.Execute();

  result_ = std::make_shared<pcp::ResultParcelable>(
      ret, std::vector<pcp::StrArgs>{});

  return true;
}

std::vector<uint8_t> CreateDBRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_);
  std::vector<uint8_t> raw = parcel.GetRaw();

  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
