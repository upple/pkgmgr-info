// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "pkginfo_client.hh"

#include "../common/parcel/abstract_parcel.hh"
#include "../common/parcel/parcel_factory.hh"

#include <string>

namespace pkgmgr_client {
PkgInfoClient::PkgInfoClient(
    std::shared_ptr<pkgmgr_common::parcel::AbstractParcel> parcel,
    uid_t uid,
    std::shared_ptr<pkgmgr_common::parcel::ParcelFactory> factory)
    : parcel_(parcel), uid_(uid), factory_(factory) {
}

bool PkgInfoClient::SendRequest() {
  return true;
}

std::shared_ptr<pkgmgr_common::parcel::AbstractParcel> PkgInfoClient::GetResultParcel() {
  return nullptr;
}

}  // namespace pkgmgr_client
