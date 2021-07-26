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

#include "ready_checker.hh"

#include <utility>

#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"

#undef LOG_TAG
#define LOG_TAG "PKGMGR_INFO"

namespace pkgmgr_common {

gboolean ReadyChecker::OnReceiveEvent(GIOChannel* channel, GIOCondition cond,
    gpointer user_data) {
  char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
  char* ptr;
  ssize_t len;
  struct inotify_event* event;
  auto ready_checker = reinterpret_cast<ReadyChecker*>(user_data);
  int fd = g_io_channel_unix_get_fd(channel);

  while ((len = read(fd, buf, sizeof(buf))) > 0) {
    for (ptr = buf; ptr < buf + len;
         ptr += sizeof(struct inotify_event) + event->len) {
      event = reinterpret_cast<struct inotify_event*>(ptr);
      char* nptr = ptr + sizeof(struct inotify_event) + event->len;
      if (nptr > buf + len)
        break;

      if (!event->len)
        continue;

      if (!(event->mask & IN_CREATE) ||
          ready_checker->ready_file_ != event->name)
        continue;

      LOG(INFO) << "server is ready : " <<  ready_checker->ready_file_;
      ready_checker->ready_ = true;
      ready_checker->Dispose();
      return G_SOURCE_CONTINUE;
    }
  }

  return G_SOURCE_CONTINUE;
}

ReadyChecker::ReadyChecker(const std::string& ready_path) {
  if (access(ready_path.c_str(), F_OK) == 0) {
    ready_ = true;
    disposed_ = true;
    return;
  }

  auto it = ready_path.find_last_of("/");
  if (it == ready_path.npos) {
    LOG(ERROR) << "Invalid path: " << ready_path;
    disposed_ = true;
    return;
  }

  fd_ = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
  if (fd_ == -1) {
    LOG(ERROR) << "Failed to inotify_init. errno: " << errno;
    disposed_ = true;
    return;
  }

  ready_path_ = ready_path.substr(0, it);
  ready_file_ = ready_path.substr(it + 1);
  wd_ = inotify_add_watch(fd_, ready_path_.c_str(), IN_CREATE);
  if (wd_ == -1) {
    LOG(ERROR) << "Failed to inotify_add_watch. errno: " << errno;
    Dispose();
    return;
  }

  channel_ = g_io_channel_unix_new(fd_);
  if (channel_ == nullptr) {
    LOG(ERROR) << "Failed to create GIO channel";
    Dispose();
    return;
  }

  tag_ = g_io_add_watch(channel_, G_IO_IN, OnReceiveEvent, this);
  if (tag_ == 0) {
    LOG(ERROR) << "Failed to add watch";
    Dispose();
    return;
  }

  disposed_ = false;
}

ReadyChecker::~ReadyChecker() {
  Dispose();
}

bool ReadyChecker::IsReady() const {
  return ready_;
}

void ReadyChecker::Dispose() {
  if (disposed_)
    return;

  if (tag_) {
    g_source_remove(tag_);
    tag_ = 0;
  }

  if (channel_ != nullptr) {
    g_io_channel_unref(channel_);
    channel_ = nullptr;
  }

  if (wd_ > 0) {
    inotify_rm_watch(fd_, wd_);
    wd_ = 0;
  }

  if (fd_ > 0) {
    close(fd_);
    fd_ = 0;
  }

  disposed_ = true;
}

}  // namespace pkgmgr_common
