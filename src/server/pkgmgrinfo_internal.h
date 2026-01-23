/*
 * Copyright (c) 2022 Samsung Electronics Co., Ltd All Rights Reserved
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

#ifndef __PKGMGRINFO_INTERNAL_H__
#define __PKGMGRINFO_INTERNAL_H__

#include <errno.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <sys/types.h>
#include <unistd.h>

#include <database.hpp>
#include <string_view>

#include "pkgmgr-info.h"
#include "pkgmgr_info_handle.hh"
#include "pkgmgr_info_handle_container.hh"
#include "pkgmgr_parser.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_type.h"
#include "shm_config.hh"

namespace pkgmgr_server::internal {

void SetEnableUnitTest(bool enable);
int CertInfoGet(const tizen_base::Database& db, std::string_view pkgid,
                uid_t uid, pkgmgrinfo_certinfo_h certinfo);
int CertInfoSet(const tizen_base::Database& db, std::string_view pkgid,
                pkgmgrinfo_instcertinfo_h handle, uid_t uid);
int InitializeDb(const tizen_base::Database& db, uid_t uid);
int InsertPkgInfo(const tizen_base::Database& db, manifest_x* mfx, uid_t uid);
int UpdatePkgInfo(const tizen_base::Database& db, manifest_x* mfx, uid_t uid);
int DeletePkgInfo(const tizen_base::Database& db, const char* package,
                  uid_t uid);
bool CheckPackageStorageStatus(pkgmgrinfo_filter_x* tmp_filter);
int ExecuteWriteQueries(
    const tizen_base::Database& db, const std::vector<std::string>& queries,
    const std::vector<std::vector<std::optional<std::string>>>& args_list);
int GetQueryResult(
    const tizen_base::Database& db, const std::string& query,
    const std::vector<std::optional<std::string>>& param,
    std::vector<std::vector<std::optional<std::string>>>& result);
bool CheckAppStorageStatus(pkgmgrinfo_filter_x* tmp_filter);
int GetAppInfo(const tizen_base::Database& db,
               pkgmgrinfo_appinfo_filter_h filter, uid_t db_uid, uid_t uid,
               const std::string& locale,
               pkgmgr_common::AppInfoHandleContainer& app_container,
               const std::map<std::string,
                              pkgmgr_common::shared_memory::HandleMappingData>*
                   pkg_map = nullptr);
int GetPkgInfo(const tizen_base::Database& db,
               pkgmgrinfo_pkginfo_filter_h filter, uid_t uid,
               const std::string& locale,
               pkgmgr_common::PkgInfoHandleContainer& pkg_container);
int GetDependsOn(const tizen_base::Database& db, const std::string& pkgid,
                 std::vector<dependency_x*>& dep_list);

}  // namespace pkgmgr_server::internal

#endif /* __PKGMGRINFO_INTERNAL_H__ */
