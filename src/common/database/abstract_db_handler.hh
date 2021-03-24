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

#include <shared_mutex>
#include <string>
#include <vector>

#include <sys/types.h>
#include <sqlite3.h>

namespace pkgmgr_common {
namespace database {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AbstractDBHandler {
 public:
  enum DBType {
    DB_TYPE_NONE,
    DB_TYPE_FILE_PKGDB,
    DB_TYPE_FILE_CERTDB,
    DB_TYPE_MEMORY_PKGDB,
  };
  enum OperationType {
    OPERATION_TYPE_NONE,
    OPERATION_TYPE_READ,
    OPERATION_TYPE_WRITE
  };

  AbstractDBHandler(uid_t uid, pid_t pid);
  virtual ~AbstractDBHandler();
  virtual int Execute() = 0;
  void SetLocale(const std::string& locale);
  void SetDBType(DBType type);
  void SetOpType(OperationType type);
  OperationType GetOpType();

 protected:
  bool Connect();
  int GetPID();
  std::vector<std::pair<sqlite3*, uid_t>> GetConnection();
  std::string GetLocale();
  static std::shared_timed_mutex lock_;
 private:
  std::vector<std::pair<std::string, uid_t>> GetDBPath();
  DBType db_type_ = DB_TYPE_NONE;
  OperationType op_type_ = OPERATION_TYPE_NONE;
  uid_t uid_;
  pid_t pid_;
  std::string locale_;
  std::vector<std::pair<sqlite3*, uid_t>> db_handle_list_;
};

}  // namespace database
}  // namespace pkgmgr_common

#endif  // ABSTRACT_DB_HANDLER_HH_

