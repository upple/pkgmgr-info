/*
 * Copyright (c) 2022 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef SERVER_REQUEST_HANDLER_FACTORY_
#define SERVER_REQUEST_HANDLER_FACTORY_

#include <memory>

#include "common/request_type.hh"
#include "server/request_handler/abstract_request_handler.hh"

namespace pkgmgr_server {

class RequestHandlerFactory {
 public:
  RequestHandlerFactory();
  ~RequestHandlerFactory() = default;

  std::shared_ptr<request_handler::AbstractRequestHandler> GetRequestHandler(
      pkgmgr_common::ReqType type);

 private:
  std::shared_ptr<request_handler::AbstractRequestHandler>
      handler[pkgmgr_common::ReqType::MAX];
};

}  // namespace pkgmgr_server

#endif  // SERVER_REQUEST_HANDLER_FACTORY_
