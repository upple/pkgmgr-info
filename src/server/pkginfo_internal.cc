/*
 * Copyright (c) 2023 Samsung Electronics Co., Ltd All Rights Reserved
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

#include <ctype.h>
#include <glib.h>
#include <linux/limits.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/smack.h>
#include <sys/stat.h>
#include <system_info.h>
#include <unistd.h>

#include <map>
#include <optional>
#include <queue>
#include <set>
#include <string>
#include <string_view>

#include "pkgmgr-info.h"
#include "pkgmgr_info_handle.hh"
#include "pkgmgr_info_handle_writer.hh"
#include "pkgmgr_parser.h"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_private.h"

namespace {

using LocalizedInfo =
    std::tuple<const char*, const char*, const char*, const char*,
               std::pair<const char*, std::optional<std::string>>>;

constexpr const char LDPI[] = "ldpi";
constexpr const char MDPI[] = "mdpi";
constexpr const char HDPI[] = "hdpi";
constexpr const char XHDPI[] = "xhdpi";
constexpr const char XXHDPI[] = "xxhdpi";

constexpr const int LDPI_MIN = 0;
constexpr const int LDPI_MAX = 240;
constexpr const int MDPI_MIN = 241;
constexpr const int MDPI_MAX = 300;
constexpr const int HDPI_MIN = 301;
constexpr const int HDPI_MAX = 380;
constexpr const int XHDPI_MIN = 381;
constexpr const int XHDPI_MAX = 480;
constexpr const int XXHDPI_MIN = 481;
constexpr const int XXHDPI_MAX = 600;

constexpr const char join_localized_info[] =
    " LEFT OUTER JOIN package_localized_info"
    "  ON pi.package=package_localized_info.package"
    "  AND package_localized_info.package_locale=?";
constexpr const char join_privilege_info[] =
    " LEFT OUTER JOIN package_privilege_info"
    "  ON pi.package=package_privilege_info.package";
constexpr const char join_res_info[] =
    " LEFT OUTER JOIN package_res_info"
    "  ON pi.package=package_res_info.package";
constexpr const char join_metadata[] =
    " LEFT OUTER JOIN package_metadata"
    "  ON pi.package=package_metadata.package";

char* GetAllocatedCString(int idx,
                          const tizen_base::Database::Result::Record& rec) {
  std::optional<std::string> str = rec.GetString(idx);
  if (!str) return nullptr;

  return strdup(str->c_str());
}

const char* GetCString(int idx,
                       const tizen_base::Database::Result::Record& rec) {
  return rec.GetCString(idx);
}

int GetPluginExecutionInfo(const tizen_base::Database& db, const char* pkgid,
                           pkgmgr_common::PkgInfoHandleWriter& writer) {
  auto q = std::move(
      tizen_base::Database::Sql("SELECT pkgid, appid, plugin_type, plugin_name "
                                "FROM package_plugin_info "
                                "WHERE pkgid=?")
          .Bind(pkgid));

  auto r = db.Exec(q);
  if (!r) {
    LOGE("db.Exec failed : %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto& plugin_writer = writer.GetPluginListWriter();
  for (const auto& rec : r) {
    plugin_writer.AddItem()
        .WritePkgid(GetCString(0, rec))
        .WriteAppid(GetCString(1, rec))
        .WritePluginType(GetCString(2, rec))
        .WritePluginName(GetCString(3, rec));
  }

  return PMINFO_R_OK;
}

int GetPrivilege(const tizen_base::Database& db, const char* pkgid,
                 pkgmgr_common::PkgInfoHandleWriter& writer) {
  auto q = std::move(
      tizen_base::Database::Sql(
          "SELECT DISTINCT privilege, type FROM package_privilege_info "
          "WHERE package=?")
          .Bind(pkgid));
  auto r = db.Exec(q);
  if (!r) {
    LOGE("db.Exec failed : %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto& privilege_list_writer = writer.GetPrivilegesListWriter();
  for (const auto& rec : r) {
    privilege_list_writer.AddItem()
        .WriteValue(GetCString(0, rec))
        .WriteType(GetCString(1, rec));
  }

  return PMINFO_R_OK;
}

int GetAppdefinedPrivilege(const tizen_base::Database& db, const char* pkgid,
                           pkgmgr_common::PkgInfoHandleWriter& writer) {
  auto q = std::move(tizen_base::Database::Sql(
                         "SELECT DISTINCT privilege, license, type FROM "
                         "package_appdefined_privilege_info WHERE package=?")
                         .Bind(pkgid));
  auto r = db.Exec(q);
  if (!r) {
    LOGE("db.Exec failed : %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto& privilege_writer = writer.GetAppdefinedPrivilegesListWriter();
  for (const auto& rec : r) {
    privilege_writer.AddItem()
        .WriteType(GetCString(2, rec))
        .WriteValue(GetCString(0, rec))
        .WriteLicense(GetCString(1, rec));
  }

  return PMINFO_R_OK;
}

int GetDependency(const tizen_base::Database& db, const char* pkgid,
                  pkgmgr_common::PkgInfoHandleWriter& writer) {
  auto q = std::move(tizen_base::Database::Sql(
                         "SELECT DISTINCT depends_on, type, required_version "
                         "FROM package_dependency_info WHERE package=?")
                         .Bind(pkgid));
  auto r = db.Exec(q);
  if (!r) {
    LOGE("db.Exec failed : %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto& dependency_writer = writer.GetDependenciesListWriter();
  for (const auto& rec : r) {
    dependency_writer.AddItem()
        .WriteDependsOn(GetCString(0, rec))
        .WriteType(GetCString(1, rec))
        .WriteRequiredVersion(GetCString(2, rec));
  }

  return PMINFO_R_OK;
}

int GetResAllowedPackages(const tizen_base::Database& db, const char* pkgid,
                          pkgmgr_common::PkgInfoHandleWriter& writer) {
  auto q = std::move(tizen_base::Database::Sql(
                         "SELECT DISTINCT allowed_package, required_privilege "
                         "FROM package_res_allowed_package WHERE package=?")
                         .Bind(pkgid));
  auto r = db.Exec(q);
  if (!r) {
    LOGE("db.Exec failed : %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  std::map<std::string, std::vector<std::string>> allowed_packages_map;
  for (const auto& rec : r) {
    const char* package = nullptr;
    const char* privilege = nullptr;

    package = GetCString(0, rec);
    if (!package) continue;

    auto& required_privileges = allowed_packages_map[package];
    privilege = GetCString(1, rec);
    if (!privilege) continue;

    required_privileges.emplace_back(privilege);
  }

  auto& res_allowed_package_list_writer =
      writer.GetResAllowedPackagesListWriter();
  for (auto& it : allowed_packages_map) {
    auto& res_allowed_package_writer =
        res_allowed_package_list_writer.AddItem();
    res_allowed_package_writer.WriteAllowedPackage(it.first.c_str());
    for (const std::string& priv : it.second)
      res_allowed_package_writer.GetRequiredPrivilegeWriter().Write(
          priv.c_str());
  }

  return PMINFO_R_OK;
}

int GetResInfo(const tizen_base::Database& db, const char* pkgid,
               pkgmgr_common::PkgInfoHandleWriter& writer) {
  auto q = std::move(
      tizen_base::Database::Sql("SELECT DISTINCT res_type, res_version, lib "
                                "FROM package_res_info WHERE package=?")
          .Bind(pkgid));
  auto r = db.Exec(q);
  if (!r) {
    LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto rec = r.GetFirstRecord();
  if (!rec) return PMINFO_R_OK;

  if (GetResAllowedPackages(db, pkgid, writer) != PMINFO_R_OK)
    return PMINFO_R_ERROR;

  writer.WriteResType(GetCString(0, *rec));
  writer.WriteResVersion(GetCString(1, *rec));
  writer.WriteLib(GetCString(2, *rec));

  return PMINFO_R_OK;
}

int GetPackageMetadata(const tizen_base::Database& db, const char* pkgid,
                       pkgmgr_common::PkgInfoHandleWriter& writer) {
  auto q = std::move(
      tizen_base::Database::Sql("SELECT md_key, md_value "
                                "FROM package_metadata WHERE package=?")
          .Bind(pkgid));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto& metadata_writer = writer.GetMetadataListWriter();
  for (const auto& rec : r) {
    metadata_writer.AddItem()
        .WriteKey(GetCString(0, rec))
        .WriteValue(GetCString(1, rec));
  }

  return PMINFO_R_OK;
}

void _get_filtered_query(pkgmgrinfo_filter_x* filter, const std::string& locale,
                         uid_t uid, std::string& query,
                         std::vector<std::string>& bind_params) {
  if (!filter) return;

  int joined = 0;
  if (filter->cache_flag) {
    joined = E_PMINFO_PKGINFO_JOIN_LOCALIZED_INFO |
             E_PMINFO_PKGINFO_JOIN_PRIVILEGE_INFO |
             E_PMINFO_PKGINFO_JOIN_RES_INFO | E_PMINFO_PKGINFO_JOIN_METADATA;
  }

  std::string buf = " WHERE 1=1 ";
  GList* tmp_params = nullptr;
  for (GSList* list = filter->list; list; list = list->next) {
    char* condition = nullptr;
    joined |= __get_filter_condition(list->data, uid, &condition, &tmp_params);
    if (condition == nullptr) continue;

    buf += " AND ";
    buf += condition;
    free(condition);
  }

  if (filter->list_pkg_metadata) buf += " AND (";
  for (GSList* list = filter->list_pkg_metadata; list; list = list->next) {
    char* condition = nullptr;
    joined |= __get_pkg_metadata_filter_condition(list->data, &condition,
                                                  &tmp_params);
    if (condition == nullptr) continue;
    buf += condition;
    free(condition);
    buf += " OR ";
  }
  if (filter->list_pkg_metadata) buf += " 1=0)";

  std::string buf2;
  if (joined & E_PMINFO_PKGINFO_JOIN_LOCALIZED_INFO) {
    buf2 += join_localized_info;
    bind_params.push_back(locale);
  }

  if (joined & E_PMINFO_PKGINFO_JOIN_PRIVILEGE_INFO)
    buf2 += join_privilege_info;
  if (joined & E_PMINFO_PKGINFO_JOIN_RES_INFO) buf2 += join_res_info;
  if (joined & E_PMINFO_PKGINFO_JOIN_METADATA) buf2 += join_metadata;

  for (GList* l = tmp_params; l != nullptr; l = l->next)
    bind_params.push_back(reinterpret_cast<const char*>(l->data));

  query = buf2 + buf;
  g_list_free_full(tmp_params, free);
}

bool CheckPackageStorageStatus(pkgmgrinfo_filter_x* tmp_filter) {
  GSList* tmp_list = nullptr;
  pkgmgrinfo_node_x* tmp_node = nullptr;
  int property = -1;

  if (tmp_filter->cache_flag) return false;

  property = _pminfo_pkginfo_convert_to_prop_bool(
      PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE);
  for (tmp_list = tmp_filter->list; tmp_list != nullptr;
       tmp_list = g_slist_next(tmp_list)) {
    tmp_node = reinterpret_cast<pkgmgrinfo_node_x*>(tmp_list->data);
    if (property == tmp_node->prop) {
      if (strcmp(tmp_node->value, "true") == 0)
        return true;
      else
        return false;
    }
  }
  return true;
}

bool CheckPackageDisableFilter(const pkgmgrinfo_filter_x* filter,
                               const char* pkgid, const char* is_disabled) {
  GSList* tmp_list = nullptr;
  pkgmgrinfo_node_x* tmp_node = nullptr;
  int property = -1;

  property =
      _pminfo_pkginfo_convert_to_prop_bool(PMINFO_PKGINFO_PROP_PACKAGE_DISABLE);
  for (tmp_list = filter->list; tmp_list != nullptr;
       tmp_list = g_slist_next(tmp_list)) {
    tmp_node = reinterpret_cast<pkgmgrinfo_node_x*>(tmp_list->data);
    if (property != tmp_node->prop) continue;

    if (strcasecmp(tmp_node->value, is_disabled) == 0) return true;

    if (strcasecmp(is_disabled, "true") == 0)
      LOGW("The package [%s] is disabled", pkgid);

    return false;
  }
  return true;
}

int DoGetPkgInfo(const tizen_base::Database& db, uid_t uid,
                 const std::string& locale, pkgmgrinfo_filter_x* filter,
                 int flag,
                 std::vector<pkgmgr_common::PkgInfoHandle>& pkginfo_list) {
  static const char query_raw[] =
      "SELECT DISTINCT pi.package, pi.installed_storage, pi.external_path, "
      "pi.package_disable";
  static const char query_basic[] =
      ", pi.package_version, pi.install_location, "
      "pi.package_removable, pi.package_preload, pi.package_readonly, "
      "pi.package_update, pi.package_appsetting, pi.package_system, "
      "pi.package_type, pi.package_size, pi.installed_time, "
      "pi.storeclient_id, pi.mainapp_id, pi.package_url, pi.root_path, "
      "pi.csc_path, pi.package_nodisplay, pi.package_api_version, "
      "pi.package_support_disable, pi.package_tep_name, "
      "pi.package_zip_mount_file, pi.package_support_mode, "
      "pi.light_user_switch_mode, pi.first_installed_time";
  static const char query_author[] =
      ", pi.author_name, pi.author_email, pi.author_href";
  static const char query_label[] =
      ", COALESCE("
      "(SELECT package_label FROM package_localized_info WHERE "
      "pi.package=package AND package_locale=?), "
      "(SELECT package_label FROM package_localized_info WHERE "
      "pi.package=package AND package_locale='No Locale'))";
  static const char query_icon[] =
      ", COALESCE("
      "(SELECT package_icon FROM package_localized_info WHERE "
      "pi.package=package AND package_locale=?), "
      "(SELECT package_icon FROM package_localized_info WHERE "
      "pi.package=package AND package_locale='No Locale'))";
  static const char query_description[] =
      ", COALESCE("
      "(SELECT package_description FROM package_localized_info WHERE "
      "pi.package=package AND package_locale=?), "
      "(SELECT package_description FROM package_localized_info WHERE "
      "pi.package=package AND package_locale='No Locale'))";
  static const char query_res_type[] =
      ", (SELECT res_type FROM package_res_info WHERE pi.package=package)";
  static const char query_res_version[] =
      ", (SELECT res_version FROM package_res_info WHERE pi.package=package)";
  static const char query_res_lib[] =
      ", (SELECT lib FROM package_res_info WHERE pi.package=package)";
  static const char query_from_clause[] = " FROM package_info as pi";
  std::vector<std::string> bind_params;
  bool is_check_storage = true;
  const uid_t global_user_uid = GLOBAL_USER;

  if (!static_cast<bool>(db) || locale.empty() || filter == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  is_check_storage = CheckPackageStorageStatus(filter);
  std::string query = query_raw;
  if (flag & PMINFO_APPINFO_GET_BASICINFO) query += query_basic;
  if (flag & PMINFO_PKGINFO_GET_AUTHOR) query += query_author;
  if (flag & PMINFO_PKGINFO_GET_LABEL) {
    query += query_label;
    bind_params.push_back(locale);
  }

  if (flag & PMINFO_PKGINFO_GET_ICON) {
    query += query_icon;
    bind_params.push_back(locale);
  }

  if (flag & PMINFO_PKGINFO_GET_DESCRIPTION) {
    query += query_description;
    bind_params.push_back(locale);
  }

  if (flag & PMINFO_PKGINFO_GET_RES_INFO) {
    query += query_res_type;
    query += query_res_version;
    query += query_res_lib;
  }

  query += query_from_clause;
  std::string constraints;
  _get_filtered_query(filter, locale, uid, constraints, bind_params);

  if (!constraints.empty()) query += constraints;

  auto q = tizen_base::Database::Sql(query);
  for (auto& i : bind_params) q.Bind(i);

  auto r = db.Exec(q);
  if (!r) {
    LOGE("db.Exec failed : %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  for (const auto& rec : r) {
    pkgmgr_common::PkgInfoHandleWriter writer;
    writer.WriteLocale(locale.c_str());
    int idx = 0;
    const char* package = nullptr;
    const char* installed_storage = nullptr;
    const char* external_path = nullptr;
    const char* is_disabled = nullptr;
    writer.WritePackage(package = GetCString(idx++, rec));
    writer.WriteInstalledStorage(installed_storage = GetCString(idx++, rec));
    writer.WriteExternalPath(external_path = GetCString(idx++, rec));
    is_disabled = GetCString(idx++, rec);
    if (flag & PMINFO_APPINFO_GET_BASICINFO) {
      writer.WriteIsDisabled(is_disabled);
      writer.WriteVersion(GetCString(idx++, rec));
      writer.WriteInstallLocation(GetCString(idx++, rec));
      writer.WriteRemovable(GetCString(idx++, rec));
      writer.WritePreload(GetCString(idx++, rec));
      writer.WriteReadonly(GetCString(idx++, rec));
      writer.WriteUpdate(GetCString(idx++, rec));
      writer.WriteAppSetting(GetCString(idx++, rec));
      writer.WriteSystem(GetCString(idx++, rec));
      writer.WriteType(GetCString(idx++, rec));
      writer.WritePackageSize(GetCString(idx++, rec));
      writer.WriteInstalledTime(GetCString(idx++, rec));
      writer.WriteStoreClientId(GetCString(idx++, rec));
      writer.WriteMainAppId(GetCString(idx++, rec));
      writer.WritePackageUrl(GetCString(idx++, rec));
      writer.WriteRootPath(GetCString(idx++, rec));
      writer.WriteCscPath(GetCString(idx++, rec));
      writer.WriteNoDisplaySetting(GetCString(idx++, rec));
      writer.WriteApiVersion(GetCString(idx++, rec));
      writer.WriteSupportDisable(GetCString(idx++, rec));
      writer.WriteTepName(GetCString(idx++, rec));
      writer.WriteZipMountFile(GetCString(idx++, rec));
      writer.WriteSupportMode(GetCString(idx++, rec));
      writer.WriteLightUserSwitchMode(GetCString(idx++, rec));
      writer.WriteFirstInstalledTime(GetCString(idx++, rec));
    }

    writer.WriteForAllUsers((uid != global_user_uid) ? "false" : "true");

    if (GetPluginExecutionInfo(db, package, writer)) return PMINFO_R_ERROR;

    if (flag & PMINFO_PKGINFO_GET_AUTHOR) {
      auto& author_list_writer = writer.GetAuthorListWriter();
      author_list_writer.AddItem()
          .WriteText(GetCString(idx, rec))
          .WriteEmail(GetCString(idx + 1, rec))
          .WriteHref(GetCString(idx + 2, rec));
      idx += 3;
    }

    if (flag & PMINFO_PKGINFO_GET_LABEL) {
      auto& label_list_writer = writer.GetLabelListWriter();
      label_list_writer.AddItem()
          .WriteText(GetCString(idx++, rec))
          .WriteLang(locale.c_str());
    }

    if (flag & PMINFO_PKGINFO_GET_ICON) {
      auto& icon_list_writer = writer.GetIconListWriter();
      icon_list_writer.AddItem()
          .WriteText(GetCString(idx++, rec))
          .WriteLang(locale.c_str());
    }

    if (flag & PMINFO_PKGINFO_GET_DESCRIPTION) {
      auto& description_writer = writer.GetDescriptionListWriter();
      description_writer.AddItem()
          .WriteText(GetCString(idx++, rec))
          .WriteLang(locale.c_str());
    }

    if (flag & PMINFO_PKGINFO_GET_PRIVILEGE) {
      if (GetPrivilege(db, package, writer)) return PMINFO_R_ERROR;
    }

    if (flag & PMINFO_PKGINFO_GET_APPDEFINED_PRIVILEGE) {
      if (GetAppdefinedPrivilege(db, package, writer)) {
        return PMINFO_R_ERROR;
      }
    }

    if (flag & PMINFO_PKGINFO_GET_DEPENDENCY) {
      if (GetDependency(db, package, writer)) return PMINFO_R_ERROR;
    }

    if (flag & PMINFO_PKGINFO_GET_RES_INFO) {
      if (GetResInfo(db, package, writer) < 0) {
        return PMINFO_R_ERROR;
      }
    }

    if (flag & PMINFO_PKGINFO_GET_METADATA) {
      if (GetPackageMetadata(db, package, writer) < 0) return PMINFO_R_ERROR;
    }

    if (is_check_storage &&
        __pkginfo_check_installed_storage(package, installed_storage,
                                          external_path) != PMINFO_R_OK)
      continue;

    if (!CheckPackageDisableFilter(filter, package, is_disabled)) continue;

    pkgmgr_common::PkgInfoHandle handle = writer.ExtractPkgInfo();
    pkginfo_list.emplace_back(std::move(handle));
  }

  return PMINFO_R_OK;
}

int DoGetDependsOn(const tizen_base::Database& db, const std::string& pkgid,
                   std::queue<std::string>& queue,
                   std::set<std::string>& dup_checker,
                   std::vector<dependency_x*>& dep_list) {
  if (dup_checker.find(pkgid) != dup_checker.end()) return PMINFO_R_OK;
  dup_checker.insert(pkgid);

  auto q = std::move(tizen_base::Database::Sql(
                         "SELECT package, depends_on, type, required_version "
                         "FROM package_dependency_info WHERE depends_on=?")
                         .Bind(pkgid));
  auto r = db.Exec(q);

  if (!r) {
    LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  for (const auto& rec : r) {
    auto* req =
        reinterpret_cast<dependency_x*>(calloc(1, sizeof(dependency_x)));
    if (req == nullptr) {
      LOGE("out of memory");
      return PMINFO_R_ERROR;
    }

    req->pkgid = GetAllocatedCString(0, rec);
    req->depends_on = GetAllocatedCString(1, rec);
    req->type = GetAllocatedCString(2, rec);
    req->required_version = GetAllocatedCString(3, rec);

    dep_list.push_back(req);
    queue.push(req->pkgid);
  }

  return PMINFO_R_OK;
}

void __free_depends_on(dependency_x* dep) {
  free(dep->pkgid);
  free(dep->depends_on);
  free(dep->type);
  free(dep->required_version);
  free(dep);
}

int DoExecuteQuery(const tizen_base::Database& db, const std::string& query,
                   const std::vector<std::optional<std::string>>& param) {
  auto q = tizen_base::Database::Sql(query);
  for (auto& p : param) {
    if (p)
      q.Bind(*p);
    else
      q.Bind(std::nullopt);
  }

  auto r = db.Exec(q);
  if (!r) {
    LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  return PMINFO_R_OK;
}

int __check_dpi(const char* dpi_char, int dpi_int) {
  if (dpi_char == nullptr) return -1;

  if (strcasecmp(dpi_char, LDPI) == 0) {
    if (dpi_int >= LDPI_MIN && dpi_int <= LDPI_MAX)
      return 0;
    else
      return -1;
  } else if (strcasecmp(dpi_char, MDPI) == 0) {
    if (dpi_int >= MDPI_MIN && dpi_int <= MDPI_MAX)
      return 0;
    else
      return -1;
  } else if (strcasecmp(dpi_char, HDPI) == 0) {
    if (dpi_int >= HDPI_MIN && dpi_int <= HDPI_MAX)
      return 0;
    else
      return -1;
  } else if (strcasecmp(dpi_char, XHDPI) == 0) {
    if (dpi_int >= XHDPI_MIN && dpi_int <= XHDPI_MAX)
      return 0;
    else
      return -1;
  } else if (strcasecmp(dpi_char, XXHDPI) == 0) {
    if (dpi_int >= XXHDPI_MIN && dpi_int <= XXHDPI_MAX)
      return 0;
    else
      return -1;
  } else
    return -1;
}

void __find_appcontrol_splashscreen_with_dpi(gpointer data,
                                             gpointer user_data) {
  splashscreen_x* ss = (splashscreen_x*)data;
  GList** list = (GList**)user_data;
  int dpi = -1;
  int ret;

  if (ss->operation == nullptr || ss->dpi == nullptr) return;

  ret =
      system_info_get_platform_int("http://tizen.org/feature/screen.dpi", &dpi);
  if (ret != SYSTEM_INFO_ERROR_NONE) return;

  if (__check_dpi(ss->dpi, dpi) != 0) return;

  *list = g_list_prepend(*list, ss);
}

void __find_appcontrol_splashscreen(gpointer data, gpointer user_data) {
  splashscreen_x* ss = (splashscreen_x*)data;
  GList** list = (GList**)user_data;
  splashscreen_x* ss_tmp;
  GList* tmp;

  if (ss->operation == nullptr || ss->dpi) return;

  for (tmp = *list; tmp; tmp = tmp->next) {
    ss_tmp = (splashscreen_x*)tmp->data;
    if (ss_tmp->operation && strcmp(ss_tmp->operation, ss->operation) == 0 &&
        strcmp(ss_tmp->orientation, ss->orientation) == 0)
      return;
  }

  *list = g_list_prepend(*list, ss);
}

gint __compare_splashscreen_with_orientation_dpi(gconstpointer a,
                                                 gconstpointer b) {
  splashscreen_x* ss = (splashscreen_x*)a;
  const char* orientation = (const char*)b;
  int dpi = -1;
  int ret;

  if (ss->operation || ss->dpi == nullptr) return -1;

  ret =
      system_info_get_platform_int("http://tizen.org/feature/screen.dpi", &dpi);
  if (ret != SYSTEM_INFO_ERROR_NONE) return -1;

  if (strcasecmp(ss->orientation, orientation) == 0 &&
      __check_dpi(ss->dpi, dpi) == 0)
    return 0;

  return -1;
}

gint __compare_splashscreen_with_orientation(gconstpointer a, gconstpointer b) {
  splashscreen_x* ss = (splashscreen_x*)a;
  const char* orientation = (const char*)b;

  if (ss->operation || ss->dpi) return -1;

  if (strcasecmp(ss->orientation, orientation) == 0) return 0;

  return -1;
}

splashscreen_x* __find_default_splashscreen(GList* splashscreens,
                                            const char* orientation) {
  GList* tmp;

  tmp = g_list_find_custom(
      splashscreens, orientation,
      (GCompareFunc)__compare_splashscreen_with_orientation_dpi);
  if (tmp) return (splashscreen_x*)tmp->data;

  tmp =
      g_list_find_custom(splashscreens, orientation,
                         (GCompareFunc)__compare_splashscreen_with_orientation);
  if (tmp) return (splashscreen_x*)tmp->data;

  return nullptr;
}

GList* __find_splashscreens(GList* splashscreens) {
  GList* list = nullptr;
  splashscreen_x* ss;

  if (splashscreens == nullptr) return nullptr;

  g_list_foreach(splashscreens, __find_appcontrol_splashscreen_with_dpi, &list);
  g_list_foreach(splashscreens, __find_appcontrol_splashscreen, &list);

  ss = __find_default_splashscreen(splashscreens, "portrait");
  if (ss) list = g_list_prepend(list, ss);
  ss = __find_default_splashscreen(splashscreens, "landscape");
  if (ss) list = g_list_prepend(list, ss);

  return list;
}

int InsertSplashscreenInfo(const tizen_base::Database& db, application_x* app,
                           GList* ss_list) {
  if (app->splashscreens == nullptr) return 0;

  if (ss_list == nullptr) return 0;

  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_app_splash_screen (app_id, src, type,"
      "  orientation, indicatordisplay, operation, color_depth) "
      "VALUES (?, ?, ?, ?, ?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = ss_list; tmp; tmp = tmp->next) {
    splashscreen_x* ss = reinterpret_cast<splashscreen_x*>(tmp->data);
    if (ss == nullptr) continue;
    q.Reset()
        .Bind(app->appid)
        .Bind(ss->src)
        .Bind(ss->type)
        .Bind(ss->orientation)
        .Bind(ss->indicatordisplay)
        .Bind(ss->operation)
        .Bind(ss->color_depth);
    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      return -1;
    }
  }

  return 0;
}

void __trimfunc(GList* trim_list) {
  char* trim_data;
  char* prev = nullptr;
  GList* list = g_list_first(trim_list);

  while (list) {
    trim_data = (char*)list->data;
    if (trim_data) {
      if (prev) {
        if (strcmp(trim_data, prev) == 0) {
          trim_list = g_list_remove(trim_list, trim_data);
          list = g_list_first(trim_list);
          prev = nullptr;
          continue;
        } else
          prev = trim_data;
      } else {
        prev = trim_data;
      }
    }
    list = g_list_next(list);
  }
}

int InsertPackageAppdefinedPrivilegeInfo(const tizen_base::Database& db,
                                         manifest_x* mfx) {
  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_appdefined_privilege_info "
      "(package, privilege, license, type) "
      "VALUES (?, ?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = mfx->appdefined_privileges; tmp; tmp = tmp->next) {
    appdefined_privilege_x* priv =
        reinterpret_cast<appdefined_privilege_x*>(tmp->data);
    if (priv == nullptr) continue;

    q.Reset()
        .Bind(mfx->package)
        .Bind(priv->value)
        .Bind(priv->license)
        .Bind(priv->type);
    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      return -1;
    }
  }

  return 0;
}

int InsertPackageDependencyInfo(const tizen_base::Database& db,
                                manifest_x* mfx) {
  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_dependency_info"
      "  (package, depends_on, type, required_version) "
      "VALUES (?, ?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = mfx->dependencies; tmp; tmp = tmp->next) {
    dependency_x* dep = reinterpret_cast<dependency_x*>(tmp->data);
    if (dep == nullptr) continue;

    q.Reset()
        .Bind(mfx->package)
        .Bind(dep->depends_on)
        .Bind(dep->type)
        .Bind(dep->required_version);

    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      return -1;
    }
  }

  return 0;
}

int InsertMainappLocalizedInfo(const tizen_base::Database& db,
                               application_x* app, const char* locale,
                               const char* label, const char* icon) {
  auto q = std::move(
      tizen_base::Database::Sql(
          "INSERT OR REPLACE INTO package_localized_info ("
          "  package, package_locale, package_label, package_icon,"
          "  package_description, package_license, package_author) "
          "VALUES (?, ?,"
          "  COALESCE((SELECT package_label FROM package_localized_info"
          "            WHERE package=? AND package_locale=?), ?),"
          "  COALESCE((SELECT package_icon FROM package_localized_info"
          "            WHERE package=? AND package_icon=?), ?),"
          "  (SELECT package_description FROM package_localized_info"
          "   WHERE package=? AND package_locale=?),"
          "  (SELECT package_description FROM package_localized_info"
          "   WHERE package=? AND package_locale=?),"
          "  (SELECT package_description FROM package_localized_info"
          "   WHERE package=? AND package_locale=?))")
          .Bind(app->package)
          .Bind(locale)
          .Bind(app->package)
          .Bind(locale)
          .Bind(label)
          .Bind(app->package)
          .Bind(locale)
          .Bind(icon)
          .Bind(app->package)
          .Bind(locale)
          .Bind(app->package)
          .Bind(locale)
          .Bind(app->package)
          .Bind(locale));
  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  return 0;
}

gint __comparefunc(gconstpointer a, gconstpointer b, gpointer userdata) {
  if (a == nullptr || b == nullptr) return 0;
  if (strcmp((char*)a, (char*)b) == 0) return 0;
  if (strcmp((char*)a, (char*)b) < 0) return -1;
  if (strcmp((char*)a, (char*)b) > 0) return 1;
  return 0;
}

GList* __create_locale_list(GList* lbls, GList* lcns, GList* icns, GList* dcns,
                            GList* aths) {
  GList* locale = nullptr;
  GList* tmp;
  label_x* lbl;
  license_x* lcn;
  icon_x* icn;
  description_x* dcn;
  author_x* ath;

  for (tmp = lbls; tmp; tmp = tmp->next) {
    lbl = (label_x*)tmp->data;
    if (lbl == nullptr) continue;
    if (lbl->lang)
      locale = g_list_insert_sorted_with_data(locale, (gpointer)lbl->lang,
                                              __comparefunc, nullptr);
  }
  for (tmp = lcns; tmp; tmp = tmp->next) {
    lcn = (license_x*)tmp->data;
    if (lcn == nullptr) continue;
    if (lcn->lang)
      locale = g_list_insert_sorted_with_data(locale, (gpointer)lcn->lang,
                                              __comparefunc, nullptr);
  }
  for (tmp = icns; tmp; tmp = tmp->next) {
    icn = (icon_x*)tmp->data;
    if (icn == nullptr) continue;
    if (icn->lang)
      locale = g_list_insert_sorted_with_data(locale, (gpointer)icn->lang,
                                              __comparefunc, nullptr);
  }
  for (tmp = dcns; tmp; tmp = tmp->next) {
    dcn = (description_x*)tmp->data;
    if (dcn == nullptr) continue;
    if (dcn->lang)
      locale = g_list_insert_sorted_with_data(locale, (gpointer)dcn->lang,
                                              __comparefunc, nullptr);
  }
  for (tmp = aths; tmp; tmp = tmp->next) {
    ath = (author_x*)tmp->data;
    if (ath == nullptr) continue;
    if (ath->lang)
      locale = g_list_insert_sorted_with_data(locale, (gpointer)ath->lang,
                                              __comparefunc, nullptr);
  }
  __trimfunc(locale);
  return locale;
}

gint __check_icon_resolution(std::string_view orig_icon_path,
                             char** new_icon_path) {
  const char* dpi_path[2];
  std::string modified_iconpath;
  if (orig_icon_path.empty()) return -1;

  int dpi = -1;
  int ret =
      system_info_get_platform_int("http://tizen.org/feature/screen.dpi", &dpi);
  if (ret != SYSTEM_INFO_ERROR_NONE) return -1;

  if (dpi >= LDPI_MIN && dpi <= LDPI_MAX) {
    dpi_path[0] = "LDPI";
    dpi_path[1] = "ldpi";
  } else if (dpi >= MDPI_MIN && dpi <= MDPI_MAX) {
    dpi_path[0] = "MDPI";
    dpi_path[1] = "mdpi";
  } else if (dpi >= HDPI_MIN && dpi <= HDPI_MAX) {
    dpi_path[0] = "HDPI";
    dpi_path[1] = "hdpi";
  } else if (dpi >= XHDPI_MIN && dpi <= XHDPI_MAX) {
    dpi_path[0] = "XHDPI";
    dpi_path[1] = "xhdpi";
  } else if (dpi >= XXHDPI_MIN && dpi <= XXHDPI_MAX) {
    dpi_path[0] = "XXHDPI";
    dpi_path[1] = "xxhdpi";
  } else {
    _LOGE("Unidentified dpi[%d]", dpi);
    return -1;
  }

  auto pos = orig_icon_path.rfind('/');
  if (pos == std::string::npos) return -1;
  std::string_view icon_filename = orig_icon_path.substr(pos);

  for (int i = 0; i < 2; i++) {
    modified_iconpath = std::string(orig_icon_path) + "/" + dpi_path[i] +
                        std::string(icon_filename);
    if (access(modified_iconpath.c_str(), F_OK) != -1) {
      *new_icon_path = strdup(modified_iconpath.c_str());
      return 0;
    }
  }

  return -1;
}

gint __compare_icon(gconstpointer a, gconstpointer b) {
  icon_x* icon = (icon_x*)a;
  char* icon_path;

  if (icon->lang != nullptr && strcasecmp(icon->lang, DEFAULT_LOCALE) != 0)
    return -1;

  if (icon->dpi != nullptr) return -1;

  if (__check_icon_resolution(icon->text, &icon_path) == 0) {
    free(icon->text);
    icon->text = icon_path;
  }

  return 0;
}

gint __compare_icon_with_lang(gconstpointer a, gconstpointer b) {
  icon_x* icon = (icon_x*)a;
  char* lang = (char*)b;
  char* icon_path;

  if (icon->dpi != nullptr) return -1;

  if (strcasecmp(icon->lang, lang) == 0) {
    if (strcasecmp(icon->lang, DEFAULT_LOCALE) == 0) {
      /* icon for no locale. check existance of
       * folder-hierachied default icons
       */
      if (__check_icon_resolution(icon->text, &icon_path) == 0) {
        free(icon->text);
        icon->text = icon_path;
      }
    }
    return 0;
  }

  return -1;
}

