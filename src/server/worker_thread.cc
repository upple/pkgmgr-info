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

#include "worker_thread.hh"

#include <sqlite3.h>
#include <malloc.h>

#include "abstract_parcelable.hh"
#include "command_request_handler.hh"
#include "create_cache_request_handler.hh"
#include "create_db_request_handler.hh"
#include "db_handle_provider.hh"
#include "get_appinfo_request_handler.hh"
#include "get_cert_request_handler.hh"
#include "get_depinfo_request_handler.hh"
#include "get_pkginfo_request_handler.hh"
#include "query_request_handler.hh"
#include "set_cert_request_handler.hh"
#include "set_pkginfo_request_handler.hh"
#include "utils/logging.hh"

#include "pkgmgrinfo_debug.h"

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

#ifndef SQLITE_ENABLE_MEMORY_MANAGEMENT
#define SQLITE_ENABLE_MEMORY_MANAGEMENT
#endif

namespace pkgmgr_server {

WorkerThread::WorkerThread(unsigned int num) : stop_all_(false) {
  threads_.reserve(num);
  for (unsigned int i = 0; i < num; ++i)
    threads_.emplace_back([this]() -> void { this->Run(); });

  LOG(DEBUG) << num << " Worker threads are created";
}

WorkerThread::~WorkerThread() {
  stop_all_ = true;
  cv_.notify_all();

  for (auto& t : threads_)
    t.join();
}

bool WorkerThread::PushQueue(std::shared_ptr<PkgRequest> req) {
  {
    std::unique_lock<std::mutex> u(lock_);
    queue_.push(req);
    cv_.notify_one();
  }
  return true;
}

void WorkerThread::Run() {
  std::unique_ptr<request_handler::AbstractRequestHandler>
      handler[pkgmgr_common::ReqType::MAX];
  handler[pkgmgr_common::ReqType::GET_PKG_INFO].reset(
      new request_handler::GetPkginfoRequestHandler(true));
  handler[pkgmgr_common::ReqType::GET_APP_INFO].reset(
      new request_handler::GetAppinfoRequestHandler(true));
  handler[pkgmgr_common::ReqType::SET_PKG_INFO].reset(
      new request_handler::SetPkginfoRequestHandler());
  handler[pkgmgr_common::ReqType::SET_CERT_INFO].reset(
      new request_handler::SetCertRequestHandler());
  handler[pkgmgr_common::ReqType::GET_CERT_INFO].reset(
      new request_handler::GetCertRequestHandler());
  handler[pkgmgr_common::ReqType::GET_PKG_DEP_INFO].reset(
      new request_handler::GetDepinfoRequestHandler());
  handler[pkgmgr_common::ReqType::QUERY].reset(
      new request_handler::QueryRequestHandler());
  handler[pkgmgr_common::ReqType::COMMAND].reset(
      new request_handler::CommandRequestHandler());
  handler[pkgmgr_common::ReqType::CREATE_DB].reset(
      new request_handler::CreateDBRequestHandler());
  handler[pkgmgr_common::ReqType::CREATE_CACHE].reset(
      new request_handler::CreateCacheRequestHandler());

  LOG(DEBUG) << "Initialize request handlers";
  while (true) {
    std::shared_ptr<PkgRequest> req;
    {
      std::unique_lock<std::mutex> u(lock_);
      cv_.wait(u, [this] { return !this->queue_.empty() || stop_all_; });
      if (stop_all_ && queue_.empty())
        return;
      req = PopQueue();
    }

    pkgmgr_common::ReqType type = req->GetRequestType();
    LOG(WARNING) << "Request type: " << pkgmgr_common::ReqTypeToString(type)
        << " pid: " << req->GetSenderPID();
    if (type <= pkgmgr_common::ReqType::REQ_TYPE_NONE
            || type >= pkgmgr_common::ReqType::MAX) {
      LOG(ERROR) << "Request type is invalid: " << static_cast<int>(type)
          << ",  pid:" << req->GetSenderPID();

      pkgmgr_common::parcel::AbstractParcelable parcelable(
          0, pkgmgr_common::parcel::ParcelableType::Unknown, PMINFO_R_ERROR);
      tizen_base::Parcel p;
      p.WriteParcelable(parcelable);
      std::vector<uint8_t> raw = p.GetRaw();
      req->SendData(&raw[0], raw.size());
      continue;
    }

    try {
      handler[type]->SetPID(req->GetSenderPID());
      if (!handler[type]->HandleRequest(req->GetData(), req->GetSize(),
                                        locale_.GetObject()))
        LOG(ERROR) << "Failed to handle request";
    } catch (const std::exception& err) {
      LOG(ERROR) << "Exception occurred: " << err.what()
          << ", pid: " << req->GetSenderPID();
      pkgmgr_common::parcel::AbstractParcelable parcelable(
          0, pkgmgr_common::parcel::ParcelableType::Unknown, PMINFO_R_ERROR);
      tizen_base::Parcel p;
      p.WriteParcelable(parcelable);
      std::vector<uint8_t> raw = p.GetRaw();
      req->SendData(&raw[0], raw.size());
      continue;
    } catch (...) {
      LOG(ERROR) << "Exception occurred pid: " << req->GetSenderPID();
      pkgmgr_common::parcel::AbstractParcelable parcelable(
          0, pkgmgr_common::parcel::ParcelableType::Unknown, PMINFO_R_ERROR);
      tizen_base::Parcel p;
      p.WriteParcelable(parcelable);
      std::vector<uint8_t> raw = p.GetRaw();
      req->SendData(&raw[0], raw.size());
      continue;
    }

    std::vector<uint8_t> result_data = handler[type]->ExtractResult();
    if (req->SendData(result_data.data(), result_data.size()) == false) {
      LOG(ERROR) << "Failed to send response pid: " << req->GetSenderPID();
      continue;
    }
    LOG(WARNING) << "Success response pid: " <<  req->GetSenderPID();
  }
}

void WorkerThread::SetMemoryTrimTimer() {
  static guint timer = 0;
  if (timer > 0)
    g_source_remove(timer);

  timer = g_timeout_add_seconds_full(G_PRIORITY_LOW, 3,
      TrimMemory, &timer, NULL);
}

gboolean WorkerThread::TrimMemory(void* data) {
  LOG(DEBUG) << "Trim memory";
  guint* timer = static_cast<guint*>(data);
  sqlite3_release_memory(-1);
  malloc_trim(0);
  *timer = 0;

  if (database::DBHandleProvider::IsCrashedWriteRequest())
    database::DBHandleProvider::
        GetInst(getuid()).UnsetMemoryMode(getpid());

  database::DBHandleProvider::
        GetInst(getuid()).TrimCache();

  return false;
}

std::shared_ptr<PkgRequest> WorkerThread::PopQueue() {
  SetMemoryTrimTimer();
  auto req = queue_.front();
  queue_.pop();
  return req;
}

void WorkerThread::SetLocale(std::string locale) {
  LOG(DEBUG) << "Change locale : " << locale_.GetObject()
      << " -> "  << locale;
  locale_.SetObject(std::move(locale));
}

}  // namespace pkgmgr_server
