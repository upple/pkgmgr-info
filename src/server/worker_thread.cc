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

#include <mutex>
#include <queue>
#include <thread>

#include "pkg_request.hh"
#include "worker_thread.hh"

namespace pkgmgr_server {

WorkerThread::WorkerThread(int num) { /* TODO implement code */ }

bool WorkerThread::PushQueue(std::shared_ptr<PkgRequest> req) {
  /* TODO implement code */
  return true;
}

void Run() { /* TODO implement code */ }

std::shared_ptr<PkgRequest> PopQueue() {
  /* TODO implement code */
  return nullptr;
}

}  // namespace pkgmgr_server