gint __compare_icon_with_dpi(gconstpointer a, gconstpointer b) {
  icon_x* icon = (icon_x*)a;
  int dpi = GPOINTER_TO_INT(b);

  if (icon->lang != nullptr && strcasecmp(icon->lang, DEFAULT_LOCALE) != 0)
    return -1;

  if (icon->dpi == nullptr) return -1;

  if (__check_dpi(icon->dpi, dpi) == 0) return 0;

  return -1;
}

gint __compare_icon_with_lang_dpi(gconstpointer a, gconstpointer b) {
  int ret;
  icon_x* icon = (icon_x*)a;
  char* lang = (char*)b;
  int dpi = -1;

  ret =
      system_info_get_platform_int("http://tizen.org/feature/screen.dpi", &dpi);
  if (ret != SYSTEM_INFO_ERROR_NONE) return -1;

  if (strcasecmp(icon->lang, lang) == 0 && __check_dpi(icon->dpi, dpi) == 0)
    return 0;

  return -1;
}

char* __find_icon(GList* icons, const char* lang) {
  GList* tmp;
  icon_x* icon;
  int dpi = 0;
  int ret;

  /* first, find icon whose locale and dpi with given lang and
   * system's dpi has matched
   */
  tmp = g_list_find_custom(icons, lang,
                           (GCompareFunc)__compare_icon_with_lang_dpi);
  if (tmp != nullptr) {
    icon = (icon_x*)tmp->data;
    return (char*)icon->text;
  }

  /* if first has failed, find icon whose locale has matched */
  tmp = g_list_find_custom(icons, lang, (GCompareFunc)__compare_icon_with_lang);
  if (tmp != nullptr) {
    icon = (icon_x*)tmp->data;
    return (char*)icon->text;
  }

  /* if second has failed, find icon whose dpi has matched with
   * system's dpi
   */
  ret =
      system_info_get_platform_int("http://tizen.org/feature/screen.dpi", &dpi);
  if (ret == SYSTEM_INFO_ERROR_NONE) {
    tmp = g_list_find_custom(icons, GINT_TO_POINTER(dpi),
                             (GCompareFunc)__compare_icon_with_dpi);
    if (tmp != nullptr) {
      icon = (icon_x*)tmp->data;
      return (char*)icon->text;
    }
  }

  /* last, find default icon marked as "No Locale" */
  tmp = g_list_find_custom(icons, nullptr, (GCompareFunc)__compare_icon);
  if (tmp != nullptr) {
    icon = (icon_x*)tmp->data;
    return (char*)icon->text;
  }

  return nullptr;
}

