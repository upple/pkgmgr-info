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
#include "pkgmgrinfo_debug.h"

namespace pkgmgr_server {

PkgRequest::PkgRequest(int fd) : fd_(fd), data_size_(-1) {
  socket_ = std::unique_ptr<pkgmgr_common::socket::DataSocket>(
      new (std::nothrow) pkgmgr_common::socket::DataSocket(fd_));
  if (socket_ == nullptr) LOGE("Out of memory");
}

PkgRequest::~PkgRequest() {
  if (data_ != nullptr) delete[] data_;
}

unsigned char* PkgRequest::GetData() { return data_; }

int PkgRequest::GetSize() { return data_size_; }

bool PkgRequest::ReceiveData() {
  int ret = socket_->ReceiveData(&data_size_, sizeof(data_size_));
  if (ret < 0) {
    LOGE("Failed to ReceiveData");
    return false;
  }
  if (data_size_ < 0) {
    LOGE("Invalid data");
    data_size_ = -1;
    return false;
  }
  data_ = new (std::nothrow) unsigned char[data_size_];
  if (data_ == nullptr) {
    LOGE("Out of memory");
    data_size_ = -1;
    return false;
  }
  ret = socket_->ReceiveData((void*)data_, data_size_);
  if (ret < 0) {
    LOGE("Failed to ReceiveData");
    delete[] data_;
    data_ = nullptr;
    return false;
  }

  delete[] data_;
  data_ = nullptr;
  return true;
}

bool PkgRequest::SendData(unsigned char* data, int size) {
  return (socket_->SendData(data, size) < 0);
}

}  // namespace pkgmgr_server
