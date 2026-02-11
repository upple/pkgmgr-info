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

#include <glib-2.0/glib.h>
#include <pthread.h>
#include <sched.h>
#include <sys/types.h>

#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <vector>

#include "pkg_request.hh"
#include "shared_object.hh"

namespace pkgmgr_server {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API WorkerThread {
 public:
  explicit WorkerThread(unsigned int num);
  ~WorkerThread();
  bool PushQueue(std::unique_ptr<PkgRequest> req);
  void SetLocale(std::string locale);

 private:
  void Run();
  void SendError(const std::unique_ptr<PkgRequest>& req);
  void SetMemoryTrimTimer();
  void StopDbChangeListening();
  static gboolean TrimMemory(void* data);
  static void* ThreadFunc(void* arg);
  std::unique_ptr<PkgRequest> PopQueue();

 private:
  bool stop_all_;
  utils::SharedObject<std::string> locale_;
  std::queue<std::unique_ptr<PkgRequest>> queue_;
  std::vector<pthread_t> threads_;
  std::mutex lock_;
  std::condition_variable cv_;
  std::recursive_mutex mutex_;
  guint timer_ = 0;
};

}  // namespace pkgmgr_server

#endif  // SERVER_WORKER_THREAD_HH_
