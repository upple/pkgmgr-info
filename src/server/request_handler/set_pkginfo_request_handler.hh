// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef SERVER_SET_PKGINFO_REQUEST_HANDLER_HH_
#define SERVER_SET_PKGINFO_REQUEST_HANDLER_HH_

#include <string>

#include "abstract_request_handler.hh"
#include "result_parcelable.hh"

namespace pkgmgr_server {
namespace request_handler {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API SetPkginfoRequestHandler : public AbstractRequestHandler {
 public:
  SetPkginfoRequestHandler(bool is_offline = false)
      : AbstractRequestHandler(), is_offline_(is_offline) {}
  bool HandleRequest(unsigned char* data, size_t size,
                     const std::string& locale) override;

 private:
  bool is_offline_;
};

}  // namespace request_handler
}  // namespace pkgmgr_server

#endif  // SERVER_SET_PKGINFO_REQUEST_HANDLER_HH_
