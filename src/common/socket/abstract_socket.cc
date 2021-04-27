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
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "pkgmgrinfo_debug.h"
#include "abstract_socket.hh"

namespace pkgmgr_common {
namespace socket {

AbstractSocket::AbstractSocket(std::string path)
    : path_(std::move(path)), fd_(-1), pid_(-1), uid_(-1), addr_{} {}

AbstractSocket::AbstractSocket(int fd) : fd_(fd), pid_(-1), uid_(-1), addr_{} {}

AbstractSocket::~AbstractSocket() {
  Disconnect();
}

int AbstractSocket::SendData(const void* buf, unsigned int size) {
  auto buffer = static_cast<const unsigned char*>(buf);
  unsigned int left = size;
  while (left) {
    ssize_t send_byte = send(fd_, buffer, left, MSG_NOSIGNAL);
    if (send_byte < 0) {
      LOGE("send() is failed. fd(%d), errno(%d)", fd_, errno);
      return -ECOMM;
    }

    left -= send_byte;
    buffer += send_byte;
  }

  return 0;
}

int AbstractSocket::ReceiveData(void* buf, unsigned int size) {
  bool is_blocking = true;
  if (fcntl(fd_, F_GETFL, 0) & O_NONBLOCK) is_blocking = false;

  auto buffer = static_cast<unsigned char*>(buf);
  unsigned int left = size;
  while (left) {
    ssize_t recv_byte = recv(fd_, buffer, left, 0);
    if (recv_byte == 0) {
      LOGW("Socket was disconnected. fd(%d), errno(%d)", fd_, errno);
      return -errno;
    } else if (recv_byte < 0) {
      if (errno == EINTR) {
        continue;
      } else if (errno == EAGAIN) {
        if (is_blocking) {
          LOGE("Timed out. fd(%d), errno(%d)", fd_, errno);
          return -errno;
        }

        continue;
      }

      LOGE("recv() is failed. fd(%d), errno(%d)", fd_, errno);
      return -ECOMM;
    }

    left -= recv_byte;
    buffer += recv_byte;
  }

  return 0;
}

int AbstractSocket::GetFd() { return fd_; }

std::string AbstractSocket::GetPath() { return path_; }

pid_t AbstractSocket::GetPID() { return pid_; }

uid_t AbstractSocket::GetUID() { return uid_; }

void AbstractSocket::SetOption() {
  int size = 2048;
  int ret = setsockopt(fd_, SOL_SOCKET, SO_SNDBUF, &size, sizeof(size));
  if (ret < 0) {
    LOGE("setsockopt() is failed. fd(%d), errno(%d)", fd_, errno);
    return;
  }

  ret = setsockopt(fd_, SOL_SOCKET, SO_RCVBUF, &size, sizeof(size));
  if (ret < 0) LOGE("setsockopt() is failed. fd(%d), errno(%d)", fd_, errno);
}

int AbstractSocket::Create() {
  if (fd_ != -1) return 0;
  fd_ = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  if (fd_ < 0) {
    LOGE("socket() is failed. errno(%d)", errno);
    return fd_;
  }

  addr_.sun_family = AF_UNIX;
  snprintf(addr_.sun_path, sizeof(addr_.sun_path), "%s", path_.c_str());
  SetOption();
  GetFdInfo();
  return 0;
}

void AbstractSocket::GetFdInfo() {
  int r;
  struct ucred cred = {};
  socklen_t len = sizeof(cred);

  r = getsockopt(fd_, SOL_SOCKET, SO_PEERCRED, &cred, &len);
  if (r < 0) {
    LOGE("getsockopt has failed, errno[%d]", errno);
    return;
  }

  pid_ = cred.pid;
  uid_ = cred.uid;
}
void AbstractSocket::Disconnect() {
  if (fd_ > 0)
    close(fd_);

  fd_ = -1;
}

}  // namespace socket
}  // namespace pkgmgr_common
