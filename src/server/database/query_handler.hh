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

#ifndef QUERY_HANDLER_HH_
#define QUERY_HANDLER_HH_

#include <sys/types.h>

#include <string>
#include <vector>

#include "abstract_db_handler.hh"
#include "db_type.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"
#include "query_parcelable.hh"

namespace pkgmgr_server {
namespace database {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

enum class CacheChangeFlag { NONE, PKG, APP, APPBYPKG };

class EXPORT_API QueryHandler : public AbstractDBHandler {
 public:
  QueryHandler(uid_t uid, int pid);
  ~QueryHandler();
  void SetQueryArgs(std::vector<pkgmgr_common::parcel::QueryArgs> query_args);
  bool BindString(std::string value);
  bool BindInt(int value);
  std::string GetString();
  int GetInt();
  int GetRecordCount();
  int Execute() override;
  std::vector<pkgmgr_common::parcel::StrArgs> GetResult();

 private:
  int ExecuteReadQuery(
      const std::vector<std::string>& queries,
      const std::vector<std::vector<std::optional<std::string>>>& args_list);
  int ExecuteWriteQuery(
      const std::vector<std::string>& queries,
      const std::vector<std::vector<std::optional<std::string>>>& args_list,
      const std::vector<std::pair<CacheChangeFlag, std::string>>& changes);

  uid_t uid_;
  std::vector<std::string> query_;
  std::vector<pkgmgr_common::parcel::QueryArgs> query_args_;
  std::vector<pkgmgr_common::parcel::StrArgs> result_;
};

}  // namespace database
}  // namespace pkgmgr_server

#endif  // QUERY_HANDLER_HH_
