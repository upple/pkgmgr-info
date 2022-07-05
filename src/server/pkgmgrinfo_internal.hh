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

#ifndef __PKGMGRINFO_INTERNAL_HH__
#define __PKGMGRINFO_INTERNAL_HH__

#include <unistd.h>
#include <sys/types.h>
#include <sqlite3.h>

#include <memory>
#include <vector>

#include "pkgmgr_parser.h"
#include "pkgmgrinfo_type.h"
#include "pkgmgr-info.h"

namespace pkgmgr_server {
namespace internal {

extern API bool check_app_storage_status(pkgmgrinfo_filter_x* tmp_filter);

extern API int appinfo_internal_filter_get_list(sqlite3* db,
    pkgmgrinfo_appinfo_filter_h filter, uid_t db_uid, uid_t uid,
    const char* locale,
    std::vector<std::shared_ptr<application_x>>& appinfo_list);

}  // namespace internal
}  // namespace pkgmgr_server

#endif	// __PKGMGRINFO_INTERNAL_HH__
