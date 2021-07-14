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

#include "server_socket.hh"

#include <fcntl.h>
#include <string.h>
#include <systemd/sd-daemon.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>

#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"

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
      LOG(ERROR) << "Fail to create server socket. errno: " << errno;
      return;
    }

    addr_.sun_family = AF_UNIX;
    snprintf(addr_.sun_path, sizeof(addr_.sun_path), "%s", path_.c_str());
    if (access(path_.c_str(), F_OK) == 0) {
      LOG(WARNING) << "socket is already used : " << path_;
      unlink(path_.c_str());
    }

    if (Bind() < 0) {
      LOG(ERROR) << "Fail to Bind server socket. errno: " <<  errno;
      return;
    }
    if (Listen() < 0) {
      LOG(ERROR) << "Fail to Listen server socket. errno: " <<  errno;
      return;
    }
  }

  int flag = fcntl(fd_, F_GETFL, 0);
  fcntl(fd_, F_SETFL, flag | O_NONBLOCK);
  LOG(DEBUG) << "Server socket is created: " << path_;
}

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
