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

#include <shared_mutex>
#include <vector>

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"

namespace pkgmgr_common {
namespace database {

QueryHandler::QueryHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

QueryHandler::~QueryHandler() {}

void QueryHandler::SetQuery(std::vector<std::string> query) {
  query_ = std::move(query);
}

std::string QueryHandler::GetString() { return std::string(); }
int QueryHandler::GetInt() { return 0; }
int QueryHandler::GetRecordCount() { return 0; }

std::vector<std::vector<std::string>> QueryHandler::GetResult() {
  return std::move(result_);
}

int QueryHandler::Execute() {
  std::shared_lock<std::shared_timed_mutex> s(lock_);
  if (!Connect()) {
    _LOGE("Failed to connect database");
    return PMINFO_R_ERROR;
  }
  if (query_.size() == 0) {
    _LOGE("Empty query");
    return PMINFO_R_ERROR;
  }

  int ret = PMINFO_R_ERROR;
  std::vector<std::pair<sqlite3*, uid_t>> conn_list = GetConnection();
  if (GetOpType() == OPERATION_TYPE_READ) {
    for (auto& conn : conn_list) {
      GList* list = nullptr;
      int row = 0;
      int col = 0;

      ret = get_query_result(conn.first, query_[0].c_str(), &list, &row, &col);
      if (ret == PMINFO_R_ERROR) {
        _LOGE("Failed to execute query");
        return ret;
      }

      GList* tmp = list;
      for (int i = 0; i < row; ++i) {
        std::vector<std::string> vt;
        for (int j = 0; j < col; ++j) {
          vt.emplace_back(reinterpret_cast<char *>(tmp->data));
          tmp = tmp->next;
        }
        result_.emplace_back(std::move(vt));
      }

      g_list_free_full(list, free);
    }
    return ret;
  } else {
    const char **queries = (const char **)calloc(query_.size(), sizeof(char *));
    if (queries == nullptr) {
      _LOGE("Out of memory");
      return PMINFO_R_ERROR;
    }

    int i = 0;
    for (const auto& query : query_)
      queries[i++] = query.c_str();

    for (auto& conn : conn_list) {
      ret = execute_write_queries(conn.first, queries, query_.size());
      if (ret != PMINFO_R_OK) {
        _LOGE("Failed to execute");
        break;
      }
    }
    free(queries);
    return ret;
  }

  return ret;
}

}  // namespace database
}  // namespace pkgmgr_common
