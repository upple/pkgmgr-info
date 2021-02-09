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

#ifndef SERVER_WORKER_THREAD_HH_
#define SERVER_WORKER_THREAD_HH_

#include <mutex>
#include <queue>
#include <thread>
#include <vector>

#include "pkg_request.hh"

namespace pkgmgr_server {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API WorkerThread {
 public:
  WorkerThread(int num);
  ~WorkerThread() = default;
  bool PushQueue(std::shared_ptr<PkgRequest> req);

 private:
  void Run();
  std::shared_ptr<PkgRequest> PopQueue();

 private:
  std::queue<PkgRequest> queue_;
  std::vector<std::thread> threads_;
  std::mutex lock_;
};

}  // namespace pkgmgr_server

#endif  // SERVER_WORKER_THREAD_HH_
