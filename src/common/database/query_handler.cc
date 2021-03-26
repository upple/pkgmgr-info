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
#include "pkgmgr_query_index.h"

namespace {

constexpr const char query_appinfo_get_localed_label[] =
    "SELECT COALESCE((SELECT app_label FROM package_app_localized_info "
    "WHERE app_id=%Q AND app_locale=%Q),"
    "(SELECT app_label FROM package_app_localized_info WHERE "
    "app_id=%Q AND app_locale='No Locale'))";

constexpr const char query_appinfo_get_datacontrol_info[] =
    "SELECT app_id, access FROM "
    "package_app_data_control WHERE "
    "providerid=%Q AND type=%Q";

constexpr const char query_appinfo_get_datacontrol_appid[] =
    "SELECT app_id FROM package_app_data_control "
    "WHERE providerid=%Q";

constexpr const char query_appinfo_get_datacontrol_trusted_info[] =
    "SELECT app_id, trusted FROM package_app_data_control "
    "WHERE providerid=%Q AND type=%Q";

constexpr const char query_appinfo_get_datacontrol_privileges[] =
    "SELECT privilege FROM package_app_data_control_privilege "
    "WHERE providerid=%Q AND type=%Q";

constexpr const char query_appinfo_get_appcontrol_privileges[] =
    "SELECT app_control, privilege FROM package_app_app_control_privilege "
    "WHERE app_id=%Q";

constexpr const char query_plugininfo_get_appids[] =
    "SELECT appid FROM "
    "package_plugin_info WHERE pkgid=%Q AND "
    "plugin_type=%Q AND plugin_name=%Q";

constexpr const char query_get_pkg_updateinfo_1[] =
    "SELECT package, update_version, update_type "
    "FROM package_update_info";
constexpr const char query_get_pkg_updateinfo_2[] =
    "SELECT package, update_version, update_type "
    "FROM package_update_info WHERE package=%Q";

constexpr const char query_pkginfo_set_usr_installed_storage_1[] =
    "UPDATE package_info SET installed_storage=%Q, external_path=%Q "
    "WHERE package=%Q";
constexpr const char query_pkginfo_set_usr_installed_storage_2[] =
    "UPDATE package_app_info SET app_installed_storage=%Q, "
    "app_external_path=%Q WHERE package=%Q";

constexpr const char query_certinfo_compare_pkg_certinfo[] =
    "SELECT package, "
    "COALESCE(author_signer_cert, -1) FROM package_cert_info WHERE "
    "package IN (%Q, %Q)";

constexpr const char query_certinfo_compare_app_certinfo[] =
    "SELECT app_id, package FROM "
    "package_app_info WHERE app_id IN (%Q, %Q)";

constexpr const char query_pkginfo_delete_certinfo[] =
    "UPDATE package_cert_info SET "
    "package_count = package_count - 1 WHERE package=%Q";

// For pkgmgr_parser
constexpr const char query_insert_package_plugin_execution_info[] =
    "INSERT INTO package_plugin_info "
    "(pkgid, appid, plugin_type, plugin_name) "
    "VALUES (%Q, %Q, %Q, %Q)";

constexpr const char query_delete_package_plugin_execution_info[] =
    "DELETE FROM package_plugin_info WHERE pkgid=%Q";

constexpr const char query_update_global_app_disable[] =
    "INSERT OR REPLACE INTO package_app_info_for_uid ("
    "  app_id, uid, is_disabled, is_splash_screen_enabled) "
    "VALUES (%Q, %Q, %Q,"
    "  (SELECT app_splash_screen_display FROM package_app_info"
    "   WHERE app_id=%Q))";

constexpr const char query_update_app_disable_info[] =
    "UPDATE package_app_info SET app_disable=%Q "
    "WHERE app_id=%Q";

constexpr const char query_update_pkg_disable_info[] =
    "UPDATE package_info SET package_disable=%Q "
    "WHERE package=%Q";

constexpr const char query_update_global_app_splash_screen_display_info[] =
    "INSERT OR REPLACE INTO package_app_info_for_uid("
    "  app_id, uid, is_splash_screen_enabled) "
    "VALUES (%Q, %Q, %Q)";

constexpr const char query_update_app_splash_screen_display_info[] =
    "UPDATE package_app_info SET app_splash_screen_display=%Q "
    "WHERE app_id=%Q";

constexpr const char query_update_app_label_info[] =
    "UPDATE package_app_localized_info SET app_label=%Q "
    "WHERE app_id=%Q AND app_label IS NOT NULL";

constexpr const char query_update_app_icon_info[] =
    "UPDATE package_app_localized_info SET app_icon=%Q "
    "WHERE app_id=%Q AND app_icon IS NOT NULL";

constexpr const char query_update_tep_info[] =
    "UPDATE package_info SET package_tep_name=%Q "
    "WHERE package=%Q";

constexpr const char query_register_pkg_update_info[] =
    "UPDATE package_update_info "
    "SET update_version=%Q, update_type=%Q "
    "WHERE package=%Q";

constexpr const char query_unregister_pkg_update_info[] =
    "UPDATE package_update_info "
    "SET update_type='none' WHERE package=%Q";

constexpr const char query_unregister_all_pkg_update_info[] =
    "UPDATE package_update_info "
    "SET update_type='none'";

class QueryMaker {
 public:
  std::vector<const char*> query_raw_ = {
    query_appinfo_get_localed_label,
    query_appinfo_get_datacontrol_info,
    query_appinfo_get_datacontrol_appid,
    query_appinfo_get_datacontrol_trusted_info,
    query_appinfo_get_datacontrol_privileges,
    query_appinfo_get_appcontrol_privileges,
    query_plugininfo_get_appids,
    query_get_pkg_updateinfo_1,
    query_get_pkg_updateinfo_2,
    query_pkginfo_set_usr_installed_storage_1,
    query_pkginfo_set_usr_installed_storage_2,
    query_certinfo_compare_pkg_certinfo,
    query_certinfo_compare_app_certinfo,
    query_pkginfo_delete_certinfo,

    query_insert_package_plugin_execution_info,
    query_delete_package_plugin_execution_info,
    query_update_global_app_disable,
    query_update_app_disable_info,
    query_update_pkg_disable_info,
    query_update_global_app_splash_screen_display_info,
    query_update_app_splash_screen_display_info,
    query_update_app_label_info,
    query_update_app_icon_info,
    query_update_tep_info,
    query_register_pkg_update_info,
    query_unregister_pkg_update_info,
    query_unregister_all_pkg_update_info,
  };

