// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef SERVER_ABSTRACT_REQUEST_HANDLER_HH_
#define SERVER_ABSTRACT_REQUEST_HANDLER_HH_

#include <string>

namespace pkgmgr_server {
namespace request_handler {

class AbstractRequestHandler {
 public:
  virtual bool HandleRequest(std::string data) = 0;

  virtual std::string GetResult() = 0;
};

}  // namespace request_handler
}  // namespace pkgmgr_server

#endif  // SERVER_ABSTRACT_REQUEST_HANDLER_HH_
