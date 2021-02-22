// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef CLIENT_PKGINFO_CLIENT_HH_
#define CLIENT_PKGINFO_CLIENT_HH_

#include "../common/parcel/abstract_parcelable.hh"

#include "request_type.hh"

#include <string>

namespace pkgmgr_client {

class PkgInfoClient {
 public:
  PkgInfoClient(std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcel,
      uid_t uid, pkgmgr_common::ReqType req_type);
  bool SendRequest();
  std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> GetResultParcel();

 private:
  std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcel_;
  uid_t uid_;
  pkgmgr_common::ReqType req_type_;
};

}  // namespace pkgmgr_client

#endif  // CLIENT_PKGINFO_CLIENT_HH_
