// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "pkginfo_client.hh"

#include <dlfcn.h>

#include <parcel.hh>
#include <vconf.h>

#include <string>

#include "parcelable_factory.hh"

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

#define LIBPKGMGR_INFO "/usr/lib/libpkgmgr-info-server.so.0"
#define DIRECT_ACCESS_FUNC "_request_handler_direct_access"

namespace pkgmgr_client {

constexpr const char SOCK_PATH[] = "/run/pkgmgr-info-server";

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

PkgInfoClient::~PkgInfoClient() {
  if (socket_ != nullptr)
    socket_->Disconnect();
}

bool PkgInfoClient::SendRequest() {
  if (socket_ == nullptr) {
    LOGE("Socket is not ready");
    return false;
  }

  // CREATE_DB request type need to be executed directly by the caller
  if (req_type_ == pkgmgr_common::ReqType::CREATE_DB) {
    is_offline_ = true;
    return RequestHandlerDirectAccess();
  }

  if (!socket_->Connect()) {
    LOGE("Failed to connect client socket, try to direct access");
    socket_->Disconnect();
    is_offline_ = true;
    return RequestHandlerDirectAccess();
  }

  if (socket_->SendData(&req_type_, sizeof(req_type_)) != 0) {
    LOGE("fail to send data");
    socket_->Disconnect();
    return false;
  }

  tizen_base::Parcel p;
  p.WriteParcelable(*parcel_.get());
  const auto& raw = p.GetRaw();
  int len = raw.size();

  if (socket_->SendData(&len, sizeof(len)) != 0) {
    LOGE("fail to send data");
    socket_->Disconnect();
    return false;
  }

  if (socket_->SendData(&raw[0], len) != 0) {
    LOGE("Fail to send data");
    socket_->Disconnect();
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
    socket_->Disconnect();
    return nullptr;
  }

  unsigned char* raw = new (std::nothrow) unsigned char[len];
  if (raw == nullptr) {
    LOGE("Out of memory");
    socket_->Disconnect();
    return nullptr;
  }

  if (socket_->ReceiveData(raw, len) != 0) {
    LOGE("Fail to receive data");
    socket_->Disconnect();
    delete[] raw;
    return nullptr;
  }
  socket_->Disconnect();

  auto res = pkgmgr_common::parcel::ParcelableFactory::GetInst().CreateParcel(
      raw, len);
  delete[] raw;

  return res;
}

bool PkgInfoClient::RequestHandlerDirectAccess() {
  tizen_base::Parcel p;
  p.WriteParcelable(*parcel_.get());
  std::vector<uint8_t> raw = p.GetRaw();
  std::unique_ptr<char, decltype(std::free)*> locale(
      _get_system_locale(), std::free);
  if (locale.get() == nullptr)
    return false;

  static void* handle = nullptr;
  static void* (*dl_func)(int, unsigned char*, int, const char *);

  if (handle == nullptr) {
    handle = dlopen(LIBPKGMGR_INFO, RTLD_LOCAL | RTLD_LAZY);
    if (!handle) {
      LOGE("Failed to open library: %s (%s)", LIBPKGMGR_INFO, dlerror());
      return false;
    }
    dl_func = reinterpret_cast<void* (*)(int, unsigned char*, int, const char *)>(
        dlsym(handle, DIRECT_ACCESS_FUNC));
    if (dl_func == nullptr) {
      LOGE("cannot find %s symbol in (%s)", DIRECT_ACCESS_FUNC, LIBPKGMGR_INFO);
      dlclose(handle);
      handle = nullptr;
      return false;
    }
  }

  result_parcel_.reset(
      reinterpret_cast<pkgmgr_common::parcel::AbstractParcelable *>(
          dl_func(req_type_, &raw[0], raw.size(), locale.get())));

  return true;
}

}  // namespace pkgmgr_client
