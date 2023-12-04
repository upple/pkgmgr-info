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

#include "server/request_handler_factory.hh"

#include "server/request_handler/command_request_handler.hh"
#include "server/request_handler/create_cache_request_handler.hh"
#include "server/request_handler/create_db_request_handler.hh"
#include "server/request_handler/get_appinfo_request_handler.hh"
#include "server/request_handler/get_cert_request_handler.hh"
#include "server/request_handler/get_depinfo_request_handler.hh"
#include "server/request_handler/get_pkginfo_request_handler.hh"
#include "server/request_handler/query_request_handler.hh"
#include "server/request_handler/remove_all_cache_request_handler.hh"
#include "server/request_handler/set_cert_request_handler.hh"
#include "server/request_handler/set_pkginfo_request_handler.hh"
#include "utils/logging.hh"

namespace pkgmgr_server {

RequestHandlerFactory::RequestHandlerFactory() {
  handler[pkgmgr_common::ReqType::GET_PKG_INFO].reset(
      new request_handler::GetPkginfoRequestHandler());
  handler[pkgmgr_common::ReqType::GET_APP_INFO].reset(
      new request_handler::GetAppinfoRequestHandler());
  handler[pkgmgr_common::ReqType::SET_PKG_INFO].reset(
      new request_handler::SetPkginfoRequestHandler());
  handler[pkgmgr_common::ReqType::SET_CERT_INFO].reset(
      new request_handler::SetCertRequestHandler());
  handler[pkgmgr_common::ReqType::GET_CERT_INFO].reset(
      new request_handler::GetCertRequestHandler());
  handler[pkgmgr_common::ReqType::GET_PKG_DEP_INFO].reset(
      new request_handler::GetDepinfoRequestHandler());
  handler[pkgmgr_common::ReqType::READ_QUERY].reset(
      new request_handler::QueryRequestHandler());
  handler[pkgmgr_common::ReqType::WRITE_QUERY].reset(
      new request_handler::QueryRequestHandler());
  handler[pkgmgr_common::ReqType::COMMAND].reset(
      new request_handler::CommandRequestHandler());
  handler[pkgmgr_common::ReqType::CREATE_DB].reset(
      new request_handler::CreateDBRequestHandler());
  handler[pkgmgr_common::ReqType::CREATE_CACHE].reset(
      new request_handler::CreateCacheRequestHandler());
  handler[pkgmgr_common::ReqType::REMOVE_ALL_CACHE].reset(
      new request_handler::RemoveAllCacheRequestHandler());
}

std::shared_ptr<request_handler::AbstractRequestHandler>
    RequestHandlerFactory::GetRequestHandler(pkgmgr_common::ReqType type) {
  if (type <= pkgmgr_common::ReqType::REQ_TYPE_NONE ||
      type >= pkgmgr_common::ReqType::MAX)
    return nullptr;

  return handler[type];
}

}  // namespace pkgmgr_server