void __extract_data(const char* locale, GList* lbls, GList* lcns, GList* icns,
                    GList* dcns, GList* aths, char** label, char** license,
                    char** icon, char** description, char** author) {
  GList* tmp;
  label_x* lbl;
  license_x* lcn;
  description_x* dcn;
  author_x* ath;

  for (tmp = lbls; tmp; tmp = tmp->next) {
    lbl = (label_x*)tmp->data;
    if (lbl == nullptr) continue;
    if (lbl->lang) {
      if (strcmp(lbl->lang, locale) == 0) {
        *label = (char*)lbl->text;
        break;
      }
    }
  }
  for (tmp = lcns; tmp; tmp = tmp->next) {
    lcn = (license_x*)tmp->data;
    if (lcn == nullptr) continue;
    if (lcn->lang) {
      if (strcmp(lcn->lang, locale) == 0) {
        *license = (char*)lcn->text;
        break;
      }
    }
  }

  *icon = __find_icon(icns, locale);

  for (tmp = dcns; tmp; tmp = tmp->next) {
    dcn = (description_x*)tmp->data;
    if (dcn == nullptr) continue;
    if (dcn->lang) {
      if (strcmp(dcn->lang, locale) == 0) {
        *description = (char*)dcn->text;
        break;
      }
    }
  }
  for (tmp = aths; tmp; tmp = tmp->next) {
    ath = (author_x*)tmp->data;
    if (ath == nullptr) continue;
    if (ath->lang) {
      if (strcmp(ath->lang, locale) == 0) {
        *author = (char*)ath->text;
        break;
      }
    }
  }
}

