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

#include "query_handler.hh"

#include "pkgmgrinfo_internal.h"

namespace pkgmgr_common {
namespace database {

QueryHandler::QueryHandler(uid_t uid) : AbstractDBHandler(uid), uid_(uid) {}

QueryHandler::~QueryHandler() {}

void QueryHandler::SetQuery(std::vector<std::string> query) {
  query_ = std::move(query);
}

std::string QueryHandler::GetString() { return std::string(); }
int QueryHandler::GetInt() { return 0; }
int QueryHandler::GetRecordCount() { return 0; }

std::vector<std::vector<std::string>>&& QueryHandler::GetResult() {
  return std::move(result_);
}

bool QueryHandler::Execute() {
  if (!Connect()) return false;

  // TODO: db handle should be delivered
  GList* list =nullptr;
  int row = 0;
  int col = 0;
  if (query_.size() == 0)
    return false;

  if (GetOpType() == OPERATION_TYPE_READ) {
    int ret = get_query_result(GetConnection(), query_[0].c_str(), &list, &row, &col);
    if (ret != PMINFO_R_OK) {
      // TODO: error log
      return false;
    }

    result_.clear();
    result_.resize(row);
    GList* tmp = list;
    for (int i = 0; i < row; ++i) {
      for (int j = 0; j < col; ++j) {
        result_[i].emplace_back(reinterpret_cast<char *>(tmp->data));
        tmp = tmp->next;
      }
    }

    g_list_free(list);
    return true;
  } else {
    result_.clear();
    result_.resize(1);
    const char **queries = (const char **)calloc(query_.size(), sizeof(char *));
    if (queries == nullptr)
      return false;

    int i = 0;
    for (const auto& query : query_)
      queries[i++] = query.c_str();

    int ret = execute_write_queries(GetConnection(), queries, query_.size());
    if (ret != 0)
      result_[0].emplace_back("FAIL");
    else
      result_[0].emplace_back("SUCCESS");
    free(queries);
    return true;
  }
}

}  // namespace database
}  // namespace pkgmgr_common
