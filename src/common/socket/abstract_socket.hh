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

#ifndef COMMON_ABSTRACT_SOCKET_HH_
#define COMMON_ABSTRACT_SOCKET_HH_

#include <sys/un.h>
#include <sys/types.h>

#include <string>

namespace pkgmgr_common {
namespace socket {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AbstractSocket {
 public:
  AbstractSocket(std::string path);
  AbstractSocket(int fd);
  ~AbstractSocket();

  int SendData(const void* buf, unsigned int len);
  int ReceiveData(void* buf, unsigned int len);
  void Disconnect();

  int GetFd();
  std::string GetPath();
  pid_t GetPID();
  uid_t GetUID();

 protected:
  void SetOption();
  int Create();

 private:
  void GetFdInfo();

 protected:
  std::string path_;
  int fd_;
  pid_t pid_ = -1;
  uid_t uid_ = -1;
  struct sockaddr_un addr_;
};

}  // namespace socket
}  // namespace pkgmgr_common

#endif  // COMMON_ABSTRACT_SOCKET_HH_
