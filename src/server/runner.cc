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

#include <string>

#include "pkg_request.hh"
#include "runner.hh"

namespace pkgmgr_server {

Runner::Runner(int thread_num) : thread_num_(thread_num) {
  /* TODO implement code */
}

void Runner::OnReceiveRequest(pkgmgr_common::socket::AbstractSocket socket) {
  /* TODO implement code */
}

bool Runner::QueueRequest(pkgmgr_common::socket::AbstractSocket socket) {
  /* TODO implement code */
  return true;
}

}  // namespace pkgmgr_server
