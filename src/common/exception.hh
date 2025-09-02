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

#ifndef PKGMGR_INFO_COMMON_EXCEPTION_HH_
#define PKGMGR_INFO_COMMON_EXCEPTION_HH_

#include <exception>
#include <string>

#undef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))

#define THROW(error) \
    throw pkgmgr_common::Exception(error, __FUNCTION__, __LINE__)

namespace pkgmgr_common {

class EXPORT_API Exception : public std::exception {
 public:
  explicit Exception(int error_code, std::string file, int line);
  virtual ~Exception();

  virtual const char* what(void) const noexcept;
  int GetErrorCode() const;

 private:
  int error_code_;
  std::string message_;
};

}  // namespace pkgmgr_common

#endif  // PKGMGR_INFO_COMMON_EXCEPTION_HH_
