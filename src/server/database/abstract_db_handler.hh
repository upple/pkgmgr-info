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

#ifndef ABSTRACT_DB_HANDLER_HH_
#define ABSTRACT_DB_HANDLER_HH_

#include <sqlite3.h>
#include <sys/types.h>

#include <database.hpp>
#include <shared_mutex>
#include <string>
#include <vector>

#include "db_type.hh"
#include "query_parcelable.hh"

namespace pkgmgr_server {
namespace database {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AbstractDBHandler {
 public:
  AbstractDBHandler(uid_t uid, pid_t pid)
      : db_type_(pkgmgr_common::DBType::DB_TYPE_NONE),
        op_type_(pkgmgr_common::DBOperationType::OPERATION_TYPE_NONE),
        uid_(uid),
        pid_(pid){};
  virtual ~AbstractDBHandler();
  virtual int Execute() = 0;
  void SetLocale(std::string locale);
  void SetDBType(pkgmgr_common::DBType type);
  void SetOpType(pkgmgr_common::DBOperationType type);
  pkgmgr_common::DBOperationType GetOpType();

 protected:
  virtual bool Connect();
  virtual const std::vector<std::pair<tizen_base::Database, uid_t>>&
  GetConnection();
  int GetPID();
  uid_t GetUID();
  std::vector<std::pair<std::string, uid_t>> GetDBPath();
  void ClearDBHandle();
  const std::string& GetLocale();
  static uid_t GetDefaultUser();

 protected:
  static std::shared_mutex lock_;

 private:
  pkgmgr_common::DBType db_type_;
  pkgmgr_common::DBOperationType op_type_;
  uid_t uid_;
  pid_t pid_;
  std::string locale_;
  std::vector<std::pair<tizen_base::Database, uid_t>> db_handle_list_;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // ABSTRACT_DB_HANDLER_HH_
