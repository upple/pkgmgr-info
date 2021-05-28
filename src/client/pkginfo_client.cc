// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "pkginfo_client.hh"

#include <parcel.hh>
#include <vconf.h>

#include <string>

#include "parcelable_factory.hh"
#include "get_appinfo_request_handler.hh"
#include "get_cert_request_handler.hh"
#include "get_depinfo_request_handler.hh"
#include "get_pkginfo_request_handler.hh"
#include "query_request_handler.hh"
#include "set_cert_request_handler.hh"
#include "set_pkginfo_request_handler.hh"
#include "system_locale.hh"
#include "ready_checker.hh"
#include "pkgmgrinfo_debug.h"

namespace pkgmgr_client {

constexpr const char SOCK_PATH[] = "/run/pkgmgr-info-server";
constexpr const char SERVER_READY[] = "/run/.pkginfo_server_ready";

PkgInfoClient::PkgInfoClient(
    std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcel,
    uid_t uid, pkgmgr_common::ReqType req_type)
    : parcel_(parcel),
      result_parcel_(nullptr),
      uid_(uid),
      req_type_(req_type),
      is_offline_(false) {
  socket_ = std::make_unique<pkgmgr_common::socket::ClientSocket>(SOCK_PATH);
}

bool PkgInfoClient::SendRequest() {
  static pkgmgr_common::ReadyChecker check_server(SERVER_READY);
  if (socket_ == nullptr) {
    LOGE("Socket is not ready");
    return false;
  }

  if (!check_server.IsReady()) {
    LOGW("Server is not ready, try to direct access");
    is_offline_ = true;
    return RequestHandlerDirectAccess();
  }
  if (!socket_->Connect()) {
    LOGE("Failed to connect client socket, try to direct access");
    is_offline_ = true;
    return RequestHandlerDirectAccess();
  }

  if (socket_->SendData(&req_type_, sizeof(req_type_)) != 0) {
    LOGE("fail to send data");
    return false;
  }

  tizen_base::Parcel p;
  p.WriteParcelable(*parcel_.get());
  const auto& raw = p.GetRaw();
  int len = raw.size();

  if (socket_->SendData(&len, sizeof(len)) != 0) {
    LOGE("fail to send data");
    return false;
  }

  if (socket_->SendData(&raw[0], len) != 0) {
    LOGE("Fail to send data");
    return false;
  }

  return true;
}

std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable>
PkgInfoClient::GetResultParcel() {
  if (is_offline_)
    return result_parcel_;

  if (socket_ == nullptr) {
    LOGE("Socket is not ready");
    return nullptr;
  }
  int len = 0;
  if (socket_->ReceiveData(&len, sizeof(len)) != 0 || len <= 0) {
    LOGE("Fail to receive data");
    return nullptr;
  }

  unsigned char* raw = new (std::nothrow) unsigned char[len];
  if (raw == nullptr) {
    LOGE("Out of memory");
    return nullptr;
  }

  if (socket_->ReceiveData(raw, len) != 0) {
    LOGE("Fail to receive data");
    delete[] raw;
    return nullptr;
  }

  auto res = pkgmgr_common::parcel::ParcelableFactory::GetInst().CreateParcel(
      raw, len);
  delete[] raw;

  return res;
}

bool PkgInfoClient::RequestHandlerDirectAccess() {
  std::unique_ptr<pkgmgr_server::request_handler::AbstractRequestHandler>
      handler;
  switch (req_type_) {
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
          new pkgmgr_server::request_handler::SetPkginfoRequestHandler());
      break;
    case pkgmgr_common::ReqType::SET_CERT_INFO:
      handler.reset(
          new pkgmgr_server::request_handler::SetCertRequestHandler());
      break;
    case pkgmgr_common::ReqType::GET_CERT_INFO:
      handler.reset(
          new pkgmgr_server::request_handler::GetCertRequestHandler());
      break;
    case pkgmgr_common::ReqType::GET_PKG_DEP_INFO:
      handler.reset(
          new pkgmgr_server::request_handler::GetDepinfoRequestHandler());
      break;
    case pkgmgr_common::ReqType::QUERY:
      handler.reset(new pkgmgr_server::request_handler::QueryRequestHandler());
      break;
    default:
      handler.reset(nullptr);
      break;
  }

  if (handler == nullptr) {
    LOGE("Can't reset handler with type[%d]", req_type_);
    return false;
  }

  tizen_base::Parcel p;
  p.WriteParcelable(*parcel_.get());
  std::vector<uint8_t> raw = p.GetRaw();

  handler->HandleRequest(&raw[0], raw.size(),
      pkgmgr_common::SystemLocale::GetInst().Get());
  auto result = handler->ExtractResult();
  if (result.size() == 0)
    return true;

  result_parcel_.reset(pkgmgr_common::parcel::ParcelableFactory::GetInst()
      .CreateParcel(&result[0], result.size())
      .release());

  return true;
}

}  // namespace pkgmgr_client
