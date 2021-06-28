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

#ifndef SERVER_PKG_REQUEST_HH_
#define SERVER_PKG_REQUEST_HH_

#include <memory>

#include <sys/types.h>

#include "data_socket.hh"
#include "request_type.hh"

namespace pkgmgr_server {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API PkgRequest {
 public:
  PkgRequest(int fd);
  ~PkgRequest();
  unsigned char* GetData();
  int GetSize();
  int GetFd();
  pid_t GetSenderPID();
  uid_t GetSenderUID();
  pkgmgr_common::ReqType GetRequestType();
  bool ReceiveData();
  bool SendData(unsigned char* data, int size);

 private:
  std::unique_ptr<pkgmgr_common::socket::DataSocket> socket_;
  unsigned char* data_ = nullptr;
  pkgmgr_common::ReqType request_type_;
  int data_size_;
};

}  // namespace pkgmgr_server

#endif  // SERVER_PKG_REQUEST_HH_
