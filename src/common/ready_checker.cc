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

#include "ready_checker.hh"

#include <unistd.h>

#include "utils/logging.hh"

#undef LOG_TAG
#define LOG_TAG "PKGMGR_INFO"

namespace pkgmgr_common {

constexpr const char SERVER_READY[] = "/run/.pkginfo_server_ready";

ReadyChecker::ReadyChecker(const std::string& ready_path)
    : ready_path_(ready_path) {
  Check();
}

bool ReadyChecker::IsReady() const {
  return ready_.load();
}

bool ReadyChecker::Check() {
  if (access(ready_path_.c_str(), F_OK) == 0) {
    ready_.store(true);
    return true;
  }

  return false;
}

bool ReadyChecker::IsServerReady() {
  static ReadyChecker ready_checker(SERVER_READY);
  return ready_checker.IsReady() || ready_checker.Check();
}

}  // namespace pkgmgr_common
