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

#include <cynara-client-async.h>
#include <cynara-creds-socket.h>
#include <cynara-session.h>
#include <fcntl.h>
#include <glib-unix.h>
#include <stdlib.h>
#include <vconf.h>

#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

#include "pkg_request.hh"
#include "runner.hh"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

namespace pkgmgr_server {
namespace {

cynara_async* cynara = nullptr;
guint cynara_sid;
static const std::string SOCK_PATH = "/run/pkgmgr-info-server";
const char PRIVILEGE_PACKAGE_MANAGER_ADMIN[] = "http://tizen.org/privilege/packagemanager.admin";
std::unordered_map<std::string, std::shared_ptr<PkgRequest>> req_map;
std::unordered_map<cynara_check_id, std::shared_ptr<PkgRequest>> cynara_id_map;

/* cynara methods */
std::vector<std::string> GetPrivileges(pkgmgr_common::ReqType type) {
  std::vector<std::string> ret;
  if (type == pkgmgr_common::SET_CERT_INFO) {
    ret.emplace_back(PRIVILEGE_PACKAGE_MANAGER_ADMIN);
  } else if (type == pkgmgr_common::SET_PKG_INFO) {
    ret.emplace_back(PRIVILEGE_PACKAGE_MANAGER_ADMIN);
  }

  return ret;
}

void ReplyCb(cynara_check_id id, cynara_async_call_cause cause,
    int resp, void* data) {
  auto runner = static_cast<Runner*>(data);
  switch (cause) {
  case CYNARA_CALL_CAUSE_ANSWER:
    if (resp == CYNARA_API_ACCESS_ALLOWED) {
      auto it = cynara_id_map.find(id);
      if (it == cynara_id_map.end()) {
        LOGE("Invalid request");
        break;
      }
      LOGD("Allowed request");
      runner->QueueRequest(it->second);
      cynara_id_map.erase(it);
    }
    break;
  case CYNARA_CALL_CAUSE_CANCEL:
  case CYNARA_CALL_CAUSE_FINISH:
  case CYNARA_CALL_CAUSE_SERVICE_NOT_AVAILABLE:
  default:
    LOGE("Cynara: resp: not answer");
    break;
  }
}

gboolean ProcessCb(gint fd, GIOCondition cond, gpointer data) {
  if (cond & (G_IO_ERR | G_IO_HUP | G_IO_NVAL)) {
    cynara_sid = 0;
    return G_SOURCE_REMOVE;
  }

  int ret = cynara_async_process(cynara);
  if (ret != CYNARA_API_SUCCESS)
    LOGE("process error %d", ret);

  return G_SOURCE_CONTINUE;
}

void StatusCb(int old_fd, int new_fd, cynara_async_status status, void* data) {
  if (old_fd != -1) {
    if (cynara_sid) {
      g_source_remove(cynara_sid);
      cynara_sid = 0;
    }
  }
  if (new_fd != -1) {
    auto cond = G_IO_IN | G_IO_ERR | G_IO_HUP | G_IO_NVAL;
    if (status == CYNARA_STATUS_FOR_RW)
      cond |= G_IO_OUT;

    cynara_sid = g_unix_fd_add(new_fd, static_cast<GIOCondition>(cond),
        ProcessCb, data);
  }
}

void CheckPrivilege(Runner* runner,
    const std::shared_ptr<PkgRequest>& req,
    const std::vector<std::string>& privileges) {
  if (privileges.empty() || req->GetSenderUID() < REGULAR_USER) {
    LOGD("Allowed request");
    runner->QueueRequest(req);
    return;
  }

  int ret;
  if (cynara == nullptr) {
    ret = cynara_async_initialize(&cynara, NULL, StatusCb, nullptr);
    if (ret != CYNARA_API_SUCCESS) {
      LOGE("Failed to initialize cynara");
      return;
    }
  }
  char* smack_label;
  ret = cynara_creds_socket_get_client(req->GetFd(), CLIENT_METHOD_SMACK,
      &smack_label);
  if (ret != CYNARA_API_SUCCESS) {
    LOGE("Failed to get smack label");
    return;
  }
  std::unique_ptr<char, decltype(std::free)*> lblPtr(smack_label, std::free);
  char* session = cynara_session_from_pid(req->GetSenderPID());
  if (session == nullptr) {
    LOGE("Failed to get client session (pid:%d)", req->GetSenderPID());
    return;
  }
  std::unique_ptr<char, decltype(std::free)*> sessPtr(session, std::free);
  cynara_check_id id;
  bool check = false;
  for (auto& priv : privileges) {
    ret = cynara_async_create_request(cynara, smack_label, session,
        std::to_string(req->GetSenderUID()).c_str(), priv.c_str(),
        &id, ReplyCb, runner);
    if (check == false) {
      cynara_id_map[id] = req;
      check = true;
    }
  }
}

}  // namespace

Runner::Runner(unsigned int thread_num) {
  /* thread_num_ <= hardware_concurrency */
  thread_num_ = std::min(thread_num, std::thread::hardware_concurrency());

  server_ = std::make_unique<pkgmgr_common::socket::ServerSocket>(SOCK_PATH);
  cynara_async_initialize(&cynara, nullptr, StatusCb, nullptr);
  thread_pool_ = std::make_unique<WorkerThread>(thread_num_);
  auto condition = static_cast<GIOCondition>(
      G_IO_IN | G_IO_ERR | G_IO_HUP | G_IO_NVAL);
  sid_ = g_unix_fd_add(server_->GetFd(), condition, OnReceiveRequest, this);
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
  if (cynara_sid) {
    g_source_remove(cynara_sid);
    cynara_sid = 0;
  }

  if (cynara != nullptr) {
    cynara_async_finish(cynara);
    cynara = nullptr;
  }
  vconf_ignore_key_changed(VCONFKEY_LANGSET, OnLanguageChange);
}

int Runner::OnReceiveRequest(int fd, GIOCondition cond, void* user_data) {
  if (static_cast<int>(cond) & (G_IO_ERR | G_IO_HUP | G_IO_NVAL)) {
    LOGE("Invalid condition fd(%d) condition(%d)", fd, static_cast<int>(cond));
    abort();
    return G_SOURCE_REMOVE;
  }

  auto runner = static_cast<Runner*>(user_data);
  int client_fd = runner->server_->Accept();
  if (client_fd < 0) {
    LOGE("Failed to Accept. errno(%d)", errno);
    return G_SOURCE_CONTINUE;
  }

  auto req = std::make_shared<PkgRequest>(client_fd);
  if (req->ReceiveData()) {
    pkgmgr_common::ReqType type = req->GetRequestType();
    std::vector<std::string>&& privileges = GetPrivileges(type);
    CheckPrivilege(runner, req, privileges);
  }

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

bool Runner::QueueRequest(std::shared_ptr<PkgRequest> req) {
  thread_pool_->PushQueue(std::move(req));
  return true;
}

}  // namespace pkgmgr_server
