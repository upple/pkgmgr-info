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

#include "abstract_socket.hh"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_extension.h"

namespace pkgmgr_common {
namespace socket {

AbstractSocket::AbstractSocket(std::string path)
    : path_(std::move(path)), fd_(-1), addr_{} {}

AbstractSocket::AbstractSocket(int fd) : fd_(fd), addr_{} {
  GetFdInfo();
}

AbstractSocket::~AbstractSocket() {
  Disconnect();
}

int AbstractSocket::SendData(const void* buf, unsigned int size) {
  auto buffer = static_cast<const unsigned char*>(buf);
  unsigned int left = size;

  while (left) {
    ssize_t send_byte = send(fd_, buffer, left, MSG_NOSIGNAL);
    if (send_byte < 0) {
      LOG(ERROR) << "send() is failed. fd: " << fd_ << ", errno:" << errno;
      return -ECOMM;
    }

    left -= send_byte;
    buffer += send_byte;
  }

  return 0;
}

int AbstractSocket::ReceiveData(void* buf, unsigned int size) {
  bool is_blocking = true;
  int retry_count = 20;
  int block_retry_count = 5;

  if (fcntl(fd_, F_GETFL, 0) & O_NONBLOCK)
    is_blocking = false;

  auto buffer = static_cast<unsigned char*>(buf);
  unsigned int left = size;
  while (left) {
    ssize_t recv_byte = recv(fd_, buffer, left, 0);
    if (recv_byte == 0) {
      int err = errno;
      LOG(WARNING) << "Socket was disconnected. fd: " << fd_
          << ", errno: " << err;
      return -err;
    } else if (recv_byte < 0) {
      if (errno == EINTR) {
        LOG(WARNING) << "Interrupt occuered, try to receive data continue";
        continue;
      } else if (errno == EAGAIN) {
        if (is_blocking) {
          LOG(ERROR) << "Timed out. fd: " << fd_ << ", errno: " << EAGAIN
              << " remaining retry count : " << block_retry_count;
          if (block_retry_count > 0) {
            block_retry_count--;
            continue;
          }
          return -EAGAIN;
        }

        if (retry_count > 0) {
          LOG(WARNING) << "Fail to receive data from "
              << "non-blocking socket retry count : " << retry_count
              << " left byte : " << left << " receive byte : " << recv_byte;
          usleep(100 * 1000);
          retry_count--;
          continue;
        }
      }

      LOG(ERROR) << "recv() is failed. fd: " << fd_ << ", errno: " << errno;
      return -ECOMM;
    }

    left -= recv_byte;
    buffer += recv_byte;
  }

  return 0;
}

int AbstractSocket::GetFd() {
  return fd_;
}

std::string AbstractSocket::GetPath() {
  return path_;
}

pid_t AbstractSocket::GetPID() {
  return pid_;
}

uid_t AbstractSocket::GetUID() {
  return uid_;
}

void AbstractSocket::SetOption() {
  int size = 2048;
  int ret = setsockopt(fd_, SOL_SOCKET, SO_SNDBUF, &size, sizeof(size));

  if (ret < 0) {
    LOG(ERROR) << "setsockopt() is failed. fd: " << fd_
        << ", errno: " << errno;
    return;
  }

  ret = setsockopt(fd_, SOL_SOCKET, SO_RCVBUF, &size, sizeof(size));
  if (ret < 0)
    LOG(ERROR) << "setsockopt() is failed. fd: " << fd_
        << ", errno: " << errno;
}

int AbstractSocket::Create() {
  if (fd_ != -1)
    return 0;

  fd_ = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  if (fd_ < 0) {
    LOG(ERROR) << "socket() is failed. errno: " << errno;
    return fd_;
  }

  addr_.sun_family = AF_UNIX;
  // abstract namespace socket address should start with null character.
  addr_.sun_path[0] = '\0';
  snprintf(addr_.sun_path + 1, sizeof(addr_.sun_path) - 1, "%s", path_.c_str());
  SetOption();
  GetFdInfo();
  return 0;
}

void AbstractSocket::GetFdInfo() {
  int r;
  struct ucred cred = {};
  socklen_t len = static_cast<socklen_t>(sizeof(struct ucred));

  r = getsockopt(fd_, SOL_SOCKET, SO_PEERCRED, &cred, &len);
  if (r < 0) {
    LOG(ERROR) << "getsockopt has failed, errno: " << errno;
    return;
  }

  pid_ = cred.pid;
  uid_ = pkgmgrinfo_get_app_owner_uid_by_pid(cred.pid, cred.uid);
}

void AbstractSocket::Disconnect() {
  if (fd_ > 0)
    close(fd_);

  fd_ = -1;
}

}  // namespace socket
}  // namespace pkgmgr_common
