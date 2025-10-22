/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd.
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

#include "request_handler_direct_access.h"

#include "command_request_handler.hh"
#include "common/parcel/parcelable_factory.hh"
#include "create_db_request_handler.hh"
#include "get_appinfo_request_handler.hh"
#include "get_cert_request_handler.hh"
#include "get_depinfo_request_handler.hh"
#include "get_pkginfo_request_handler.hh"
#include "pkgmgrinfo_debug.h"
#include "query_request_handler.hh"
#include "set_cert_request_handler.hh"
#include "set_pkginfo_request_handler.hh"
#include "utils/logging.hh"

#ifdef EXPORT_API
#undef EXPORT_API
#endif
#define EXPORT_API __attribute__((visibility("default")))

extern "C" EXPORT_API void* _request_handler_direct_access(int req_type,
                                                           unsigned char* data,
                                                           int size,
                                                           const char* locale) {
  if (data == nullptr || size < 0 || locale == nullptr) {
    LOG(ERROR) << "Invalid parameter";
    return nullptr;
  }

  std::unique_ptr<pkgmgr_server::request_handler::AbstractRequestHandler>
      handler;
  switch (req_type) {
    case pkgmgr_common::ReqType::GET_PKG_INFO:
      handler.reset(
          new pkgmgr_server::request_handler::GetPkginfoRequestHandler());
      break;
    case pkgmgr_common::ReqType::GET_APP_INFO:
      handler.reset(
          new pkgmgr_server::request_handler::GetAppinfoRequestHandler());
      break;
    case pkgmgr_common::ReqType::SET_PKG_INFO:
      handler.reset(
          new pkgmgr_server::request_handler::SetPkginfoRequestHandler(true));
      break;
    case pkgmgr_common::ReqType::SET_CERT_INFO:
      handler.reset(
          new pkgmgr_server::request_handler::SetCertRequestHandler(true));
      break;
    case pkgmgr_common::ReqType::GET_CERT_INFO:
      handler.reset(
          new pkgmgr_server::request_handler::GetCertRequestHandler());
      break;
    case pkgmgr_common::ReqType::GET_PKG_DEP_INFO:
      handler.reset(
          new pkgmgr_server::request_handler::GetDepinfoRequestHandler());
      break;
    case pkgmgr_common::ReqType::READ_QUERY:
      handler.reset(new pkgmgr_server::request_handler::QueryRequestHandler());
      break;
    case pkgmgr_common::ReqType::WRITE_QUERY:
      handler.reset(new pkgmgr_server::request_handler::QueryRequestHandler());
      break;
    case pkgmgr_common::ReqType::COMMAND:
      handler.reset(
          new pkgmgr_server::request_handler::CommandRequestHandler());
      break;
    case pkgmgr_common::ReqType::CREATE_DB:
      handler.reset(
          new pkgmgr_server::request_handler::CreateDBRequestHandler());
      break;
    default:
      handler.reset(nullptr);
      break;
  }

  if (handler == nullptr) {
    LOG(ERROR) << "Can't reset handler with type : " << req_type;
    free(data);
    return nullptr;
  }

  if (!handler->HandleRequest(data, size, locale)) {
    LOG(ERROR) << "Failed to handle request";
    return nullptr;
  }

  size_t len = 0;
  uint8_t* raw = handler->ExtractResult().Detach(&len);
  if (len == 0) {
    LOG(ERROR) << "Fail to extract result";
    return nullptr;
  }

  return pkgmgr_common::parcel::ParcelableFactory::GetInst()
      .CreateParcel(raw, len)
      .release();
}
