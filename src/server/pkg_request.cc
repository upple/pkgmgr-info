/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "pkg_request.hh"

#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"

namespace pkgmgr_server {

PkgRequest::PkgRequest()
    : request_type_(pkgmgr_common::REQ_TYPE_NONE), data_size_(-1),
        privilege_checked_(false), sender_tid_(0) {}

PkgRequest::PkgRequest(int fd)
    : request_type_(pkgmgr_common::REQ_TYPE_NONE), data_size_(-1),
        privilege_checked_(false), sender_tid_(0) {
  socket_ = std::unique_ptr<pkgmgr_common::socket::DataSocket>(
      new (std::nothrow) pkgmgr_common::socket::DataSocket(fd));
  if (socket_ == nullptr)
    LOG(ERROR) << "Out of memory";
}

PkgRequest::~PkgRequest() {
  free(data_);
}

const unsigned char* PkgRequest::GetData() {
  return data_;
}

size_t PkgRequest::GetSize() {
  return data_size_;
}

int PkgRequest::GetFd() {
  return socket_->GetFd();
}

pid_t PkgRequest::GetSenderPID() {
  return socket_->GetPID();
}

pid_t PkgRequest::GetSenderTID() {
  return sender_tid_;
}

uid_t PkgRequest::GetSenderUID() {
  return socket_->GetUID();
}

pkgmgr_common::ReqType PkgRequest::GetRequestType() {
  return request_type_;
}

bool PkgRequest::ReceiveData() {
  int ret = socket_->ReceiveData(&request_type_, sizeof(request_type_));
  if (ret < 0 || request_type_ == pkgmgr_common::REQ_TYPE_NONE) {
    LOG(ERROR) << "Failed to ReceiveData";
    return false;
  }
  ret = socket_->ReceiveData(&sender_tid_, sizeof(sender_tid_));
  if (ret < 0) {
    LOG(ERROR) << "Failed to ReceiveData";
    request_type_ = pkgmgr_common::REQ_TYPE_NONE;
    return false;
  }
  ret = socket_->ReceiveData(&data_size_, sizeof(data_size_));
  if (ret < 0) {
    LOG(ERROR) << "Failed to ReceiveData";
    request_type_ = pkgmgr_common::REQ_TYPE_NONE;
    return false;
  }
  if (data_size_ <= 0) {
    LOG(ERROR) << "Invalid data";
    request_type_ = pkgmgr_common::REQ_TYPE_NONE;
    return false;
  }

  data_ = static_cast<unsigned char*>(malloc(data_size_));
  if (data_ == nullptr) {
    LOG(ERROR) << "Out of memory";
    request_type_ = pkgmgr_common::REQ_TYPE_NONE;
    return false;
  }
  ret = socket_->ReceiveData(reinterpret_cast<void*>(data_), data_size_);
  if (ret < 0) {
    LOG(ERROR) << "Failed to ReceiveData";
    free(data_);
    data_ = nullptr;
    request_type_ = pkgmgr_common::REQ_TYPE_NONE;
    return false;
  }

  return true;
}

bool PkgRequest::SendData(const tizen_base::Parcel& parcel) {
  auto* raw = parcel.GetData();
  size_t size = parcel.GetDataSize();
  if (socket_->SendData(&size, sizeof(size)) < 0)
    return false;

  return (socket_->SendData(raw, size) == 0);
}

bool PkgRequest::GetPrivilegeChecked() {
  return privilege_checked_;
}

void PkgRequest::SetPrivilegeChecked(bool checked) {
  privilege_checked_ = checked;
}

unsigned char* PkgRequest::DetachData() {
  unsigned char* data = data_;
  data_ = nullptr;
  return data;
}

}  // namespace pkgmgr_server
