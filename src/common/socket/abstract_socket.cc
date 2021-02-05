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

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <unistd.h>

#include <algorithm>

#include "abstract_socket.hh"

namespace pkgmgr_common {
namespace socket {

AbstractSocket::AbstractSocket(std::string path)
    : path_(std::move(path)), fd_(-1) {
  Create();
}

AbstractSocket::AbstractSocket(int fd) : fd_(fd) {}

AbstractSocket::~AbstractSocket() {
  if (fd_ > 0) close(fd_);
}

int AbstractSocket::SendData(const void* buf, unsigned int size) {
  /* TODO implement code */
  return 0;
}

int AbstractSocket::ReceiveData(void* buf, unsigned int size) {
  /* TODO implement code */
  return 0;
}

int AbstractSocket::GetFd() { return fd_; }

std::string AbstractSocket::GetPath() { return path_; }

void AbstractSocket::SetOption() { /* TODO implement code */ }

int AbstractSocket::Create() {
  /* TODO implement code */
  return 0;
}

}  // namespace socket
}  // namespace pkgmgr_common
