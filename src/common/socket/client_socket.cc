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

#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>

#include <algorithm>
#include <string>

#include "client_socket.hh"

namespace pkgmgr_common {
namespace socket {

ClientSocket::ClientSocket(std::string path) : AbstractSocket(std::move(path)) {
  /* TODO implement code */
}

ClientSocket::ClientSocket(int fd) : AbstractSocket(fd) {
  /* TODO implement code */
}

ClientSocket::~ClientSocket() { /* TODO implement code */ }

int ClientSocket::Connect() {
  /* TODO implement code */
  return 0;
}

}  // namespace socket
}  // namespace pkgmgr_common