  std::vector<unsigned int> arg_cnt_ = {
    3,  // query_appinfo_get_localed_label
    2,  // query_appinfo_get_datacontrol_info
    1,  // query_appinfo_get_datacontrol_appid
    2,  // query_appinfo_get_datacontrol_trusted_info
    2,  // query_appinfo_get_datacontrol_privileges
    1,  // query_appinfo_get_appcontrol_privileges
    3,  // query_plugininfo_get_appids
    0,  // query_get_pkg_updateinfo_1
    1,  // query_get_pkg_updateinfo_2
    3,  // query_pkginfo_set_usr_installed_storage_1
    3,  // query_pkginfo_set_usr_installed_storage_2
    2,  // query_certinfo_compare_pkg_certinfo
    2,  // query_certinfo_compare_app_certinfo
    1,  // query_pkginfo_delete_certinfo

    4,  // query_insert_package_plugin_execution_info,
    1,  // query_delete_package_plugin_execution_info,
    4,  // query_update_global_app_disable,
    2,  // query_update_app_disable_info,
    2,  // query_update_pkg_disable_info,
    3,  // query_update_global_app_splash_screen_display_info,
    2,  // query_update_app_splash_screen_display_info,
    2,  // query_update_app_label_info,
    2,  // query_update_app_icon_info,
    2,  // query_update_tep_info,
    3,  // query_register_pkg_update_info,
    1,  // query_unregister_pkg_update_info,
    0,  // query_unregister_all_pkg_update_info,
  };

  std::string Make(int index, const std::vector<std::string>& args) {
    if (index < 0 || index >= QUERY_INDEX_MAX)
      return "";
    const char* raw = query_raw_[index];
    char* query = nullptr;

    if (arg_cnt_[index] != args.size())
      return "";

    switch (arg_cnt_[index]) {
      case 0:
        query = sqlite3_mprintf(raw);
        break;

      case 1:
        query = sqlite3_mprintf(raw, args[0].c_str());
        break;

      case 2:
        query = sqlite3_mprintf(raw, args[0].c_str(), args[1].c_str());
        break;

      case 3:
        query = sqlite3_mprintf(raw, args[0].c_str(), args[1].c_str(),
            args[2].c_str());
        break;

      case 4:
        query = sqlite3_mprintf(raw, args[0].c_str(), args[1].c_str(),
            args[2].c_str(), args[3].c_str());
        break;

      case 5:
        query = sqlite3_mprintf(raw, args[0].c_str(), args[1].c_str(),
            args[2].c_str(), args[3].c_str(), args[4].c_str());
        break;

      case 6:
        query = sqlite3_mprintf(raw, args[0].c_str(), args[1].c_str(),
            args[2].c_str(), args[3].c_str(), args[4].c_str(),
            args[5].c_str());
        break;

      case 7:
        query = sqlite3_mprintf(raw, args[0].c_str(), args[1].c_str(),
            args[2].c_str(), args[3].c_str(), args[4].c_str(),
            args[5].c_str(), args[6].c_str());
        break;
    }

    if (query == nullptr)
      return "";

    std::string ret = query;
    sqlite3_free(query);

    return ret;
  }
};

QueryMaker __query_maker;

}  // namespace

namespace pkgmgr_common {
namespace database {

QueryHandler::QueryHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

QueryHandler::~QueryHandler() {}

void QueryHandler::SetQueryArgs(
    std::vector<std::pair<int, std::vector<std::string>>> query_args) {
  query_args_ = std::move(query_args);
}

std::string QueryHandler::GetString() { return std::string(); }
int QueryHandler::GetInt() { return 0; }
int QueryHandler::GetRecordCount() { return 0; }

std::vector<std::vector<std::string>> QueryHandler::GetResult() {
  return std::move(result_);
}

int QueryHandler::MakeQuery() {
  query_.clear();
  for (auto& i : query_args_) {
    std::string q = __query_maker.Make(i.first, i.second);
    if (q.empty())
      return -1;
    query_.push_back(std::move(q));
  }

  return 0;
}

int QueryHandler::Execute() {
  std::shared_lock<std::shared_timed_mutex> s(lock_);
  if (!Connect()) {
    _LOGE("Failed to connect database");
    return PMINFO_R_ERROR;
  }

  if (MakeQuery() != 0)
    return PMINFO_R_ERROR;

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
