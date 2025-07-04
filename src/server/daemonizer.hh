/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the License);
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef SERVER_DAEMONIZER_HH_
#define SERVER_DAEMONIZER_HH_

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

namespace pkgmgr_server {

class EXPORT_API Daemonizer {
 public:
  Daemonizer();
  ~Daemonizer();

  void Daemonize();

 private:
  void SetOomScoreAdj(int score);
  void SetUserGroup();
  void AdjustProcessCapabilities();
};

}  // namespace pkgmgr_server

#endif  // SERVER_DAEMONIZER_HH_