// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef SERVER_ABSTRACT_REQUEST_HANDLER_HH_
#define SERVER_ABSTRACT_REQUEST_HANDLER_HH_

#include <sys/types.h>

#include <parcel.hh>
#include <string>

#include "abstract_parcelable.hh"

namespace pkgmgr_server {
namespace request_handler {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AbstractRequestHandler {
 public:
  virtual ~AbstractRequestHandler() = default;
  virtual bool HandleRequest(unsigned char* data, size_t size,
                             const std::string& locale) = 0;

  virtual tizen_base::Parcel ExtractResult();
  pkgmgr_common::parcel::AbstractParcelable* ExtractRawReault();

  virtual void PreExec();
  virtual void PostExec();
  void SetPID(pid_t pid);
  void SetUID(uid_t uid);

 protected:
  std::unique_ptr<pkgmgr_common::parcel::AbstractParcelable> result_;
  pid_t GetPID();
  uid_t GetUID();

 private:
  pid_t pid_ = -1;
  uid_t uid_ = 0;
};

}  // namespace request_handler
}  // namespace pkgmgr_server

#endif  // SERVER_ABSTRACT_REQUEST_HANDLER_HH_
