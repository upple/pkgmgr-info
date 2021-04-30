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

#ifndef DB_TYPE_HH_
#define DB_TYPE_HH_

namespace pkgmgr_common {

enum class DBType {
  DB_TYPE_NONE,
  DB_TYPE_FILE_PKGDB,
  DB_TYPE_FILE_CERTDB,
  DB_TYPE_MEMORY_PKGDB,
};

enum class DBOperationType {
  OPERATION_TYPE_NONE,
  OPERATION_TYPE_READ,
  OPERATION_TYPE_WRITE,
  OPERATION_TYPE_CREATE
};

}  // namespace pkgmgr_common

#endif  // DB_TYPE_HH_
