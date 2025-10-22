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

#ifndef UPDATE_PENDING_CACHE_HANDLER_HH_
#define UPDATE_PENDING_CACHE_HANDLER_HH_

#include <sys/types.h>

#include <unordered_set>
#include <vector>

#include "abstract_db_handler.hh"

namespace pkgmgr_server {
namespace database {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API UpdatePendingCacheHandler : public AbstractDBHandler {
 public:
  UpdatePendingCacheHandler(uid_t uid, std::unordered_set<pid_t> pids,
                            std::vector<std::string> args);
  int Execute() override;

 private:
  uid_t uid_;
  std::unordered_set<pid_t> pids_;
  std::vector<std::string> args_;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // UPDATE_PENDING_CACHE_HANDLER_HH_
