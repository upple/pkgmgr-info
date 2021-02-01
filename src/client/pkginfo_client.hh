// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef CLIENT_PKGINFO_CLIENT_HH_
#define CLIENT_PKGINFO_CLIENT_HH_

#include <string>

namespace pkgmgr_client {

class PkgInfoClient {
 public:
  std::string GetResult();
};

}  // namespace pkgmgr_client

#endif  // CLIENT_PKGINFO_CLIENT_HH_
