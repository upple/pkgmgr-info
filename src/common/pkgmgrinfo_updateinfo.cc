/*
 * pkgmgr-info
 *
 * Copyright (c) 2000 - 2025 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact: Junghyun Yeon(jungh.yeon@samsung.com>,
 * Jongmyeong Ko(jongmyeong.ko@samsung.com>, Sangyoon Jang(s89.jang@samsung.com>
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
#include <ctype.h>
#include <glib.h>
#include <stdbool.h>
#include <stdlib.h>

#include "manager/pkginfo_manager.h"
#include "pkgmgr-info.h"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

static void __free_update_info(gpointer data) {
  auto update_info = reinterpret_cast<updateinfo_x*>(data);
  if (update_info == nullptr)
    return;

  if (update_info->pkgid)
    free(update_info->pkgid);
  if (update_info->version)
    free(update_info->version);
  free(update_info);
}

API int pkgmgrinfo_updateinfo_create(
    pkgmgrinfo_updateinfo_h* updateinfo_handle) {
  retvm_if(updateinfo_handle == nullptr, PMINFO_R_EINVAL,
           "Update handle output parameter is nullptr\n");

  auto update_info =
      reinterpret_cast<updateinfo_x*>(calloc(1, sizeof(updateinfo_x)));
  if (update_info == nullptr) {
    _LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  *updateinfo_handle = update_info;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_updateinfo_destroy(
    pkgmgrinfo_updateinfo_h updateinfo_handle) {
  retvm_if(updateinfo_handle == nullptr, PMINFO_R_EINVAL,
           "Update info handle parameter is nullptr\n");

  __free_update_info(updateinfo_handle);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_updateinfo_set_pkgid(
    pkgmgrinfo_updateinfo_h updateinfo_handle,
    const char* pkgid) {
  retvm_if(updateinfo_handle == nullptr, PMINFO_R_EINVAL,
           "Update info handle parameter is nullptr\n");
  retvm_if(pkgid == nullptr, PMINFO_R_EINVAL, "pkgid parameter is nullptr\n");

  auto updateinfo = reinterpret_cast<updateinfo_x*>(updateinfo_handle);
  if (updateinfo->pkgid)
    free(updateinfo->pkgid);

  updateinfo->pkgid = strdup(pkgid);
  if (updateinfo->pkgid == nullptr) {
    _LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_updateinfo_set_version(
    pkgmgrinfo_updateinfo_h updateinfo_handle,
    const char* version) {
  retvm_if(updateinfo_handle == nullptr, PMINFO_R_EINVAL,
           "Update info handle parameter is nullptr\n");
  retvm_if(version == nullptr, PMINFO_R_EINVAL, "pkgid parameter is nullptr\n");

  auto updateinfo = reinterpret_cast<updateinfo_x*>(updateinfo_handle);
  if (updateinfo->version)
    free(updateinfo->version);

  updateinfo->version = strdup(version);
  if (updateinfo->version == nullptr) {
    _LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_updateinfo_set_type(
    pkgmgrinfo_updateinfo_h updateinfo_handle,
    pkgmgrinfo_updateinfo_update_type type) {
  retvm_if(updateinfo_handle == nullptr, PMINFO_R_EINVAL,
           "Update info handle parameter is nullptr\n");

  auto updateinfo = reinterpret_cast<updateinfo_x*>(updateinfo_handle);
  updateinfo->type = type;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_updateinfo_get_pkgid(
    pkgmgrinfo_updateinfo_h updateinfo_handle,
    char** pkgid) {
  retvm_if(updateinfo_handle == nullptr, PMINFO_R_EINVAL,
           "Update info node parameter is nullptr\n");

  auto update_info = reinterpret_cast<updateinfo_x*>(updateinfo_handle);
  if (update_info->pkgid == nullptr)
    return PMINFO_R_ERROR;

  *pkgid = update_info->pkgid;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_updateinfo_get_version(
    pkgmgrinfo_updateinfo_h updateinfo_handle,
    char** version) {
  retvm_if(updateinfo_handle == nullptr, PMINFO_R_EINVAL,
           "Update info node parameter is nullptr\n");

  auto update_info = reinterpret_cast<updateinfo_x*>(updateinfo_handle);
  if (update_info->version == nullptr)
    return PMINFO_R_ERROR;

  *version = update_info->version;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_updateinfo_get_update_type(
    pkgmgrinfo_updateinfo_h updateinfo_handle,
    pkgmgrinfo_updateinfo_update_type* type) {
  retvm_if(updateinfo_handle == nullptr, PMINFO_R_EINVAL,
           "Update info node parameter is nullptr\n");

  auto update_info = reinterpret_cast<updateinfo_x*>(updateinfo_handle);
  *type = static_cast<pkgmgrinfo_updateinfo_update_type>(update_info->type);

  return PMINFO_R_OK;
}

API int pkgmgrinfo_updateinfo_get_usr_updateinfo(
    const char* pkgid,
    pkgmgrinfo_updateinfo_h* update_handle,
    uid_t uid) {
  if (update_handle == nullptr || pkgid == nullptr)
    return PMINFO_R_EINVAL;

  pkgmgrinfo_pkginfo_h pkginfo = nullptr;
  int ret = pkgmgrinfo_pkginfo_get_usr_pkginfo(pkgid, uid, &pkginfo);
  if (ret != PMINFO_R_OK)
    return ret;

  bool is_global_pkg;
  ret = pkgmgrinfo_pkginfo_is_global(pkginfo, &is_global_pkg);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_destroy_pkginfo(pkginfo);
    return ret;
  }
  pkgmgrinfo_pkginfo_destroy_pkginfo(pkginfo);

  GSList* info_list = nullptr;
  ret = _get_pkg_updateinfo(pkgid, &info_list,
                            (is_global_pkg) ? GLOBAL_USER : uid);

  if (ret != PMINFO_R_OK) {
    g_slist_free_full(info_list, __free_update_info);
    return PMINFO_R_ERROR;
  }
  *update_handle = reinterpret_cast<pkgmgrinfo_updateinfo_h>(info_list->data);
  g_slist_free(info_list);

  return ret;
}

API int pkgmgrinfo_updateinfo_get_updateinfo(
    const char* pkgid,
    pkgmgrinfo_updateinfo_h* update_handle) {
  return pkgmgrinfo_updateinfo_get_usr_updateinfo(pkgid, update_handle,
                                                  _getuid());
}

API int pkgmgrinfo_updateinfo_usr_foreach_updateinfo(
    uid_t uid,
    pkgmgrinfo_foreach_updateinfo_cb callback,
    void* user_data) {
  if (callback == nullptr)
    return PMINFO_R_EINVAL;

  GSList* info_list = nullptr;
  int ret = _get_pkg_updateinfo(nullptr, &info_list, uid);
  if (ret != 0) {
    _LOGE("Failed to get pkg update info for user[%d]", (int)uid);
    return PMINFO_R_ERROR;
  }

  for (GSList* tmp_list = info_list; tmp_list;
       tmp_list = g_slist_next(tmp_list)) {
    ret = callback(reinterpret_cast<pkgmgrinfo_updateinfo_h>(tmp_list->data),
                   user_data);
    if (ret < 0)
      break;
  }

  g_slist_free_full(info_list, __free_update_info);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_updateinfo_foreach_updateinfo(
    pkgmgrinfo_foreach_updateinfo_cb callback,
    void* user_data) {
  return pkgmgrinfo_updateinfo_usr_foreach_updateinfo(_getuid(), callback,
                                                      user_data);
}
