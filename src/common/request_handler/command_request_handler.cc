// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "command_request_handler.hh"
#include "parcelable_factory.hh"
#include "pkginfo_parcelable.hh"
#include "db_handle_provider.hh"

#include "pkgmgrinfo_debug.h"

#include <string>

using namespace pkgmgr_common::parcel;
using namespace pkgmgr_common::database;

namespace pkgmgr_server {
namespace request_handler {

bool CommandRequestHandler::HandleRequest(unsigned char* data, int size,
                                             std::string locale) {
  auto abstract_parcel = ParcelableFactory::GetInst().CreateParcel(data, size);

  if (abstract_parcel == nullptr ||
      abstract_parcel->GetType() != ParcelableType::Command) {
    _LOGE("Invalid parcel or type");
    // TODO: return something
    return false;
  }

  auto* parcel = dynamic_cast<CommandParcelable*>(abstract_parcel.get());
  if (parcel == nullptr) {
    _LOGE("Parcel is empty");
    // TODO: return something
    return false;
  }

  if (parcel->GetCmd() == CommandType::RemoveCache) {
    pkgmgr_common::DBHandleProvider::GetInst(parcel->GetUid()).SetMemoryMode(GetPID(), false);
    result_.WriteInt32(0);
  }

  return true;
}

std::vector<uint8_t> CommandRequestHandler::GetResult() {
  return result_.GetRaw();
}

}  // namespace request_handler
}  // namespace pkgmgr_server
