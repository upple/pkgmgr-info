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
#include <glib-unix.h>
#include <stdlib.h>
#include <vconf.h>

#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

#include "cache_provider.hh"
#include "create_cache_request.hh"
#include "cynara_checker.hh"
#include "pkg_request.hh"
#include "runner.hh"
#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

namespace {

uid_t globaluser_uid = -1;

uid_t GetGlobalUID() {
  if (globaluser_uid == (uid_t)-1)
    globaluser_uid = tzplatform_getuid(TZ_SYS_GLOBALAPP_USER);

  return globaluser_uid;
}

uid_t ConvertUID(uid_t uid) {
  if (uid < REGULAR_USER)
    return GetGlobalUID();
  else
    return uid;
}

}  // namespace

namespace pkgmgr_server {
namespace {

static const std::string SOCK_PATH = "/run/pkgmgr-info-server";
const char PRIVILEGE_PACKAGE_MANAGER_ADMIN[] =
    "http://tizen.org/privilege/packagemanager.admin";

std::vector<std::string> GetPrivileges(pkgmgr_common::ReqType type) {
  std::vector<std::string> ret;
  if (type == pkgmgr_common::SET_CERT_INFO)
    ret.emplace_back(PRIVILEGE_PACKAGE_MANAGER_ADMIN);
  else if (type == pkgmgr_common::SET_PKG_INFO)
    ret.emplace_back(PRIVILEGE_PACKAGE_MANAGER_ADMIN);

  return ret;
}

}  // namespace

Runner::Runner(unsigned int thread_num) {
  /* thread_num_ <= hardware_concurrency */
  thread_num_ = std::min(thread_num, std::thread::hardware_concurrency());
  CynaraChecker::GetInst().Init();
  server_ = std::make_unique<pkgmgr_common::socket::ServerSocket>(SOCK_PATH);
  thread_pool_ = std::make_unique<WorkerThread>(thread_num_);
  auto condition = static_cast<GIOCondition>(
      G_IO_IN | G_IO_ERR | G_IO_HUP | G_IO_NVAL);
  sid_ = g_unix_fd_add(server_->GetFd(), condition, OnReceiveRequest, this);
  pkgmgr_common::SystemLocale::GetInst().RegisterEvent(this);
  thread_pool_->SetLocale(pkgmgr_common::SystemLocale::GetInst().Get());
  LOGI("Start Runner");
}

Runner::~Runner() {
  g_source_remove(sid_);
  CynaraChecker::GetInst().Fini();
  pkgmgr_common::SystemLocale::GetInst().UnRegisterEvent();
}

int Runner::OnReceiveRequest(int fd, GIOCondition cond, void* user_data) {
  if (static_cast<int>(cond) & (G_IO_ERR | G_IO_HUP | G_IO_NVAL)) {
    LOG(ERROR) << "Invalid condition fd:" << fd
        << ", condition:" << static_cast<int>(cond);
    abort();
    return G_SOURCE_REMOVE;
  }

  auto runner = static_cast<Runner*>(user_data);
  int client_fd = runner->server_->Accept();
  if (client_fd < 0) {
    LOG(ERROR) << "Failed to Accept. errno:" << errno;
    return G_SOURCE_CONTINUE;
  }

  auto req = std::make_shared<PkgRequest>(client_fd);
  if (!req->ReceiveData())
    return G_SOURCE_CONTINUE;

  pkgmgr_server::database::CacheProvider provider(req->GetSenderUID());
  if (provider.IsCachePreparationNecessary()) {
    runner->QueueRequest(
        std::make_shared<CreateCacheRequest>(req->GetSenderUID()));
  }

  if (ConvertUID(req->GetSenderUID()) != GetGlobalUID()) {
    pkgmgr_server::database::CacheProvider global_provider(GetGlobalUID());
    if (global_provider.IsCachePreparationNecessary()) {
      runner->QueueRequest(
          std::make_shared<CreateCacheRequest>(GetGlobalUID()));
    }
  }

  pkgmgr_common::ReqType type = req->GetRequestType();
  std::vector<std::string>&& privileges = GetPrivileges(type);
  CynaraChecker::GetInst().CheckPrivilege(runner, req, privileges);

  return G_SOURCE_CONTINUE;
}

void Runner::OnChanged(const std::string& locale) {
  thread_pool_->SetLocale(locale);
}

bool Runner::QueueRequest(std::shared_ptr<PkgRequest> req) {
  thread_pool_->PushQueue(std::move(req));
  return true;
}

}  // namespace pkgmgr_server
