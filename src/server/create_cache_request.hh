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

#ifndef SERVER_CREATE_CACHE_REQUEST_HH_
#define SERVER_CREATE_CACHE_REQUEST_HH_

#include <sys/types.h>

#include "pkg_request.hh"
#include "request_type.hh"

namespace pkgmgr_server {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CreateCacheRequest : public PkgRequest {
 public:
  class IEvent {
   public:
    virtual ~IEvent() {}
    virtual void OnCreateCacheDone(bool success) = 0;
  };

  CreateCacheRequest(uid_t uid, IEvent* listener)
      : uid_(uid), listener_(listener) {}
  const unsigned char* GetData() override;
  size_t GetSize() override;
  pid_t GetSenderPID() override;
  pid_t GetSenderTID() override;
  uid_t GetSenderUID() override;
  pkgmgr_common::ReqType GetRequestType() override;
  bool SendData(const tizen_base::Parcel& parcel) override;
  bool GetPrivilegeChecked() override;

 private:
  uid_t uid_;
  IEvent* listener_;
};

}  // namespace pkgmgr_server

#endif  // SERVER_CREATE_CACHE_REQUEST_HH_
