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

#include <fcntl.h>
#include <string.h>
#include <systemd/sd-daemon.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>

#include "debug.h"
#include "server_socket.hh"

namespace pkgmgr_common {
namespace socket {

ServerSocket::ServerSocket(std::string path) : AbstractSocket(std::move(path)) {
  int n = sd_listen_fds(0);

  for (int i = SD_LISTEN_FDS_START; i < SD_LISTEN_FDS_START + n; ++i) {
    if (sd_is_socket_unix(i, SOCK_STREAM, 1, path_.c_str(), 0) > 0) {
      fd_ = i;
      break;
    }
  }

  if (fd_ == -1) {
    if (Create() < 0) {
      LOGE("Fail to create server socket. errno(%d)", errno);
      return;
    }

    addr_.sun_family = AF_UNIX;
    strncpy(addr_.sun_path, path_.c_str(), sizeof(addr_.sun_path));
    if (access(path_.c_str(), F_OK) == 0) {
      LOGW("socket(%s) is already used", path_.c_str());
      unlink(path_.c_str());
    }

    if (Bind() < 0) {
      LOGE("Fail to Bind server socket. errno(%d)", errno);
      return;
    }
    if (Listen() < 0) {
      LOGE("Fail to Listen server socket. errno(%d)", errno);
      return;
    }
  }

  int flag = fcntl(fd_, F_GETFL, 0);
  fcntl(fd_, F_SETFL, flag | O_NONBLOCK);
  LOGD("Server socket is created(%s)", path_.c_str());
}

ServerSocket::~ServerSocket() { Destroy(); }

int ServerSocket::Bind() {
  return bind(fd_, reinterpret_cast<struct sockaddr*>(&addr_), sizeof(addr_));
}

int ServerSocket::Listen() { return listen(fd_, 128); }

int ServerSocket::Accept() {
  int client_fd = accept(fd_, nullptr, nullptr);
  return client_fd;
}

}  // namespace socket
}  // namespace pkgmgr_common
