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

#include <gio/gio.h>
#include <glib.h>
#include <sys/inotify.h>

#include <string>

#ifndef READY_CHECKER_HH_
#define READY_CHECKER_HH_

namespace pkgmgr_common {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API ReadyChecker {
 public:
  explicit ReadyChecker(const std::string& ready_path);
  ~ReadyChecker();
  ReadyChecker(const ReadyChecker&) = delete;
  ReadyChecker& operator = (const ReadyChecker&) = delete;
  bool IsReady() const;

 private:
  void Dispose();
  static gboolean OnReceiveEvent(GIOChannel* channel, GIOCondition cond,
      gpointer user_data);

 private:
  std::string ready_path_;
  std::string ready_file_;
  int fd_ = 0;
  int wd_ = 0;
  GIOChannel* channel_ = nullptr;
  int tag_ = 0;
  bool ready_ = false;
  bool disposed_ = false;
};

}  // namespace pkgmgr_common

#endif  // READY_CHECKER_HH_
