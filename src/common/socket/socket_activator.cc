/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "socket_activator.hh"

#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>

#include "pkgmgrinfo_debug.h"
#include "ready_checker.hh"
#include "utils/logging.hh"

namespace pkgmgr_common {
namespace socket {

SocketActivator::SocketActivator(std::string path)
    : AbstractSocket(std::move(path)) {}

bool SocketActivator::Activate() {
  if (Create() != 0) {
    Disconnect();
    return false;
  }

  if (TryConnection() != 0) {
    Disconnect();
    return false;
  }

  Disconnect();
  return true;
}

int SocketActivator::TryConnection() {
  int flags = fcntl(fd_, F_GETFL, 0);

  if (fcntl(fd_, F_SETFL, flags | O_NONBLOCK) != 0) {
    LOG(ERROR) << "Failed to set flags: " << (flags | O_NONBLOCK)
               << " on fd: " << fd_ << ", errno: " << errno;
    return -1;
  }

  // +1 for '\0' prefix (abstract namespace socket)
  size_t len = offsetof(struct sockaddr_un, sun_path) + GetPath().length() + 1;
  int ret = connect(fd_, reinterpret_cast<struct sockaddr*>(&addr_), len);
  if (fcntl(fd_, F_SETFL, flags) != 0) {
    LOG(ERROR) << "Failed to set flags: " << flags << " on fd: " << fd_
               << ", errno: " << errno;
    return -1;
  }

  if (ret < 0) return -1;

  return 0;
}

void SocketActivator::ActivateServer() {
  constexpr static const char SOCK_PATH[] = "/run/pkgmgr-info-server";
  static bool done = false;
  if (done) return;

  if (ReadyChecker::IsServerReady()) {
    done = true;
    return;
  }

  auto sock = pkgmgr_common::socket::SocketActivator(SOCK_PATH);
  if (sock.Activate()) {
    LOGI("activation done");
    done = true;
  } else {
    LOGI("socket not ready");
  }

  return;
}

}  // namespace socket
}  // namespace pkgmgr_common
