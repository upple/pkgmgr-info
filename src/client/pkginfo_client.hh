// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef CLIENT_PKGINFO_CLIENT_HH_
#define CLIENT_PKGINFO_CLIENT_HH_

#include "abstract_parcelable.hh"
#include "client_socket.hh"
#include "request_type.hh"

#include <string>

namespace pkgmgr_client {

class PkgInfoClient {
 public:
  class CPUInheritanceInvoker {
   public:
    CPUInheritanceInvoker();
    ~CPUInheritanceInvoker();
    void SetCPUInheritance();
    void ClearCPUInheritance();

   private:
    bool set_complete_;
  };

  PkgInfoClient(
      std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcel,
      uid_t uid, pkgmgr_common::ReqType req_type);
  ~PkgInfoClient() = default;
  bool SendRequest();
  std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> GetResultParcel();
  static bool IsServerReady();

 private:
  bool RequestHandlerDirectAccess(tizen_base::Parcel* parcel);

  std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcel_;
  std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> result_parcel_;
  std::unique_ptr<pkgmgr_common::socket::ClientSocket> socket_;
  uid_t uid_;
  pkgmgr_common::ReqType req_type_;
  bool is_offline_;
  CPUInheritanceInvoker cpu_inheritance_invoker_;
};

}  // namespace pkgmgr_client

#endif  // CLIENT_PKGINFO_CLIENT_HH_
