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

#ifndef CERT_GET_DB_HANDLER_HH_
#define CERT_GET_DB_HANDLER_HH_

#include <string>

#include <sys/types.h>

#include "abstract_db_handler.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"

namespace pkgmgr_server {
namespace database {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CertGetDBHandler : public AbstractDBHandler{
 public:
  CertGetDBHandler(uid_t uid, int pid);
  ~CertGetDBHandler();
  pkgmgr_certinfo_x* GetCertHandle();
  void SetPkgID (std::string pkgid);
  int Execute() override;

 private:
  uid_t uid_;
  std::string pkgid_;
  pkgmgr_certinfo_x* handle_ = nullptr;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // CERT_GET_DB_HANDLER_HH_

