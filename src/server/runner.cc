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

#include <glib-unix.h>
#include <vconf.h>

#include <string>

#include "pkg_request.hh"
#include "runner.hh"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

namespace pkgmgr_server {

static const std::string SOCK_PATH = "/run/pkgmgr-info-server";

Runner::Runner(int thread_num) : sid_(-1) {
  if (thread_num > static_cast<int>(std::thread::hardware_concurrency()))
    thread_num_ = static_cast<int>(std::thread::hardware_concurrency());
  else
    thread_num_ = thread_num;

  server_ = std::make_unique<pkgmgr_common::socket::ServerSocket>(SOCK_PATH);
  thread_pool_ = std::make_unique<WorkerThread>(thread_num_);
  sid_ = g_unix_fd_add(server_->GetFd(), G_IO_IN, OnReceiveRequest, this);
  vconf_notify_key_changed(VCONFKEY_LANGSET, OnLanguageChange, this);
  std::unique_ptr<char, decltype(std::free)*> locale(
      _get_system_locale(), std::free);
  if (locale.get() == nullptr)
    return;

  thread_pool_->SetLocale(locale.get());
  LOGI("Start Runner");
}

Runner::~Runner() {
  g_source_remove(sid_);
  vconf_ignore_key_changed(VCONFKEY_LANGSET, OnLanguageChange);
}

int Runner::FdErrorHandler(int fd, GIOCondition cond, void* user_data) {
  auto runner = static_cast<Runner*>(user_data);
  if (static_cast<int>(cond) & (G_IO_ERR | G_IO_HUP)) {
    auto it = runner->sid_map_.find(fd);
    if (it != runner->sid_map_.end()) {
      LOGW("Socket disconnect. fd(%d) condition(%d)",
          fd, static_cast<int>(cond));
      g_source_remove(it->second);
      runner->sid_map_.erase(it);
    }
    close(fd);
  }

  return G_SOURCE_CONTINUE;
}

int Runner::OnReceiveRequest(int fd, GIOCondition cond, void* user_data) {
  auto runner = static_cast<Runner*>(user_data);
  int client_fd = runner->server_->Accept();
  if (client_fd < 0) {
    LOGE("Failed to Accept. (%d)", client_fd);
    return G_SOURCE_CONTINUE;
  }

  auto condition = static_cast<GIOCondition>(G_IO_ERR | G_IO_HUP);
  int sid = g_unix_fd_add(client_fd, condition, FdErrorHandler, runner);
  runner->sid_map_[client_fd] = sid;
  runner->QueueRequest(client_fd);
  return G_SOURCE_CONTINUE;
}

void Runner::OnLanguageChange(keynode_t* key, void* user_data) {
  auto runner = static_cast<Runner*>(user_data);
  std::unique_ptr<char, decltype(std::free)*> locale(
      _get_system_locale(), std::free);
  if (locale.get() == nullptr)
    return;

  runner->thread_pool_->SetLocale(locale.get());
}

bool Runner::QueueRequest(int client_fd) {
  auto req = std::make_shared<PkgRequest>(client_fd);
  thread_pool_->PushQueue(req);
  return true;
}

}  // namespace pkgmgr_server