int InsertAppLocalizedInfo(const tizen_base::Database& db, application_x* app) {
  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_app_localized_info (app_id, app_locale,"
      "  app_label, app_icon) "
      "VALUES (?, ?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  std::unique_ptr<GList, decltype(g_list_free)*> locales(
      __create_locale_list(app->label, nullptr, app->icon, nullptr, nullptr),
      g_list_free);
  for (GList* tmp = locales.get(); tmp; tmp = tmp->next) {
    const char* locale = reinterpret_cast<char*>(tmp->data);
    char* label = nullptr;
    char* icon = nullptr;
    __extract_data(locale, app->label, nullptr, app->icon, nullptr, nullptr,
                   &label, nullptr, &icon, nullptr, nullptr);
    if (!label && !icon) continue;

    q.Reset().Bind(app->appid).Bind(locale).Bind(label).Bind(icon);
    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      return -1;
    }

    if (strcasecmp(app->mainapp, "true") == 0) {
      if (InsertMainappLocalizedInfo(db, app, locale, label, icon))
        _LOGE("insert mainapp localized info failed");
    }
  }

  return 0;
}

int InsertAppResControl(const tizen_base::Database& db, application_x* app) {
  if (app->res_control == nullptr) return 0;

  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_app_res_control (app_id, res_type,"
      "  min_res_version, max_res_version, auto_close) "
      "VALUES (?, ?, ?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = app->res_control; tmp; tmp = tmp->next) {
    res_control_x* rc = reinterpret_cast<res_control_x*>(tmp->data);
    if (rc == nullptr) continue;

    q.Reset()
        .Bind(app->appid)
        .Bind(rc->res_type)
        .Bind(rc->min_res_version)
        .Bind(rc->max_res_version)
        .Bind(rc->auto_close);
    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      return -1;
    }
  }

  return 0;
}

