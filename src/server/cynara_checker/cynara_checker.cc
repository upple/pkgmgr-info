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

#include "cynara_checker.hh"

#include <cynara-creds-socket.h>
#include <cynara-session.h>
#include <dlog.h>
#include <glib-unix.h>

#include <cstdlib>
#include <memory>
#include <mutex>

#include "pkgmgrinfo_private.h"
#include "utils/logging.hh"

namespace pkgmgr_server {

void CynaraChecker::Init() {
  cynara_async_initialize(&cynara_, nullptr, StatusCb, nullptr);
}

void CynaraChecker::Fini() {
  if (cynara_sid_) g_source_remove(cynara_sid_);

  if (cynara_ != nullptr) cynara_async_finish(cynara_);
}

CynaraChecker& CynaraChecker::GetInst() {
  static CynaraChecker inst;
  return inst;
}

void CynaraChecker::ReplyCb(cynara_check_id id, cynara_async_call_cause cause,
                            int resp, void* data) {
  auto worker_thread = static_cast<WorkerThread*>(data);
  auto& inst = CynaraChecker::GetInst();
  switch (cause) {
    case CYNARA_CALL_CAUSE_ANSWER: {
      if (resp != CYNARA_API_ACCESS_ALLOWED) break;

      auto it = inst.cynara_id_map_.find(id);
      if (it == inst.cynara_id_map_.end()) {
        LOG(ERROR) << "Invalid request";
        break;
      }

      LOG(DEBUG) << "Allowed request";
      it->second->SetPrivilegeChecked(true);
      worker_thread->PushQueue(std::move(it->second));
      inst.cynara_id_map_.erase(it);

      break;
    }
    case CYNARA_CALL_CAUSE_CANCEL:
    case CYNARA_CALL_CAUSE_FINISH:
    case CYNARA_CALL_CAUSE_SERVICE_NOT_AVAILABLE:
    default:
      LOG(ERROR) << "Cynara: resp: not answer";
      break;
  }
}

gboolean CynaraChecker::ProcessCb(gint fd, GIOCondition cond, gpointer data) {
  auto& inst = CynaraChecker::GetInst();
  if (cond & (G_IO_ERR | G_IO_HUP | G_IO_NVAL)) {
    inst.cynara_sid_ = 0;
    return G_SOURCE_REMOVE;
  }

  int ret = cynara_async_process(inst.cynara_);
  if (ret != CYNARA_API_SUCCESS) LOG(ERROR) << "process error " << ret;

  return G_SOURCE_CONTINUE;
}

void CynaraChecker::StatusCb(int old_fd, int new_fd, cynara_async_status status,
                             void* data) {
  auto& inst = CynaraChecker::GetInst();
  if (old_fd != -1) {
    if (inst.cynara_sid_) {
      g_source_remove(inst.cynara_sid_);
      inst.cynara_sid_ = 0;
    }
  }

  if (new_fd != -1) {
    auto cond = G_IO_IN | G_IO_ERR | G_IO_HUP | G_IO_NVAL;
    if (status == CYNARA_STATUS_FOR_RW) cond |= G_IO_OUT;

    inst.cynara_sid_ =
        g_unix_fd_add(new_fd, static_cast<GIOCondition>(cond), ProcessCb, data);
  }
}

bool CynaraChecker::CheckPrivilege(WorkerThread* worker_thread,
                                   std::unique_ptr<PkgRequest>& req,
                                   const std::vector<std::string>& privileges) {
  if (privileges.empty() || req->GetSenderUID() < REGULAR_USER) {
    LOG(DEBUG) << "Allowed request";
    return true;
  }

  std::unique_lock<std::mutex> u(lock_);
  int ret;
  if (cynara_ == nullptr) {
    ret = cynara_async_initialize(&cynara_, nullptr, StatusCb, nullptr);
    if (ret != CYNARA_API_SUCCESS) {
      LOG(ERROR) << "Failed to initialize cynara_";
      return false;
    }
  }

  char* smack_label;
  ret = cynara_creds_socket_get_client(req->GetFd(), CLIENT_METHOD_DEFAULT,
                                       &smack_label);
  if (ret != CYNARA_API_SUCCESS) {
    LOG(ERROR) << "Failed to get smack label";
    return false;
  }

  std::unique_ptr<char, decltype(std::free)*> lblPtr(smack_label, std::free);
  char* session = cynara_session_from_pid(req->GetSenderPID());
  if (session == nullptr) {
    LOG(ERROR) << "Failed to get client session for pid:"
               << req->GetSenderPID();
    return false;
  }

  std::unique_ptr<char, decltype(std::free)*> sessPtr(session, std::free);
  cynara_check_id id;
  bool check = false;
  for (auto& priv : privileges) {
    ret =
        cynara_async_create_request(cynara_, smack_label, session,
                                    std::to_string(req->GetSenderUID()).c_str(),
                                    priv.c_str(), &id, ReplyCb, worker_thread);
    if (check == false) {
      cynara_id_map_[id] = std::move(req);
      check = true;
    }
  }

  return false;
}

}  // namespace pkgmgr_server
