// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "get_datacontrol_request_handler.hh"

#include <string>

namespace pkgmgr_server {
namespace request_handler {

bool GetDatacontrolRequestHandler::HandleRequest(std::string data,
                                                 std::string locale) {
  return true;
}

std::string GetDatacontrolRequestHandler::GetResult() {
  std::string tmp_result("tmp_result");

  return tmp_result;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