int InsertPackagePrivilegeInfo(const tizen_base::Database& db,
                               manifest_x* mfx) {
  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_privilege_info (package, privilege, type) "
      "VALUES (?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = mfx->privileges; tmp; tmp = tmp->next) {
    privilege_x* priv = reinterpret_cast<privilege_x*>(tmp->data);
    if (priv == nullptr) continue;

    q.Reset().Bind(mfx->package).Bind(priv->value).Bind(priv->type);
    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      return -1;
    }
  }

  return 0;
}

int InsertAppDataControlPrivilegeInfo(const tizen_base::Database& db,
                                      datacontrol_x* datacontrol) {
  if (datacontrol == nullptr) return 0;

  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_app_data_control_privilege (providerid,"
      "  privilege, type) VALUES (?, ?, ?)");

  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* privileges = datacontrol->privileges; privileges;
       privileges = privileges->next) {
    char* priv = reinterpret_cast<char*>(privileges->data);
    if (priv == nullptr) continue;

    q.Reset().Bind(datacontrol->providerid).Bind(priv).Bind(datacontrol->type);
    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      return -1;
    }
  }

  return 0;
}

int InsertDatacontrolInfo(const tizen_base::Database& db, application_x* app) {
  if (app->datacontrol == nullptr) return 0;

  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_app_data_control (app_id, providerid,"
      "  access, type, trusted) VALUES (?, ?, ?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = app->datacontrol; tmp; tmp = tmp->next) {
    datacontrol_x* dc = reinterpret_cast<datacontrol_x*>(tmp->data);
    if (dc == nullptr) continue;
    q.Reset()
        .Bind(app->appid)
        .Bind(dc->providerid)
        .Bind(dc->access)
        .Bind(dc->type)
        .Bind(dc->trusted);

    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
      return -1;
    }

    if (dc->privileges && InsertAppDataControlPrivilegeInfo(db, dc)) return -1;
  }

  return 0;
}

