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
#include <tuple>
#include <vector>

#include "cache_flag.hh"
#include "db_handle_provider.hh"
#include "pkgmgr_query_index.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"
#include "shm_manager.hh"
#include "utils/logging.hh"

namespace {

constexpr const char query_appinfo_get_localed_label[] =
    "SELECT COALESCE((SELECT app_label FROM package_app_localized_info "
    "WHERE app_id=? AND app_locale=?),"
    "(SELECT app_label FROM package_app_localized_info WHERE "
    "app_id=? AND app_locale='No Locale'))";

constexpr const char query_appinfo_get_datacontrol_info[] =
    "SELECT app_id, access FROM "
    "package_app_data_control WHERE "
    "providerid=? AND type=?";

constexpr const char query_appinfo_get_datacontrol_appid[] =
    "SELECT app_id FROM package_app_data_control "
    "WHERE providerid=?";

constexpr const char query_appinfo_get_datacontrol_trusted_info[] =
    "SELECT app_id, trusted FROM package_app_data_control "
    "WHERE providerid=? AND type=?";

constexpr const char query_appinfo_get_datacontrol_privileges[] =
    "SELECT privilege FROM package_app_data_control_privilege "
    "WHERE providerid=? AND type=?";

constexpr const char query_appinfo_get_appcontrol_privileges[] =
    "SELECT app_control, privilege FROM package_app_app_control_privilege "
    "WHERE app_id=?";

constexpr const char query_plugininfo_get_appids[] =
    "SELECT appid FROM "
    "package_plugin_info WHERE pkgid=? AND "
    "plugin_type=? AND plugin_name=?";

constexpr const char query_get_pkg_updateinfo_1[] =
    "SELECT package, update_version, update_type "
    "FROM package_update_info";
constexpr const char query_get_pkg_updateinfo_2[] =
    "SELECT package, update_version, update_type "
    "FROM package_update_info WHERE package=?";

constexpr const char query_pkginfo_set_usr_installed_storage_1[] =
    "UPDATE package_info SET installed_storage=?, external_path=? "
    "WHERE package=?";
constexpr const char query_pkginfo_set_usr_installed_storage_2[] =
    "UPDATE package_app_info SET app_installed_storage=?, "
    "app_external_path=? WHERE package=?";

constexpr const char query_certinfo_compare_pkg_certinfo[] =
    "SELECT package, "
    "COALESCE(author_signer_cert, -1) FROM package_cert_info WHERE "
    "package IN (?, ?)";

constexpr const char query_certinfo_compare_app_certinfo[] =
    "SELECT app_id, package FROM "
    "package_app_info WHERE app_id IN (?, ?)";

constexpr const char query_pkginfo_delete_certinfo[] =
    "DELETE FROM package_cert_info WHERE package=?";

// For pkgmgr_parser
constexpr const char query_insert_package_plugin_execution_info[] =
    "INSERT INTO package_plugin_info "
    "(pkgid, appid, plugin_type, plugin_name) "
    "VALUES (?, ?, ?, ?)";

constexpr const char query_delete_package_plugin_execution_info[] =
    "DELETE FROM package_plugin_info WHERE pkgid=?";

constexpr const char query_update_global_app_disable[] =
    "INSERT OR REPLACE INTO package_app_info_for_uid ("
    "  app_id, uid, is_disabled, is_splash_screen_enabled) "
    "VALUES (?, ?, ?,"
    "  (SELECT app_splash_screen_display FROM package_app_info"
    "   WHERE app_id=?))";

constexpr const char query_update_app_disable_info[] =
    "UPDATE package_app_info SET app_disable=? "
    "WHERE app_id=?";

constexpr const char query_update_pkg_disable_info[] =
    "UPDATE package_info SET package_disable=? "
    "WHERE package=?";

constexpr const char query_update_global_app_splash_screen_display_info[] =
    "INSERT OR REPLACE INTO package_app_info_for_uid("
    "  app_id, uid, is_splash_screen_enabled) "
    "VALUES (?, ?, ?)";

constexpr const char query_update_app_splash_screen_display_info[] =
    "UPDATE package_app_info SET app_splash_screen_display=? "
    "WHERE app_id=?";

constexpr const char query_update_app_label_info[] =
    "UPDATE package_app_localized_info SET app_label=? "
    "WHERE app_id=? AND app_label IS NOT NULL";

constexpr const char query_update_app_icon_info[] =
    "UPDATE package_app_localized_info SET app_icon=? "
    "WHERE app_id=? AND app_icon IS NOT NULL";

constexpr const char query_update_tep_info[] =
    "UPDATE package_info SET package_tep_name=? "
    "WHERE package=?";

constexpr const char query_register_pkg_update_info[] =
    "UPDATE package_update_info "
    "SET update_version=?, update_type=? "
    "WHERE package=?";

constexpr const char query_unregister_pkg_update_info[] =
    "UPDATE package_update_info "
    "SET update_type='none' WHERE package=?";

constexpr const char query_unregister_all_pkg_update_info[] =
    "UPDATE package_update_info "
    "SET update_type='none'";

constexpr char query_update_RO_to_RW_package_info[] =
    "UPDATE package_info "
    "SET package_preload='false', package_system='false', "
    "package_update='false' "
    "WHERE package=?";

constexpr char query_update_RW_to_RO_updated_package_info[] =
    "UPDATE package_info "
    "SET package_preload='true', package_system='true', package_update='true' "
    "WHERE package=?";

class QueryMaker {
 public:
  using CacheChangeFlag = pkgmgr_server::database::CacheChangeFlag;
  std::vector<std::tuple<const char*, CacheChangeFlag, int>> query_raw_ = {
      {query_appinfo_get_localed_label, CacheChangeFlag::NONE, 0},
      {query_appinfo_get_datacontrol_info, CacheChangeFlag::NONE, 0},
      {query_appinfo_get_datacontrol_appid, CacheChangeFlag::NONE, 0},
      {query_appinfo_get_datacontrol_trusted_info, CacheChangeFlag::NONE, 0},
      {query_appinfo_get_datacontrol_privileges, CacheChangeFlag::NONE, 0},
      {query_appinfo_get_appcontrol_privileges, CacheChangeFlag::NONE, 0},
      {query_plugininfo_get_appids, CacheChangeFlag::NONE, 0},
      {query_get_pkg_updateinfo_1, CacheChangeFlag::NONE, 0},
      {query_get_pkg_updateinfo_2, CacheChangeFlag::NONE, 0},
      {query_pkginfo_set_usr_installed_storage_1, CacheChangeFlag::PKG, 2},
      {query_pkginfo_set_usr_installed_storage_2, CacheChangeFlag::APPBYPKG, 2},
      {query_certinfo_compare_pkg_certinfo, CacheChangeFlag::NONE, 0},
      {query_certinfo_compare_app_certinfo, CacheChangeFlag::NONE, 0},
      {query_pkginfo_delete_certinfo, CacheChangeFlag::NONE, 0},

      {query_insert_package_plugin_execution_info, CacheChangeFlag::PKG, 0},
      {query_delete_package_plugin_execution_info, CacheChangeFlag::PKG, 0},
      {query_update_global_app_disable, CacheChangeFlag::APP, 0},
      {query_update_app_disable_info, CacheChangeFlag::APP, 1},
      {query_update_pkg_disable_info, CacheChangeFlag::PKG, 1},
      {query_update_global_app_splash_screen_display_info, CacheChangeFlag::APP,
       0},
      {query_update_app_splash_screen_display_info, CacheChangeFlag::APP, 1},
      {query_update_app_label_info, CacheChangeFlag::APP, 1},
      {query_update_app_icon_info, CacheChangeFlag::APP, 1},
      {query_update_tep_info, CacheChangeFlag::PKG, 1},
      {query_register_pkg_update_info, CacheChangeFlag::NONE, 0},
      {query_unregister_pkg_update_info, CacheChangeFlag::NONE, 0},
      {query_unregister_all_pkg_update_info, CacheChangeFlag::NONE, 0},
      {query_update_RO_to_RW_package_info, CacheChangeFlag::PKG, 0},
      {query_update_RW_to_RO_updated_package_info, CacheChangeFlag::PKG, 0},
  };

