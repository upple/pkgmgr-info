// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "command_request_handler.hh"

#include <string>

#include "db_handle_provider.hh"
#include "parcelable_factory.hh"
#include "pkginfo_parcelable.hh"

#include "pkgmgrinfo_debug.h"

namespace pcp = pkgmgr_common::parcel;
namespace pcd = pkgmgr_common::database;

namespace pkgmgr_server {
namespace request_handler {

bool CommandRequestHandler::HandleRequest(unsigned char* data, int size,
                                             const std::string& locale) {
  auto abstract_parcel =
      pcp::ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != pcp::ParcelableType::Command) {
    _LOGE("Invalid parcel or type");
    result_ = std::make_shared<pcp::ResultParcelable>(
        PMINFO_R_ERROR, std::vector<std::vector<std::string>>{});
    return false;
  }

  auto* parcel = dynamic_cast<pcp::CommandParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    _LOGE("Parcel is empty");
    result_ = std::make_shared<pcp::ResultParcelable>(
        PMINFO_R_ERROR, std::vector<std::vector<std::string>>{});
    return false;
  }

  if (parcel->GetCmd() == CommandType::RemoveCache) {
    pkgmgr_common::DBHandleProvider::GetInst(
        parcel->GetUid()).SetMemoryMode(GetPID(), false);
    result_ = std::make_shared<pcp::ResultParcelable>(
        PMINFO_R_OK, std::vector<std::vector<std::string>>{});
    return true;
  }

  return true;
}

std::vector<uint8_t> CommandRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;

  parcel.WriteParcelable(*result_);
  std::vector<uint8_t> raw = parcel.GetRaw();
  result_.reset();

  return raw;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
