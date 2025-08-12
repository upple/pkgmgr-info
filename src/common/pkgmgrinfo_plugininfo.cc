/*
 * pkgmgr-info
 *
 * Copyright (c) 2000 - 2025 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact: Junghyun Yeon <jungh.yeon@samsung.com>,
 * Sangyoon Jang <jeremy.jang@samsung.com>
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
 *
 */

#define _GNU_SOURCE

#include <stdbool.h>
#include <stdlib.h>

#include "manager/pkginfo_manager.h"
#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

API int pkgmgrinfo_plugininfo_foreach_plugininfo(
    const char* pkgid,
    const char* plugin_type,
    const char* plugin_name,
    pkgmgrinfo_plugin_list_cb plugin_list_cb,
    void* user_data) {
  if (!pkgid || !plugin_type || !plugin_name || !plugin_list_cb) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  GList* appid_list = nullptr;
  int ret =
      _plugininfo_get_appids(pkgid, plugin_type, plugin_name, &appid_list);
  if (ret == PMINFO_R_ERROR) {
    _LOGE("Fail to get plugininfo");
    return ret;
  }

  for (GList* tmp_list = appid_list; tmp_list != nullptr;
       tmp_list = tmp_list->next) {
    auto appid = reinterpret_cast<char*>(tmp_list->data);
    if (!appid)
      continue;
    ret = plugin_list_cb(pkgid, appid, plugin_type, plugin_name, user_data);
    if (ret != 0)
      break;
  }

  g_list_free_full(appid_list, free);

  return PMINFO_R_OK;
}
