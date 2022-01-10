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

#ifndef APPINFO_DB_HANDLER_HH_
#define APPINFO_DB_HANDLER_HH_

#include <sys/types.h>

#include <memory>
#include <vector>

#include "abstract_db_handler.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"

namespace pkgmgr_server {
namespace database {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AppInfoDBHandler : public AbstractDBHandler{
 public:
  AppInfoDBHandler(uid_t uid, int pid);
  virtual ~AppInfoDBHandler();
  std::vector<std::shared_ptr<application_x>> DetachAppHandle();
  void SetFilter(pkgmgrinfo_filter_x* filter);
  virtual int Execute();

 protected:
  int GetHandleFromDB(std::vector<std::pair<sqlite3*, uid_t>>& conn_list);
  int GetHandleFromCache(std::vector<std::pair<sqlite3*, uid_t>>& conn_list);
  pkgmgrinfo_filter_x* filter_;
  std::vector<std::shared_ptr<application_x>> handle_list_;
  uid_t uid_;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // APPINFO_DB_HANDLER_HH_
