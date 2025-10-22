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

#include "pkgmgrinfo_storage_status.h"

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
#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {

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

bool CheckAppStorageStatus(pkgmgrinfo_filter_x* tmp_filter) {
  GSList* tmp_list = nullptr;
  pkgmgrinfo_node_x* tmp_node = nullptr;
  int property = -1;

  if (tmp_filter == nullptr) return true;

  if (tmp_filter->cache_flag) return false;

  property = _pminfo_appinfo_convert_to_prop_bool(
      PMINFO_APPINFO_PROP_APP_CHECK_STORAGE);
  for (tmp_list = tmp_filter->list; tmp_list != nullptr;
       tmp_list = g_slist_next(tmp_list)) {
    tmp_node = (pkgmgrinfo_node_x*)tmp_list->data;
    if (property == tmp_node->prop) {
      if (strcmp(tmp_node->value, "true") == 0)
        return true;
      else
        return false;
    }
  }

  return true;
}

}  // namespace pkgmgr_common
