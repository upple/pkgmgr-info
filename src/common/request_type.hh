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

#ifndef COMMON_REQUEST_TYPE_HH_
#define COMMON_REQUEST_TYPE_HH_

#include <string>

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

namespace pkgmgr_common {

enum ReqType {
  REQ_TYPE_NONE = -1,
  GET_PKG_INFO = 0,
  GET_APP_INFO,
  SET_PKG_INFO,
  SET_CERT_INFO,
  GET_CERT_INFO,
  GET_PKG_DEP_INFO,
  READ_QUERY,
  WRITE_QUERY,
  COMMAND,
  CREATE_DB,
  CREATE_CACHE,
  REMOVE_ALL_CACHE,
  MAX
};

EXPORT_API const char* ReqTypeToString(ReqType type);

EXPORT_API bool IsDbWriteRequest(ReqType type);

}  // namespace pkgmgr_common

#endif  // COMMON_REQUEST_TYPE_HH_
