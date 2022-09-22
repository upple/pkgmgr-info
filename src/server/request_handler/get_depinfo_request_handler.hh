// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef SERVER_GET_DEPINFO_REQUEST_HANDLER_HH_
#define SERVER_GET_DEPINFO_REQUEST_HANDLER_HH_

#include "abstract_request_handler.hh"
#include "depinfo_parcelable.hh"

#include <string>

namespace pkgmgr_server {
namespace request_handler {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API GetDepinfoRequestHandler : public AbstractRequestHandler {
 public:
  bool HandleRequest(const unsigned char* data, int size,
      const std::string& locale) override;

};

}  // namespace request_handler
}  // namespace pkgmgr_server

#endif  // SERVER_GET_DEPINFO_REQUEST_HANDLER_HH_
