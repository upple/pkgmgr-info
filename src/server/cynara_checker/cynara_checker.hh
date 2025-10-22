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

#ifndef CYNARA_CHECKER_HH_
#define CYNARA_CHECKER_HH_

#include <cynara-client-async.h>
#include <glib.h>

#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "pkg_request.hh"
#include "worker_thread.hh"

namespace pkgmgr_server {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CynaraChecker {
 public:
  static CynaraChecker& GetInst();
  void Init();
  void Fini();
  bool CheckPrivilege(WorkerThread* worker_thread,
                      const std::shared_ptr<PkgRequest>& req,
                      const std::vector<std::string>& privileges);

 private:
  CynaraChecker() = default;
  ~CynaraChecker() = default;
  static void ReplyCb(cynara_check_id id, cynara_async_call_cause cause,
                      int resp, void* data);
  static gboolean ProcessCb(gint fd, GIOCondition cond, gpointer data);
  static void StatusCb(int old_fd, int new_fd, cynara_async_status status,
                       void* data);

 private:
  cynara_async* cynara_ = nullptr;
  guint cynara_sid_ = 0;
  std::unordered_map<cynara_check_id, std::shared_ptr<PkgRequest>>
      cynara_id_map_;
  std::mutex lock_;
};

}  // namespace pkgmgr_server

#endif  // CYNARA_CHECKER_HH_
