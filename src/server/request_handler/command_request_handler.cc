// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "command_request_handler.hh"

#include <string>

#include "db_handle_provider.hh"
#include "parcelable_factory.hh"
#include "pkginfo_parcelable.hh"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_type.h"
#include "update_pending_cache_handler.hh"
#include "utils/logging.hh"

namespace pcp = pkgmgr_common::parcel;

namespace pkgmgr_server {
namespace request_handler {

bool CommandRequestHandler::HandleRequest(unsigned char* data, size_t size,
                                          const std::string& locale) {
  auto abstract_parcel =
      pcp::ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != pcp::ParcelableType::Command) {
    LOG(ERROR) << "Invalid parcel or type";
    result_ = std::make_unique<pcp::ResultParcelable>(
        PMINFO_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  auto* parcel = dynamic_cast<pcp::CommandParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    LOG(ERROR) << "Parcel is empty";
    result_ = std::make_unique<pcp::ResultParcelable>(
        PMINFO_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  if (parcel->GetCmd() == CommandType::UpdatePendingCache) {
    database::UpdatePendingCacheHandler db(parcel->GetUid(), {GetPID()},
                                           parcel->GetArgs());
    db.SetLocale(locale);
    int ret = db.Execute();
    result_ = std::make_unique<pcp::ResultParcelable>(
        ret, std::vector<pcp::StrArgs>{});
    return true;
  } else {
    LOG(ERROR) << "Invalid command type : "
               << static_cast<int>(parcel->GetCmd());
    result_ = std::make_unique<pcp::ResultParcelable>(
        PMINFO_R_ERROR, std::vector<pcp::StrArgs>{});
    return false;
  }

  return true;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
