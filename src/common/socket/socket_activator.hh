/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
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

#ifndef COMMON_SOCKET_ACTIVATOR_HH_
#define COMMON_SOCKET_ACTIVATOR_HH_

#include "abstract_socket.hh"
#include "request_type.hh"

namespace pkgmgr_common {
namespace socket {

class EXPORT_API SocketActivator : public AbstractSocket {
 public:
  SocketActivator(std::string path);
  bool Activate();

  static void ActivateServer();

 private:
  int TryConnection();
};

}  // namespace socket
}  // namespace pkgmgr_common

#endif  // COMMON_SOCKET_ACTIVATOR_HH_
