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

#include "pkgmgrinfo_debug.h"
#include "get_appctrlpriv_request_handler.hh"
#include "get_appinfo_request_handler.hh"
#include "get_cert_request_handler.hh"
#include "get_datacontrol_request_handler.hh"
#include "get_pkginfo_request_handler.hh"
#include "query_request_handler.hh"
#include "set_cert_request_handler.hh"
#include "set_pkginfo_request_handler.hh"

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

namespace pkgmgr_server {

WorkerThread::WorkerThread(int num) : stop_all_(false) {
  threads_.reserve(num);
  for (int i = 0; i < num; ++i)
    threads_.emplace_back([this]()->void { this->Run(); });
  LOGD("%d Worker threads are created", num);
}

WorkerThread::~WorkerThread() {
  stop_all_ = true;
  cv_.notify_all();

  for (auto& t : threads_) t.join();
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
  std::unique_ptr<request_handler::AbstractRequestHandler> handler[8];
  handler[pkgmgr_common::ReqType::GET_PKG_INFO].reset(
      new request_handler::GetPkginfoRequestHandler());
  handler[pkgmgr_common::ReqType::GET_APP_INFO].reset(
      new request_handler::GetAppinfoRequestHandler());
  handler[pkgmgr_common::ReqType::GET_APPCTRL_PRIV].reset(
      new request_handler::GetAppctrlprivRequestHandler());
  handler[pkgmgr_common::ReqType::GET_DATA_CTRL].reset(
      new request_handler::GetDatacontrolRequestHandler());
  handler[pkgmgr_common::ReqType::SET_PKG_INFO].reset(
      new request_handler::SetPkginfoRequestHandler());
  handler[pkgmgr_common::ReqType::SET_CERT_INFO].reset(
      new request_handler::SetCertRequestHandler());
  handler[pkgmgr_common::ReqType::GET_CERT_INFO].reset(
      new request_handler::GetCertRequestHandler());
  handler[pkgmgr_common::ReqType::QUERY].reset(
      new request_handler::QueryRequestHandler());

  LOGD("Initialize request handlers");
  while (true) {
    std::shared_ptr<PkgRequest> req;
    {
      std::unique_lock<std::mutex> u(lock_);
      cv_.wait(u, [this] { return !this->queue_.empty() || stop_all_; });
      if (stop_all_ && queue_.empty()) return;
      req = PopQueue();
    }

    if (req->ReceiveData() == false) {
      LOGE("Failed to ReceiveData");
      continue;
    }

    pkgmgr_common::ReqType type = req->GetRequestType();
    LOGD("Request type(%d)", static_cast<int>(type));

    auto request_data_str = std::string(reinterpret_cast<char*>(req->GetData()));
    if (!handler[type]->HandleRequest(request_data_str, locale_.GetString())) {
      LOGE("Failed to handle request");
      continue;
    }

    std::string result_data_str = handler[type]->GetResult();
    req->SendData(reinterpret_cast<unsigned char*>(const_cast<char*>(
        result_data_str.c_str())), result_data_str.size());
  }
}

std::shared_ptr<PkgRequest> WorkerThread::PopQueue() {
  auto req = queue_.front();
  queue_.pop();
  return req;
}

void WorkerThread::SetLocale(std::string locale) {
  LOGD("Change locale (%s) -> (%s)", locale_.GetString().c_str(), locale.c_str());
  locale_.SetString(std::move(locale));
}

}  // namespace pkgmgr_server
