// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "create_cache_request_handler.hh"

#include <string>

#include "cache_db_handler.hh"
#include "utils/logging.hh"

namespace psd = pkgmgr_server::database;

namespace pkgmgr_server {
namespace request_handler {

CreateCacheRequestHandler::Scheduler::Scheduler(pid_t tid) : tid_(tid) {
  Get(&policy_, &param_);
}

void CreateCacheRequestHandler::Scheduler::ChangePolicy() {
  struct sched_param param {
    .sched_priority = 1,
  };
  if (Set(SCHED_RR, &param) != 0)
    return;

  int policy = -1;
  Get(&policy, &param);
  LOG(WARNING) << "Current policy: " << policy
               << ", priority: " << param.sched_priority;
}

void CreateCacheRequestHandler::Scheduler::ResetPolicy() {
  if (Set(policy_, &param_) != 0)
    return;

  struct sched_param param = {
    .sched_priority = 0,
  };
  int policy = -1;
  Get(&policy, &param);
  LOG(WARNING) << "Current policy: " << policy
               << ", priority: " << param.sched_priority;
}

void CreateCacheRequestHandler::Scheduler::Get(int* policy,
    struct sched_param* param) {
  if (sched_getparam(tid_, param) != 0)
    LOG(ERROR) << "sched_getparam() is failed. errno: " << errno;

  *policy = sched_getscheduler(tid_);
  if (*policy < 0)
    LOG(ERROR) << "sched_getscheduler() is failed. errno: " << errno;
}

int CreateCacheRequestHandler::Scheduler::Set(int policy,
    struct sched_param* param) {
  if (sched_setscheduler(tid_, policy, param) != 0) {
    LOG(ERROR) << "sched_setscheduler() is failed. policy: " << policy
               << ", errno: " << errno;
    return -1;
  }

  LOG(WARNING) << "policy: " << policy
               << ", sched_priority: " << param->sched_priority;
  return 0;
}

CreateCacheRequestHandler::CreateCacheRequestHandler(): scheduler_(gettid()) {
}

bool CreateCacheRequestHandler::HandleRequest(unsigned char* data, int size,
                                            const std::string& locale) {
  // TODO(ilho159.kim) need to get logined user id
  psd::CacheDBHandler db(5001, GetPID());
  db.SetLocale(locale);

  int ret = db.Execute();

  return ret == PMINFO_R_OK;
}

std::vector<uint8_t> CreateCacheRequestHandler::ExtractResult() {
  return {};
}

void CreateCacheRequestHandler::PreExec() {
  scheduler_.ChangePolicy();
}

void CreateCacheRequestHandler::PostExec() {
  scheduler_.ResetPolicy();
}

}  // namespace request_handler
}  // namespace pkgmgr_server
