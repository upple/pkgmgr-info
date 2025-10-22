/*
 * Copyright (c) 2023 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "db_change_observer.hh"

#include <tzplatform_config.h>

#include <utility>

#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"
#include "utils/logging.hh"

#undef LOG_TAG
#define LOG_TAG "PKGMGR_INFO"

namespace {

uid_t GetGlobalUID() {
  const static uid_t globaluser_uid = tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);
  return globaluser_uid;
}

}  // namespace

namespace pkgmgr_common {

DbChangeObserver& DbChangeObserver::GetInst() {
  static DbChangeObserver inst;

  return inst;
}

gboolean DbChangeObserver::OnReceiveEvent(GIOChannel* channel,
                                          GIOCondition cond,
                                          gpointer user_data) {
  LOG(WARNING) << "db changed event occured";
  char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
  auto db_change = reinterpret_cast<DbChangeObserver*>(user_data);
  int fd = g_io_channel_unix_get_fd(channel);

  while (read(fd, buf, sizeof(buf)) > 0)
    ;

  std::unique_lock<std::shared_mutex> u(db_change->lock_);
  if (!db_change->changed_) {
    db_change->changed_ = true;
    if (db_change->listener_) db_change->listener_->OnDbChanged();
  }

  return G_SOURCE_CONTINUE;
}

DbChangeObserver::DbChangeObserver() {
  std::unique_lock<std::shared_mutex> u(lock_);
  SetGlobalParserDbPath();
}

DbChangeObserver::~DbChangeObserver() {
  std::unique_lock<std::shared_mutex> u(lock_);
  Dispose();
}

bool DbChangeObserver::Listen() {
  std::unique_lock<std::shared_mutex> u(lock_);

  if (!disposed_) return true;

  if (global_parser_db_path_.empty()) {
    if (!SetGlobalParserDbPath()) {
      LOG(ERROR) << "Fail to Set GlobalParserDbPath";
      return false;
    }
  }

  disposed_ = false;

  fd_ = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
  if (fd_ == -1) {
    LOG(ERROR) << "Failed to inotify_init. errno: " << errno;
    Dispose();
    return false;
  }

  wd_ = inotify_add_watch(fd_, global_parser_db_path_.c_str(), IN_MODIFY);
  if (wd_ == -1) {
    LOG(ERROR) << "Failed to inotify_add_watch. errno: " << errno;
    Dispose();
    return false;
  }

  channel_ = g_io_channel_unix_new(fd_);
  if (channel_ == nullptr) {
    LOG(ERROR) << "Failed to create GIO channel";
    Dispose();
    return false;
  }

  tag_ =
      g_io_add_watch(channel_, (GIOCondition)(G_IO_IN), OnReceiveEvent, this);
  if (tag_ == 0) {
    LOG(ERROR) << "Failed to add watch";
    Dispose();
    return false;
  }

  changed_ = false;
  disposed_ = false;

  return true;
}

void DbChangeObserver::StopListening() {
  std::unique_lock<std::shared_mutex> u(lock_);

  Dispose();
}

bool DbChangeObserver::IsChanged() {
  std::shared_lock<std::shared_mutex> s(lock_);
  return changed_;
}

void DbChangeObserver::SetChanged(bool changed) {
  std::unique_lock<std::shared_mutex> s(lock_);
  changed_ = changed;
}

void DbChangeObserver::Dispose() {
  if (disposed_) return;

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

bool DbChangeObserver::GetDisposed() {
  std::shared_lock<std::shared_mutex> s(lock_);

  return disposed_;
}

bool DbChangeObserver::SetGlobalParserDbPath() {
  char* tmp_path = getUserPkgParserDBPathUID(GetGlobalUID());
  if (tmp_path == nullptr) {
    LOG(ERROR) << "Fail to global parser db";
    return false;
  }
  global_parser_db_path_ = tmp_path;
  free(tmp_path);
  return true;
}

void DbChangeObserver::RegisterEvent(IEvent* listener) {
  std::unique_lock<std::shared_mutex> s(lock_);
  listener_ = listener;
}

void DbChangeObserver::UnRegisterEvent() {
  std::unique_lock<std::shared_mutex> s(lock_);
  listener_ = nullptr;
}

}  // namespace pkgmgr_common
