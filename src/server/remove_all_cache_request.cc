/*
 * Copyright (c) 2023 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "remove_all_cache_request.hh"

#include <sys/types.h>
#include <unistd.h>

namespace pkgmgr_server {

const unsigned char* RemoveAllCacheRequest::GetData() {
  return nullptr;
}

size_t RemoveAllCacheRequest::GetSize() {
  return 0;
}

pid_t RemoveAllCacheRequest::GetSenderPID() {
  return getpid();
}

pid_t RemoveAllCacheRequest::GetSenderTID() {
  return gettid();
}

uid_t RemoveAllCacheRequest::GetSenderUID() {
  return uid_;
}

pkgmgr_common::ReqType RemoveAllCacheRequest::GetRequestType() {
  return pkgmgr_common::ReqType::REMOVE_ALL_CACHE;
}

bool RemoveAllCacheRequest::SendData(const tizen_base::Parcel& parcel) {
  return true;
}

bool RemoveAllCacheRequest::GetPrivilegeChecked() {
  return true;
}

}  // namespace pkgmgr_server