  const std::tuple<const char*, CacheChangeFlag, int>& GetQueryInfo(int index) {
    return query_raw_[index];
  }
};

QueryMaker __query_maker;

}  // namespace

namespace pkgmgr_server {
namespace database {

QueryHandler::QueryHandler(uid_t uid, int pid)
    : AbstractDBHandler(uid, pid), uid_(uid) {}

QueryHandler::~QueryHandler() {}

void QueryHandler::SetQueryArgs(
    std::vector<pkgmgr_common::parcel::QueryArgs> query_args) {
  query_args_ = std::move(query_args);
}

std::string QueryHandler::GetString() { return std::string(); }
int QueryHandler::GetInt() { return 0; }
int QueryHandler::GetRecordCount() { return 0; }

std::vector<pkgmgr_common::parcel::StrArgs> QueryHandler::GetResult() {
  return std::move(result_);
}

int QueryHandler::ExecuteReadQuery(
    const std::vector<std::string>& queries,
    const std::vector<std::vector<std::optional<std::string>>>& args_list) {
  std::shared_lock<std::shared_mutex> s(lock_);
  if (!Connect()) {
    LOG(ERROR) << "Failed to connect database";
    return PMINFO_R_ERROR;
  }

  const auto& conn_list = GetConnection();
  int ret = PMINFO_R_ERROR;
  for (const auto& conn : conn_list) {
    int i = 0;
    for (auto& q : queries) {
      std::vector<std::vector<std::optional<std::string>>> result;
      ret = internal::GetQueryResult(conn.first, q, args_list[i++], result);
      if (ret == PMINFO_R_ERROR) {
        LOG(ERROR) << "Failed to execute query";
        return ret;
      }

      for (auto& r : result) {
        result_.push_back(std::move(r));
      }
    }
  }

  return ret;
}

int QueryHandler::ExecuteWriteQuery(
    const std::vector<std::string>& queries,
    const std::vector<std::vector<std::optional<std::string>>>& args_list,
    const std::vector<std::pair<CacheChangeFlag, std::string>>& changes) {
  std::unique_lock<std::shared_mutex> u(lock_);
  if (!Connect()) {
    LOG(ERROR) << "Failed to connect database";
    return PMINFO_R_ERROR;
  }

  const auto& conn_list = GetConnection();
  int ret = PMINFO_R_ERROR;
  bool is_writer = shared_memory::ShmManager::IsWriter(GetPID());
  for (const auto& conn : conn_list) {
    ret = internal::ExecuteWriteQueries(conn.first, queries, args_list);
    if (ret != PMINFO_R_OK) {
      LOG(ERROR) << "Failed to execute";
      break;
    }
  }

  if (ret != PMINFO_R_OK || is_writer || changes.size() == 0 ||
      CacheFlag::GetStatus() != CacheFlag::Status::PREPARED)
    return ret;

  bool success = true;
  CacheFlag::SetStatus(CacheFlag::Status::PREPARING);
  auto lock = CacheFlag::GetWriterLock();
  for (auto& conn : conn_list) {
    auto& shm_manager = shared_memory::ShmManager::GetInst(conn.second);
    for (const auto& [flag, name] : changes) {
      switch (flag) {
        case CacheChangeFlag::PKG:
          success = shm_manager.UpdatePkg(conn.first, uid_, name, GetLocale());
          break;
        case CacheChangeFlag::APP:
          success = shm_manager.UpdateApp(conn.first, uid_, name, GetLocale());
          break;
        case CacheChangeFlag::APPBYPKG:
          success =
              shm_manager.UpdateAppByPkgid(conn.first, uid_, name, GetLocale());
          break;
        default:
          break;
      }

      if (!success) {
        LOG(ERROR) << "Write query failed. " << static_cast<int>(flag) << ' '
                   << name;
        break;
      }
    }

    if (!success) {
      shm_manager.TrimCache();
      break;
    }
  }

  CacheFlag::SetStatus(success ? CacheFlag::Status::PREPARED
                               : CacheFlag::Status::UNPREPARED);

  return PMINFO_R_OK;
}

int QueryHandler::Execute() {
  std::vector<std::string> queries;
  std::vector<std::vector<std::optional<std::string>>> args_list;
  std::vector<std::pair<CacheChangeFlag, std::string>> changes;
  for (auto& [queryIndex, args] : query_args_) {
    const auto& query_info = __query_maker.GetQueryInfo(queryIndex);
    const char* query = std::get<0>(query_info);
    if (query == nullptr) {
      LOG(ERROR) << "Failed to get query";
      return PMINFO_R_ERROR;
    }

    queries.push_back(query);
    args_list.push_back(args);

    if (GetOpType() == pkgmgr_common::DBOperationType::OPERATION_TYPE_READ)
      continue;

    CacheChangeFlag flag = std::get<1>(query_info);
    if (flag == CacheChangeFlag::NONE) continue;

    /* Cache changed query steps */
    unsigned int idx = std::get<2>(query_info);
    if (args.size() <= idx) {
      LOG(ERROR) << "Invalid query argument";
      return PMINFO_R_ERROR;
    }

    if (!args[idx]) continue;

    changes.emplace_back(std::make_pair(flag, *args[idx]));
  }

  if (GetOpType() == pkgmgr_common::DBOperationType::OPERATION_TYPE_READ) {
    int ret = ExecuteReadQuery(queries, args_list);
    return ret;
  } else {
    int ret = ExecuteWriteQuery(queries, args_list, changes);
    return ret;
  }
}

}  // namespace database
}  // namespace pkgmgr_server
