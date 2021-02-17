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

#ifndef SHARED_STRING_HH_
#define SHARED_STRING_HH_

#include <mutex>
#include <string>

namespace pkgmgr_server {

class SharedString {
 public:
  std::string GetString() {
    lock_.lock();
    std::string ret = str_;
    lock_.unlock();
    return std::move(ret);
  }
  void SetString(std::string& str) {
    lock_.lock();
    str_ = str;
    lock_.unlock();
  }
  void SetString(std::string&& str) {
    lock_.lock();
    str_ = std::move(str);
    lock_.unlock();
  }

 private:
  std::string str_;
  std::mutex lock_;
};

}  // namespace pkgmgr_server

#endif  // SHARED_STRING_HH_