int InsertCategoryInfo(const tizen_base::Database& db, application_x* app) {
  if (app->category == nullptr) return 0;

  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_app_app_category (app_id, category) "
      "VALUES (?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = app->category; tmp; tmp = tmp->next) {
    const char* category = reinterpret_cast<const char*>(tmp->data);
    if (category == nullptr) continue;
    q.Reset().Bind(app->appid).Bind(category);

    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      return -1;
    }
  }

  return 0;
}

int InsertMetadataInfo(const tizen_base::Database& db, application_x* app) {
  if (app->metadata == nullptr) return 0;

  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_app_app_metadata (app_id,"
      "  md_key, md_value) VALUES (?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = app->metadata; tmp; tmp = tmp->next) {
    metadata_x* md = reinterpret_cast<metadata_x*>(tmp->data);
    if (md == nullptr) continue;
    q.Reset().Bind(app->appid).Bind(md->key).Bind(md->value);

    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
      return -1;
    }
  }

  return 0;
}

int InsertAppcontrolPrivilegeInfo(const tizen_base::Database& db,
                                  const char* appid, appcontrol_x* ac) {
  if (ac == nullptr) return 0;

  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_app_app_control_privilege (app_id,"
      "  app_control, privilege) VALUES (?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  char app_control[BUFSIZE];
  for (GList* tmp = ac->privileges; tmp; tmp = tmp->next) {
    char* privilege = reinterpret_cast<char*>(tmp->data);
    if (privilege == nullptr || !strlen(privilege)) continue;

    snprintf(app_control, sizeof(app_control), "%s|%s|%s",
             ac->operation
                 ? (strlen(ac->operation) > 0 ? ac->operation : "NULL")
                 : "NULL",
             ac->uri ? (strlen(ac->uri) > 0 ? ac->uri : "NULL") : "NULL",
             ac->mime ? (strlen(ac->mime) > 0 ? ac->mime : "NULL") : "NULL");
    q.Reset().Bind(appid).Bind(app_control).Bind(privilege);
    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
      return -1;
    }
  }

  return 0;
}

int InsertAppcontrolInfo(const tizen_base::Database& db, application_x* app) {
  if (app->appcontrol == nullptr) return 0;

  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_app_app_control (app_id, app_control,"
      "  visibility, app_control_id) "
      "VALUES (?, ?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = app->appcontrol; tmp; tmp = tmp->next) {
    appcontrol_x* ac = reinterpret_cast<appcontrol_x*>(tmp->data);
    if (ac == nullptr) continue;
    std::string op = ac->operation
                         ? (strlen(ac->operation) > 0 ? ac->operation : "NULL")
                         : "NULL";
    std::string uri =
        ac->uri ? (strlen(ac->uri) > 0 ? ac->uri : "NULL") : "NULL";
    std::string mime =
        ac->mime ? (strlen(ac->mime) > 0 ? ac->mime : "NULL") : "NULL";
    std::string app_control =
        std::move(op) + "|" + std::move(uri) + "|" + std::move(mime);
    q.Reset()
        .Bind(app->appid)
        .Bind(std::move(app_control))
        .Bind(ac->visibility)
        .Bind(ac->id);
    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      return -1;
    }

    if (InsertAppcontrolPrivilegeInfo(db, app->appid, ac)) return -1;
  }

  return 0;
}

const char* __get_bool(char* value, bool is_true) {
  if (value != nullptr) {
    if (!strcmp(value, "")) return (is_true) ? "true" : "false";
    return value;
  }

  return (is_true) ? "true" : "false";
}

const char* __find_effective_appid(GList* metadata_list) {
  constexpr const char EFFECTIVE_APPID_KEY[] =
      "http://tizen.org/metadata/effective-appid";

  GList* tmp;
  metadata_x* md;

  for (tmp = metadata_list; tmp; tmp = tmp->next) {
    md = (metadata_x*)tmp->data;
    if (md == nullptr || md->key == nullptr) continue;

    if (strcmp(md->key, EFFECTIVE_APPID_KEY) == 0) {
      if (md->value) return md->value;
    }
  }

  return nullptr;
}

int __convert_background_category(GList* category_list) {
  int ret = 0;
  GList* tmp;
  char* category_data;

  if (category_list == nullptr) return 0;

  for (tmp = category_list; tmp; tmp = tmp->next) {
    category_data = (char*)tmp->data;
    if (category_data == nullptr) continue;
    if (!strcmp(category_data, APP_BG_CATEGORY_MEDIA_STR))
      ret |= APP_BG_CATEGORY_MEDIA_VAL;
    else if (!strcmp(category_data, APP_BG_CATEGORY_DOWNLOAD_STR))
      ret |= APP_BG_CATEGORY_DOWNLOAD_VAL;
    else if (!strcmp(category_data, APP_BG_CATEGORY_BGNETWORK_STR))
      ret |= APP_BG_CATEGORY_BGNETWORK_VAL;
    else if (!strcmp(category_data, APP_BG_CATEGORY_LOCATION_STR))
      ret |= APP_BG_CATEGORY_LOCATION_VAL;
    else if (!strcmp(category_data, APP_BG_CATEGORY_SENSOR_STR))
      ret |= APP_BG_CATEGORY_SENSOR_VAL;
    else if (!strcmp(category_data, APP_BG_CATEGORY_IOTCOMM_STR))
      ret |= APP_BG_CATEGORY_IOTCOMM_VAL;
    else if (!strcmp(category_data, APP_BG_CATEGORY_SYSTEM))
      ret |= APP_BG_CATEGORY_SYSTEM_VAL;
    else
      _LOGE("Unidentified category [%s]", category_data);
  }

  return ret;
}

