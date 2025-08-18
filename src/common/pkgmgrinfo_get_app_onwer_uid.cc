// Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "pkgmgrinfo_extension.h"

#include <unistd.h>

#include <functional>
#include <libopener.hpp>

#include "pkgmgrinfo_debug.h"

#ifndef API
#define API __attribute__((visibility("default")))
#endif

namespace {

constexpr const char kSecurityManagerLibPath[] =
    LIB_PATH "/libsecurity-manager-client.so.3";
constexpr const char kSecurityManagerGetAppOwnerUid[] =
    "security_manager_get_app_owner_uid";
constexpr int kSecurityManagerSuccess = 0;

std::function<int(pid_t, uid_t*)> security_manager_get_app_owner_uid;

class SecurityManagerLibOpener {
 public:
  SecurityManagerLibOpener() {
    try {
      security_manager_lib_ =
          std::make_unique<tizen_base::LibOpener>(kSecurityManagerLibPath);
      security_manager_get_app_owner_uid =
          security_manager_lib_->Bind<int (*)(pid_t, uid_t*)>(
              kSecurityManagerGetAppOwnerUid);
    } catch (const std::exception& e) {
      _LOGE("Exception caught in LibOpener constructor: %s", e.what());
      security_manager_lib_ = nullptr;
      security_manager_get_app_owner_uid = {};
    }
  }

 private:
  std::unique_ptr<tizen_base::LibOpener> security_manager_lib_;
};

static SecurityManagerLibOpener security_manager_lib_opener;

}  // namespace

API uid_t pkgmgrinfo_get_app_owner_uid() {
  return pkgmgrinfo_get_app_owner_uid_by_pid(getpid(), getuid());
}

API uid_t pkgmgrinfo_get_app_owner_uid_by_pid(pid_t pid, uid_t alt_uid) {
  uid_t uid;
  if (!security_manager_get_app_owner_uid ||
      security_manager_get_app_owner_uid(pid, &uid) !=
          kSecurityManagerSuccess)
    return alt_uid;

  return uid;
}
