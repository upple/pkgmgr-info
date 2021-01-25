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

#include <sys/types.h>
#include <sqlite3.h>

namespace pkgmgr_common {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AbstractDBHandler {
 public:
  enum DBType {
    FILE_PKGDB,
    FILE_CERTDB,
    MEMORY_PKGDB,
    MEMORY_CERTDB,
  };
  enum OperationType {
    READ,
    WRITE
  };

  AbstractDBHandler(uid_t uid);
  virtual ~AbstractDBHandler();
  virtual bool Execute() = 0;

 protected:
  bool Connect();
  sqlite3* GetConnection();
  void SetOpType(OperationType type);
  void SetDBType(DBType type);

 private:
   DBType db_type_;
   OperationType operation_type_;
   uid_t uid_;
   sqlite3* db_ = nullptr;
};

}  // namespace pkgmgr_common

#endif  // ABSTRACT_DB_HANDLER_HH_