int InsertPackageResInfoAllowedPackage(const tizen_base::Database& db,
                                       const char* pkgid, GList* rap_list) {
  if (rap_list == nullptr) return 0;

  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_res_allowed_package (package,"
      "  allowed_package, required_privilege) VALUES (?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = rap_list; tmp; tmp = tmp->next) {
    res_allowed_package_x* rap =
        reinterpret_cast<res_allowed_package_x*>(tmp->data);
    if (rap == nullptr) continue;

    if (!rap->required_privileges) {
      q.Reset().Bind(pkgid).Bind(rap->allowed_package).Bind(nullptr);

      if (!db.Exec(q, r)) {
        _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
        return -1;
      }

      continue;
    }

    for (GList* priv_list = rap->required_privileges; priv_list;
         priv_list = priv_list->next) {
      q.Reset()
          .Bind(pkgid)
          .Bind(rap->allowed_package)
          .Bind(reinterpret_cast<char*>(priv_list->data));

      if (!db.Exec(q, r)) {
        _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
        return -1;
      }
    }
  }

  return 0;
}

int InsertPackageResInfo(const tizen_base::Database& db, manifest_x* mfx) {
  if (mfx->res_type == nullptr || mfx->res_version == nullptr) return 0;

  if (mfx->lib == nullptr) mfx->lib = strdup("false");

  auto q = std::move(tizen_base::Database::Sql(
                         "INSERT INTO package_res_info (package, res_type,"
                         "  res_version, lib) VALUES (?, ?, ?, ?)")
                         .Bind(mfx->package)
                         .Bind(mfx->res_type)
                         .Bind(mfx->res_version)
                         .Bind(mfx->lib));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  if (InsertPackageResInfoAllowedPackage(db, mfx->package,
                                         mfx->res_allowed_packages) < 0) {
    return -1;
  }

  return 0;
}

int InsertPackageMetadataInfo(const tizen_base::Database& db, manifest_x* mfx) {
  if (mfx->metadata == nullptr) return 0;

  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_metadata (package,"
      "  md_key, md_value) VALUES (?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = mfx->metadata; tmp; tmp = tmp->next) {
    metadata_x* md = reinterpret_cast<metadata_x*>(tmp->data);
    if (md == nullptr) continue;
    q.Reset().Bind(mfx->package).Bind(md->key).Bind(md->value);

    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
      return -1;
    }
  }

  return 0;
}

int InsertApplicationInfo(const tizen_base::Database& db, manifest_x* mfx) {
  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_app_info (app_id, app_component,"
      "  app_exec, app_nodisplay, app_type, app_onboot, app_multiple,"
      "  app_autorestart, app_taskmanage, app_hwacceleration,"
      "  app_screenreader, app_mainapp, app_recentimage,"
      "  app_launchcondition, app_indicatordisplay, app_portraitimg,"
      "  app_landscapeimg, app_guestmodevisibility,"
      "  app_permissiontype, app_preload, app_submode,"
      "  app_submode_mainid, app_installed_storage, app_process_pool,"
      "  app_launch_mode, app_ui_gadget, app_support_mode,"
      "  app_support_disable, component_type, package, app_tep_name,"
      "  app_zip_mount_file, app_background_category,"
      "  app_package_type, app_root_path, app_api_version,"
      "  app_effective_appid, app_splash_screen_display,"
      "  app_package_system, app_removable,"
      "  app_package_installed_time, app_support_ambient,"
      "  app_external_path, app_setup_appid, light_user_switch_mode) "
      "VALUES (?, ?, "
      "  ?, LOWER(?), ?, LOWER(?), LOWER(?),"
      "  LOWER(?), LOWER(?), ?,"
      "  ?, LOWER(?), ?,"
      "  ?, LOWER(?), ?,"
      "  ?, LOWER(?),"
      "  ?, LOWER(?), LOWER(?),"
      "  ?, ?, LOWER(?),"
      "  COALESCE(?, 'single'), LOWER(?), ?,"
      "  LOWER(?), ?, ?, ?,"
      "  ?, ?,"
      "  ?, ?, ?,"
      "  ?, LOWER(?),"
      "  LOWER(?), LOWER(?),"
      "  ?, LOWER(?),"
      "  ?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  for (GList* tmp = mfx->application; tmp; tmp = tmp->next) {
    application_x* app = reinterpret_cast<application_x*>(tmp->data);
    if (app == nullptr) continue;

    int bg_category = __convert_background_category(app->background_category);
    const char* effective_appid = __find_effective_appid(app->metadata);

    q.Reset()
        .Bind(app->appid)
        .Bind(app->component_type)
        .Bind(app->exec)
        .Bind(__get_bool(app->nodisplay, false))
        .Bind(app->type)
        .Bind(__get_bool(app->onboot, false))
        .Bind(__get_bool(app->multiple, false))
        .Bind(__get_bool(app->autorestart, false))
        .Bind(__get_bool(app->taskmanage, false))
        .Bind(app->hwacceleration)
        .Bind(app->screenreader)
        .Bind(__get_bool(app->mainapp, false))
        .Bind(app->recentimage)
        .Bind(app->launchcondition)
        .Bind(__get_bool(app->indicatordisplay, true))
        .Bind(app->portraitimg)
        .Bind(app->landscapeimg)
        .Bind(__get_bool(app->guestmode_visibility, true))
        .Bind(app->permission_type)
        .Bind(__get_bool(mfx->preload, false))
        .Bind(__get_bool(app->submode, false))
        .Bind(app->submode_mainid)
        .Bind(mfx->installed_storage)
        .Bind(__get_bool(app->process_pool, false))
        .Bind(app->launch_mode)
        .Bind(__get_bool(app->ui_gadget, false))
        .Bind(app->support_mode ? app->support_mode : "0")
        .Bind(__get_bool(mfx->support_disable, false))
        .Bind(app->component_type)
        .Bind(mfx->package)
        .Bind(mfx->tep_name)
        .Bind(mfx->zip_mount_file)
        .Bind(bg_category)
        .Bind(mfx->type ? mfx->type : "tpk")
        .Bind(mfx->root_path)
        .Bind(app->api_version)
        .Bind(effective_appid)
        .Bind(__get_bool(app->splash_screen_display, true))
        .Bind(__get_bool(mfx->system, false))
        .Bind(__get_bool(mfx->removable, false))
        .Bind(mfx->installed_time)
        .Bind(__get_bool(app->support_ambient, false))
        .Bind(mfx->external_path)
        .Bind(app->setup_appid)
        .Bind(mfx->light_user_switch_mode);

    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      return -1;
    }

    if (InsertAppcontrolInfo(db, app)) return -1;
    if (InsertCategoryInfo(db, app)) return -1;
    if (InsertMetadataInfo(db, app)) return -1;
    if (InsertDatacontrolInfo(db, app)) return -1;
    GList* ss_list = __find_splashscreens(app->splashscreens);
    if (InsertSplashscreenInfo(db, app, ss_list)) {
      g_list_free(ss_list);
      return -1;
    }
    g_list_free(ss_list);
    if (InsertAppLocalizedInfo(db, app)) return -1;
    if (InsertAppResControl(db, app)) return -1;
  }

  return 0;
}

int InsertPackageUpdateInfo(const tizen_base::Database& db, manifest_x* mfx) {
  auto q =
      std::move(tizen_base::Database::Sql(
                    "INSERT INTO package_update_info (package, update_version) "
                    "VALUES (?, ?)")
                    .Bind(mfx->package)
                    .Bind(mfx->version));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
    return -1;
  }

  return 0;
}

int InsertPackageLocalizedInfo(const tizen_base::Database& db,
                               manifest_x* mfx) {
  auto q = tizen_base::Database::Sql(
      "INSERT INTO package_localized_info (package, package_locale,"
      "  package_label, package_icon, package_description,"
      "  package_license, package_author) "
      "VALUES (?, ?, ?, ?, ?, ?, ?)");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  GList* locales = __create_locale_list(mfx->label, mfx->license, mfx->icon,
                                        mfx->description, mfx->author);
  for (GList* tmp = locales; tmp; tmp = tmp->next) {
    const char* locale = (const char*)tmp->data;
    char* label = nullptr;
    char* icon = nullptr;
    char* description = nullptr;
    char* license = nullptr;
    char* author = nullptr;
    __extract_data(locale, mfx->label, mfx->license, mfx->icon,
                   mfx->description, mfx->author, &label, &license, &icon,
                   &description, &author);
    if (!label && !license && !icon && !description && !author) continue;

    q.Reset()
        .Bind(mfx->package)
        .Bind(locale)
        .Bind(label)
        .Bind(icon)
        .Bind(description)
        .Bind(license)
        .Bind(author);

    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
      g_list_free(locales);
      return -1;
    }
  }

  g_list_free(locales);

  return 0;
}

