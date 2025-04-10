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

#ifndef FILTER_CHECKER_FACTORY_HH_
#define FILTER_CHECKER_FACTORY_HH_

#include <memory>
#include <unordered_map>

#include "pkg_filter_checker_base.hh"
#include "app_filter_checker_base.hh"

namespace pkgmgr_common {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API FilterCheckerProvider {
 public:
  static FilterCheckerProvider& GetInst();
  ~FilterCheckerProvider() = default;
  IPkgFilterChecker* GetPkgFilterChecker(int id);
  IAppFilterChecker* GetAppFilterChecker(int id);

 private:
  FilterCheckerProvider();
  std::unordered_map<int, std::unique_ptr<IPkgFilterChecker>> pkg_checker_map_;
  std::unordered_map<int, std::unique_ptr<IAppFilterChecker>> app_checker_map_;

  std::unique_ptr<IPkgFilterChecker> default_pkg_checker;
  std::unique_ptr<IAppFilterChecker> default_app_checker;
};

}  // namespace pkgmgr_common

#endif  // FILTER_CHECKER_BASE_HH_
