/*
 * Copyright (c) 2021 - 2022 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "create_cache_request.hh"

#include <sys/types.h>
#include <unistd.h>

namespace pkgmgr_server {

const unsigned char* CreateCacheRequest::GetData() {
  return nullptr;
}

size_t CreateCacheRequest::GetSize() {
  return 0;
}

pid_t CreateCacheRequest::GetSenderPID() {
  return getpid();
}

pid_t CreateCacheRequest::GetSenderTID() {
  return gettid();
}

uid_t CreateCacheRequest::GetSenderUID() {
  return uid_;
}

pkgmgr_common::ReqType CreateCacheRequest::GetRequestType() {
  return pkgmgr_common::ReqType::CREATE_CACHE;
}

bool CreateCacheRequest::SendData(const tizen_base::Parcel& parcel) {
  bool ret;
  const_cast<tizen_base::Parcel&>(parcel).ReadBool(&ret);
  if (listener_ != nullptr)
    listener_->OnCreateCacheDone(ret);

  return true;
}

bool CreateCacheRequest::GetPrivilegeChecked() {
  return true;
}

}  // namespace pkgmgr_server