int DoInsertPackageInfo(const tizen_base::Database& db, manifest_x* mfx) {
  const char* author_name = nullptr;
  const char* author_email = nullptr;
  const char* author_href = nullptr;

  if (mfx->author && mfx->author->data) {
    author_name = ((author_x*)mfx->author->data)->text;
    author_email = ((author_x*)mfx->author->data)->email;
    author_href = ((author_x*)mfx->author->data)->href;
  }

  auto q =
      std::move(tizen_base::Database::Sql(
                    "INSERT INTO package_info (package, package_type,"
                    "  package_version, package_api_version, package_tep_name,"
                    "  package_zip_mount_file, install_location, package_size,"
                    "  package_removable, package_preload, package_readonly,"
                    "  package_update, package_appsetting, package_nodisplay,"
                    "  package_system, author_name, author_email, author_href,"
                    "  installed_time, installed_storage, storeclient_id,"
                    "  mainapp_id, package_url, root_path, external_path,"
                    "  csc_path, package_support_mode, package_support_disable,"
                    "  light_user_switch_mode, first_installed_time)"
                    "VALUES (?, ?,"
                    "  ?, ?, ?,"
                    "  ?, ?, ?,"
                    "  LOWER(?), LOWER(?), LOWER(?),"
                    "  LOWER(?), LOWER(?), LOWER(?),"
                    "  LOWER(?), ?, ?, ?,"
                    "  ?, ?, ?,"
                    "  ?, ?, ?, ?,"
                    "  ?, ?, LOWER(?), ?, ?)")
                    .Bind(mfx->package)
                    .Bind(mfx->type)
                    .Bind(mfx->version)
                    .Bind(mfx->api_version)
                    .Bind(mfx->tep_name)
                    .Bind(mfx->zip_mount_file)
                    .Bind(mfx->installlocation)
                    .Bind(mfx->package_size)
                    .Bind(__get_bool(mfx->removable, true))
                    .Bind(__get_bool(mfx->preload, false))
                    .Bind(__get_bool(mfx->readonly, false))
                    .Bind(__get_bool(mfx->update, false))
                    .Bind(__get_bool(mfx->appsetting, false))
                    .Bind(__get_bool(mfx->nodisplay_setting, false))
                    .Bind(__get_bool(mfx->system, false))
                    .Bind(author_name)
                    .Bind(author_email)
                    .Bind(author_href)
                    .Bind(mfx->installed_time)
                    .Bind(mfx->installed_storage)
                    .Bind(mfx->storeclient_id)
                    .Bind(mfx->mainapp_id)
                    .Bind(mfx->package_url)
                    .Bind(mfx->root_path)
                    .Bind(mfx->external_path)
                    .Bind(mfx->csc_path)
                    .Bind(mfx->support_mode ? mfx->support_mode : "0")
                    .Bind(__get_bool(mfx->support_disable, false))
                    .Bind(mfx->light_user_switch_mode)
                    .Bind(mfx->first_installed_time));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  if (InsertPackageUpdateInfo(db, mfx)) return -1;
  if (InsertPackageLocalizedInfo(db, mfx)) return -1;
  if (InsertApplicationInfo(db, mfx)) return -1;
  if (InsertPackagePrivilegeInfo(db, mfx)) return -1;
  if (InsertPackageAppdefinedPrivilegeInfo(db, mfx)) return -1;
  if (InsertPackageDependencyInfo(db, mfx)) return -1;
  if (InsertPackageResInfo(db, mfx)) return -1;
  if (InsertPackageMetadataInfo(db, mfx)) return -1;

  return 0;
}

int DoDeletePackageInfo(const tizen_base::Database& db, const char* pkgid) {
  auto q = std::move(
      tizen_base::Database::Sql("DELETE FROM package_info WHERE package=?")
          .Bind(pkgid));
  auto r = db.Exec(q);
  if (!r) {
    _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
    return -1;
  }

  return 0;
}

}  // namespace

namespace pkgmgr_server::internal {

int DeletePkgInfo(const tizen_base::Database& db, const char* package,
                  uid_t uid) {
  if (!static_cast<bool>(db) || package == nullptr) {
    _LOGE("invalid parameter");
    return PM_PARSER_R_EINVAL;
  }

  auto guard = db.CreateTransactionGuard();
  if (DoDeletePackageInfo(db, package) != 0) return -1;
  guard.Commit();

  return PM_PARSER_R_OK;
}

int UpdatePkgInfo(const tizen_base::Database& db, manifest_x* mfx, uid_t uid) {
  if (!static_cast<bool>(db) || mfx == nullptr || mfx->package == nullptr) {
    _LOGE("invalid parameter");
    return PM_PARSER_R_EINVAL;
  }

  auto guard = db.CreateTransactionGuard();
  if (DoDeletePackageInfo(db, mfx->package) != 0) return -1;
  if (DoInsertPackageInfo(db, mfx) != 0) return -1;
  guard.Commit();

  return PM_PARSER_R_OK;
}

int InsertPkgInfo(const tizen_base::Database& db, manifest_x* mfx, uid_t uid) {
  if (!static_cast<bool>(db) || mfx == nullptr) {
    _LOGE("invalid parameter");
    return PM_PARSER_R_EINVAL;
  }

  auto guard = db.CreateTransactionGuard();
  if (DoInsertPackageInfo(db, mfx) != 0) return -1;
  guard.Commit();

  return PM_PARSER_R_OK;
}

bool CheckPackageStorageStatus(pkgmgrinfo_filter_x* tmp_filter) {
  return ::CheckPackageStorageStatus(tmp_filter);
}

int ExecuteWriteQueries(
    const tizen_base::Database& db, const std::vector<std::string>& queries,
    const std::vector<std::vector<std::optional<std::string>>>& args_list) {
  if (!static_cast<bool>(db) || queries.empty()) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  auto guard = db.CreateTransactionGuard();

  int idx = 0;
  for (const auto& i : queries) {
    if (DoExecuteQuery(db, i, args_list[idx++]) != 0) return -1;
  }
  guard.Commit();

  return PMINFO_R_OK;
}

int GetQueryResult(
    const tizen_base::Database& db, const std::string& query,
    const std::vector<std::optional<std::string>>& param,
    std::vector<std::vector<std::optional<std::string>>>& result) {
  if (!static_cast<bool>(db) || query.empty()) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  auto q = tizen_base::Database::Sql(query);
  for (auto& p : param) {
    if (p)
      q.Bind(*p);
    else
      q.Bind(std::nullopt);
  }

  auto r = db.Exec(q);
  if (!r) {
    LOGE("db.Exec() failed : %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  int col_cnt = r.GetColumnCount();
  for (const auto& row : r) {
    std::vector<std::optional<std::string>> rec;
    for (int i = 0; i < col_cnt; i++) rec.push_back(row.GetString(i));

    result.push_back(std::move(rec));
  }

  return PMINFO_R_OK;
}

int GetPkgInfo(const tizen_base::Database& db,
               pkgmgrinfo_pkginfo_filter_h filter, uid_t uid,
               const std::string& locale,
               std::vector<pkgmgr_common::PkgInfoHandle>& pkginfo_list) {
  if (!static_cast<bool>(db) || filter == nullptr) {
    LOGE("Invalid argument");
    return PMINFO_R_EINVAL;
  }

  int ret = DoGetPkgInfo(db, uid, locale, (pkgmgrinfo_filter_x*)filter,
                         PMINFO_PKGINFO_GET_ALL, pkginfo_list);
  return ret;
}

int GetDependsOn(const tizen_base::Database& db, const std::string& pkgid,
                 std::vector<dependency_x*>& dep_list) {
  if (!static_cast<bool>(db) || pkgid.empty()) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  std::queue<std::string> queue;
  std::set<std::string> dup_checker;

  queue.push(pkgid);
  while (!queue.empty()) {
    const auto& item = queue.front();
    int ret = DoGetDependsOn(db, item, queue, dup_checker, dep_list);
    queue.pop();
    if (ret != PMINFO_R_OK) {
      LOGE("failed to get pkgs depends on %s", pkgid.c_str());
      for (auto i : dep_list) __free_depends_on(i);
      return PMINFO_R_ERROR;
    }
  }

  return PMINFO_R_OK;
}

}  // namespace pkgmgr_server::internal
