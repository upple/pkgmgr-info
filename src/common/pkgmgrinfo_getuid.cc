// Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "pkgmgrinfo_extension.h"

#include <cynara-uid.h>
#include <unistd.h>

#include "pkgmgrinfo_debug.h"

#ifndef API
#define API __attribute__((visibility("default")))
#endif

namespace {

constexpr const uid_t kProcessUidMin = 10000;

}  // namespace

API uid_t pkgmgrinfo_getuid() {
  return pkgmgrinfo_get_owner_uid(getuid());
}

API uid_t pkgmgrinfo_get_owner_uid(uid_t uid) {
  if (uid < kProcessUidMin)
    return uid;

  uid_t owner_uid = 0;
  int ret = cynara_uid_get_owner(uid, &owner_uid);
  if (ret != 0) {
    LOGE("Failed cynara_uid_get_owner(). uid(%u)", uid);
    return uid;
  }

  return owner_uid;
}
