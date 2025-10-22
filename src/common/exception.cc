/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd.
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

#include "exception.hh"

namespace pkgmgr_common {

Exception::Exception(int error_code, std::string file, int line)
    : error_code_(error_code) {
  message_ = file.substr(file.find_last_of("/") + 1) + ":" +
             std::to_string(line) + " code:" + std::to_string(error_code_);
}

Exception::~Exception() {}

const char* Exception::what(void) const noexcept { return message_.c_str(); }

int Exception::GetErrorCode() const { return error_code_; }

}  // namespace pkgmgr_common
