/*
 * pkgmgr-info
 *
 * Copyright (c) 2000 - 2011 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact: Jayoun Lee <airjany@samsung.com>, Sewook Park <sewook7.park@samsung.com>,
 * Jaeho Lee <jaeho81.lee@samsung.com>, Shobhit Srivastava <shobhit.s@samsung.com>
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

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/smack.h>
#include <linux/limits.h>
#include <sys/stat.h>

#include <glib.h>

#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_extension.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgr-info.h"
#include "manager/pkginfo_manager.h"
#include "pkgmgr_info_handle.hh"
#include "common/shared_memory/shm_pkg_reader.hh"

#include "utils/logging.hh"
#include "socket/socket_activator.hh"

#include <chrono>

namespace pc = pkgmgr_common;
namespace ps = pkgmgr_common::shared_memory;

struct pkgmgr_pkginfo_x {
  uid_t uid;
  const pc::PkgInfoHandle* pkg_info;
  char *locale;
};

static bool _get_bool_value(const char *str)
{
  if (str && !strcmp(str, "true"))
    return true;
  else
    return false;
}

static gint __compare_func(gconstpointer data1, gconstpointer data2)
{
  pkgmgrinfo_node_x *node1 = (pkgmgrinfo_node_x *)data1;
  pkgmgrinfo_node_x *node2 = (pkgmgrinfo_node_x *)data2;
  if (node1->prop == node2->prop)
    return 0;
  else if (node1->prop > node2->prop)
    return 1;
  else
    return -1;
}

static gint __pkg_disable_chk_func(gconstpointer data1, gconstpointer data2)
{
  pkgmgrinfo_node_x *node = (pkgmgrinfo_node_x *)data1;

  if (node->prop == E_PMINFO_PKGINFO_PROP_PACKAGE_DISABLE)
    return 0;
  else
    return 1;
}

static void __destroy_metadata_node(gpointer data)
{
  pkgmgrinfo_metadata_node_x *node = (pkgmgrinfo_metadata_node_x *)data;
  if (node->key)
    free(node->key);
  if (node->value)
    free(node->value);
  free(node);
}

static void __cleanup_pkginfo(pkgmgr_pkginfo_x *data)
{
  ret_if(data == nullptr);

  if (data->pkg_info)
    delete data->pkg_info;
  free(data);
}

static bool __check_disable_filter_exist(pkgmgrinfo_filter_x *filter)
{
  GSList *link;

  if (filter == nullptr)
    return false;

  link = g_slist_find_custom(filter->list, nullptr, __pkg_disable_chk_func);
  if (link)
    return true;

  return false;
}

static int _pkginfo_get_filtered_foreach_pkginfo(uid_t uid,
    pkgmgrinfo_filter_x *filter, int flag,
    pkgmgrinfo_pkg_list_cb pkg_list_cb, void *user_data)
{
  int ret;
  std::list<pc::PkgInfoHandle> list;
  pkgmgr_pkginfo_x info;

  if (__check_disable_filter_exist(filter) == false) {
    ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
        PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
    if (ret != PMINFO_R_OK) {
      _LOGE("Failed to add filter");
      return PMINFO_R_ERROR;
    }
  }

  pc::socket::SocketActivator::ActivateServer();
  if (!_need_db_access()) {
    LOGI("Read from ShmPkgReader start");
    ps::ShmPkgReader reader(uid);
    ret = reader.GetHandles(reinterpret_cast<pkgmgrinfo_filter_x*>(filter), list);
    LOGI("Read from ShmPkgReader end, list size(%zu)", list.size());
    if (ret != PMINFO_R_OK) {
      ret = _pkginfo_get_packages(uid,
          reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
          PMINFO_PKGINFO_GET_ALL, &list);
    }
  } else {
    ret = _pkginfo_get_packages(uid,
        reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
        PMINFO_PKGINFO_GET_ALL, &list);
  }
  if (ret == PMINFO_R_ERROR)
    return ret;

  for (const auto& pkg : list) {
    info.uid = uid;
    info.pkg_info = &pkg;
    info.locale = const_cast<char*>(pkg.GetLocale());
    if (pkg_list_cb(&info, user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

static int _pkgmgrinfo_get_pkginfo(const char *pkgid, uid_t uid,
  pkgmgrinfo_pkginfo_filter_h filter, pkgmgrinfo_pkginfo_h *handle)
{
  if (pkgid == nullptr || filter == nullptr || handle == nullptr) {
      LOGE("invalid parameter");
      return PMINFO_R_EINVAL;
  }

  int ret;
  std::list<pc::PkgInfoHandle> list;
  pc::socket::SocketActivator::ActivateServer();
  if (!_need_db_access()) {
    LOGI("Read from ShmPkgReader start");
    ps::ShmPkgReader reader(uid);
    ret = reader.GetHandles(reinterpret_cast<pkgmgrinfo_filter_x*>(filter), list);
    LOGI("Read from ShmPkgReader end, list size(%zu)", list.size());
    if (ret != PMINFO_R_OK) {
      ret = _pkginfo_get_packages(uid,
          reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
          PMINFO_PKGINFO_GET_ALL, &list);
    }
  } else {
    ret = _pkginfo_get_packages(uid,
        reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
        PMINFO_PKGINFO_GET_ALL, &list);
  }
  if (ret != PMINFO_R_OK)
    return ret;

  if (list.empty()) {
    _LOGD("pkginfo for [%s] is not existed for user [%d]", pkgid, uid);
    return PMINFO_R_ENOENT;
  }

  pkgmgr_pkginfo_x *info = reinterpret_cast<pkgmgr_pkginfo_x*>(
      calloc(1, sizeof(pkgmgr_pkginfo_x)));
  if (info == nullptr) {
    _LOGE("out of memory");
    return PMINFO_R_ERROR;
  }

  info->uid = uid;
  info->pkg_info = new pc::PkgInfoHandle(std::move(list.front()));
  info->locale = const_cast<char*>(info->pkg_info->GetLocale());

  *handle = info;

  return ret;
}

API int pkgmgrinfo_pkginfo_get_usr_pkginfo(const char *pkgid, uid_t uid,
    pkgmgrinfo_pkginfo_h *handle)
{
  int ret;
  pkgmgrinfo_pkginfo_filter_h filter;

  if (pkgid == nullptr || handle == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = pkgmgrinfo_pkginfo_filter_add_string(filter,
      PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
      PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }
  ret = _pkgmgrinfo_get_pkginfo(pkgid, uid, filter, handle);
  pkgmgrinfo_pkginfo_filter_destroy(filter);

  return ret;
}

API int pkgmgrinfo_pkginfo_get_pkginfo(const char *pkgid,
    pkgmgrinfo_pkginfo_h *handle)
{
  return pkgmgrinfo_pkginfo_get_usr_pkginfo(pkgid, _getuid(), handle);
}

API int pkgmgrinfo_pkginfo_get_usr_disabled_pkginfo(const char *pkgid,
    uid_t uid, pkgmgrinfo_pkginfo_h *handle)
{
  int ret;
  pkgmgrinfo_pkginfo_filter_h filter;

  if (pkgid == nullptr || handle == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK) {
    return ret;
  }

  ret = pkgmgrinfo_pkginfo_filter_add_string(filter,
      PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
      PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, true);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = _pkgmgrinfo_get_pkginfo(pkgid, uid, filter, handle);
  if (ret == PMINFO_R_ENOENT)
    LOGE("disabled pkginfo for [%s] is not existed for user [%d]",
        pkgid, uid);
  pkgmgrinfo_pkginfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_pkginfo_get_usr_all_pkginfo(const char *pkgid, uid_t uid,
    pkgmgrinfo_pkginfo_h *handle)
{
  int ret;
  pkgmgrinfo_pkginfo_filter_h filter;

  if (pkgid == nullptr || handle == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = pkgmgrinfo_pkginfo_filter_add_string(filter,
      PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
      PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE, false);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = _pkgmgrinfo_get_pkginfo(pkgid, uid, filter, handle);
  pkgmgrinfo_pkginfo_filter_destroy(filter);

  return ret;
}

API int pkgmgrinfo_pkginfo_get_disabled_pkginfo(const char *pkgid,
    pkgmgrinfo_pkginfo_h *handle)
{
  return pkgmgrinfo_pkginfo_get_usr_disabled_pkginfo(pkgid, _getuid(),
      handle);
}

API int pkgmgrinfo_pkginfo_get_all_pkginfo(const char *pkgid,
    pkgmgrinfo_pkginfo_h *handle)
{
  return pkgmgrinfo_pkginfo_get_usr_all_pkginfo(pkgid, _getuid(), handle);
}

API int pkgmgrinfo_pkginfo_get_usr_list_full(pkgmgrinfo_pkg_list_cb pkg_list_cb,
    int flag, void *user_data, uid_t uid)
{
  int ret;
  pkgmgrinfo_pkginfo_filter_h filter;

  if (pkg_list_cb == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  /* create an empty filter */
  ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = _pkginfo_get_filtered_foreach_pkginfo(uid,
      reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
      flag, pkg_list_cb, user_data);

  pkgmgrinfo_pkginfo_filter_destroy(filter);

  return ret;
}

API int pkgmgrinfo_pkginfo_get_list_full(pkgmgrinfo_pkg_list_cb pkg_list_cb,
    int flag, void *user_data)
{
  return pkgmgrinfo_pkginfo_get_usr_list_full(pkg_list_cb, flag,
      user_data, _getuid());
}

API int pkgmgrinfo_pkginfo_get_usr_list(pkgmgrinfo_pkg_list_cb pkg_list_cb,
    void *user_data, uid_t uid)
{
  int ret;
  pkgmgrinfo_pkginfo_filter_h filter;

  if (pkg_list_cb == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  /* create an empty filter */
  ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = _pkginfo_get_filtered_foreach_pkginfo(uid,
      reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
      PMINFO_PKGINFO_GET_ALL, pkg_list_cb, user_data);

  pkgmgrinfo_pkginfo_filter_destroy(filter);

  return ret;
}

API int pkgmgrinfo_pkginfo_get_list(pkgmgrinfo_pkg_list_cb pkg_list_cb,
    void *user_data)
{
  return pkgmgrinfo_pkginfo_get_usr_list(pkg_list_cb, user_data,
      _getuid());
}

API int pkgmgrinfo_pkginfo_get_usr_disabled_list(
    pkgmgrinfo_pkg_list_cb pkg_list_cb, void *user_data, uid_t uid)
{
  int ret;
  pkgmgrinfo_pkginfo_filter_h filter;

  if (pkg_list_cb == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
      PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, true);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = _pkginfo_get_filtered_foreach_pkginfo(uid,
      reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
      PMINFO_PKGINFO_GET_ALL, pkg_list_cb, user_data);

  pkgmgrinfo_pkginfo_filter_destroy(filter);

  return ret;
}

API int pkgmgrinfo_pkginfo_get_disabled_list(pkgmgrinfo_pkg_list_cb pkg_list_cb,
    void *user_data)
{
  return pkgmgrinfo_pkginfo_get_usr_disabled_list(pkg_list_cb, user_data,
      _getuid());
}

API int pkgmgrinfo_pkginfo_get_pkgname(pkgmgrinfo_pkginfo_h handle, char **pkg_name)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(pkg_name == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetPackage() == nullptr)
    return PMINFO_R_ERROR;

  *pkg_name = const_cast<char*>(info->pkg_info->GetPackage());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_pkgid(pkgmgrinfo_pkginfo_h handle, char **pkgid)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(pkgid == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetPackage() == nullptr)
    return PMINFO_R_ERROR;

  *pkgid = const_cast<char*>(info->pkg_info->GetPackage());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_type(pkgmgrinfo_pkginfo_h handle, char **type)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(type == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetType() == nullptr)
    *type = const_cast<char*>("");
  else
    *type = const_cast<char*>(info->pkg_info->GetType());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_version(pkgmgrinfo_pkginfo_h handle, char **version)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(version == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetVersion() == nullptr)
    *version = const_cast<char*>("");
  else
    *version = const_cast<char*>(info->pkg_info->GetVersion());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_api_version(pkgmgrinfo_pkginfo_h handle, char **api_version)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(api_version == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetApiVersion() == nullptr)
    *api_version = const_cast<char*>("");
  else
    *api_version = const_cast<char*>(info->pkg_info->GetApiVersion());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_tep_name(pkgmgrinfo_pkginfo_h handle, char **tep_name)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(tep_name == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetTepName() == nullptr)
    return PMINFO_R_ERROR;

  *tep_name = const_cast<char*>(info->pkg_info->GetTepName());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_zip_mount_file(pkgmgrinfo_pkginfo_h handle, char **zip_mount_file)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(zip_mount_file == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetZipMountFile() == nullptr)
    *zip_mount_file = const_cast<char*>("");
  else
    *zip_mount_file = const_cast<char*>(info->pkg_info->GetZipMountFile());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_external_image_path(pkgmgrinfo_pkginfo_h handle, char **ext_image_path)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(ext_image_path == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetExternalPath() == nullptr)
    return PMINFO_R_ENOENT;

  *ext_image_path = const_cast<char*>(info->pkg_info->GetExternalPath());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_install_location(pkgmgrinfo_pkginfo_h handle, pkgmgrinfo_install_location *location)
{
  const char *val;
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(location == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetInstallLocation() == nullptr)
    return PMINFO_R_ERROR;

  val = info->pkg_info->GetInstallLocation();
  if (strcmp(val, "internal-only") == 0)
    *location = PMINFO_INSTALL_LOCATION_INTERNAL_ONLY;
  else if (strcmp(val, "prefer-external") == 0)
    *location = PMINFO_INSTALL_LOCATION_PREFER_EXTERNAL;
  else
    *location = PMINFO_INSTALL_LOCATION_AUTO;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_package_size(pkgmgrinfo_pkginfo_h handle, int *size)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(size == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetPackageSize() == nullptr) {
    *size = 0;
    return PMINFO_R_OK;
  }

  *size = atoi(info->pkg_info->GetPackageSize());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_icon(pkgmgrinfo_pkginfo_h handle, char **icon)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr");
  retvm_if(icon == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  auto iter = info->pkg_info->GetIcon();
  if (iter.begin() == iter.end())
    return PMINFO_R_ERROR;

  pc::Icon result(*iter.begin());
  /* TODO : should we return empty string if there was no icon? */
  if (result.Text() == nullptr)
    *icon = const_cast<char*>("");
  else
    *icon = const_cast<char*>(result.Text());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_label(pkgmgrinfo_pkginfo_h handle, char **label)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr");
  retvm_if(label == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  auto iter = info->pkg_info->GetLabel();
  if (iter.begin() == iter.end())
    return PMINFO_R_ERROR;

  pc::Label result(*iter.begin());
  /* TODO : should we return empty string if there was no label? */
  if (result.Text() == nullptr)
    *label = const_cast<char*>("");
  else
    *label = const_cast<char*>(result.Text());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_description(pkgmgrinfo_pkginfo_h handle, char **description)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(description == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  auto iter = info->pkg_info->GetDescription();
  if (iter.begin() == iter.end())
    return PMINFO_R_ERROR;

  pc::Description result(*iter.begin());
  if (result.Text() == nullptr)
    *description = const_cast<char*>("");
  else
    *description = const_cast<char*>(result.Text());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_author_name(pkgmgrinfo_pkginfo_h handle, char **author_name)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(author_name == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  auto iter = info->pkg_info->GetAuthor();
  if (iter.begin() == iter.end())
    return PMINFO_R_ERROR;

  pc::Author result(*iter.begin());
  if (result.Text() == nullptr)
    *author_name = const_cast<char*>("");
  else
    *author_name = const_cast<char*>(result.Text());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_author_email(pkgmgrinfo_pkginfo_h handle, char **author_email)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(author_email == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  auto iter = info->pkg_info->GetAuthor();
  if (iter.begin() == iter.end())
    return PMINFO_R_ERROR;

  pc::Author result(*iter.begin());
  if (result.Email() == nullptr)
    *author_email = const_cast<char*>("");
  else
    *author_email = const_cast<char*>(result.Email());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_author_href(pkgmgrinfo_pkginfo_h handle, char **author_href)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(author_href == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  auto iter = info->pkg_info->GetAuthor();
  if (iter.begin() == iter.end())
    return PMINFO_R_ERROR;

  pc::Author result(*iter.begin());
  if (result.Href() == nullptr)
    *author_href = const_cast<char*>("");
  else
    *author_href = const_cast<char*>(result.Href());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_installed_storage(pkgmgrinfo_pkginfo_h handle, pkgmgrinfo_installed_storage *storage)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(storage == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  const char* installed_storage = nullptr;
  if (info->pkg_info == nullptr ||
      (installed_storage = info->pkg_info->GetInstalledStorage()) == nullptr)
    return PMINFO_R_ERROR;

  if (strcmp(installed_storage, "installed_internal") == 0)
    *storage = PMINFO_INTERNAL_STORAGE;
  else if (strcmp(installed_storage, "installed_external") == 0)
    *storage = PMINFO_EXTERNAL_STORAGE;
  else if (strcmp(installed_storage, "installed_extended") == 0)
    *storage = PMINFO_EXTENDED_STORAGE;
  else
    return PMINFO_R_ERROR;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_installed_time(pkgmgrinfo_pkginfo_h handle, int *installed_time)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(installed_time == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetInstalledTime() == nullptr)
    return PMINFO_R_ERROR;

  *installed_time = atoi(info->pkg_info->GetInstalledTime());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_storeclientid(pkgmgrinfo_pkginfo_h handle, char **storeclientid)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(storeclientid == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetStoreClientId() == nullptr)
    *storeclientid = const_cast<char*>("");
  else
    *storeclientid = const_cast<char*>(info->pkg_info->GetStoreClientId());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_mainappid(pkgmgrinfo_pkginfo_h handle, char **mainappid)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(mainappid == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetMainAppId() == nullptr)
    return PMINFO_R_ERROR;

  *mainappid = const_cast<char*>(info->pkg_info->GetMainAppId());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_url(pkgmgrinfo_pkginfo_h handle, char **url)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(url == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetPackageUrl() == nullptr)
    *url = const_cast<char*>("");
  else
    *url = const_cast<char*>(info->pkg_info->GetPackageUrl());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_root_path(pkgmgrinfo_pkginfo_h handle, char **path)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(path == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetRootPath() == nullptr)
    return PMINFO_R_ERROR;

  *path = const_cast<char*>(info->pkg_info->GetRootPath());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_csc_path(pkgmgrinfo_pkginfo_h handle, char **path)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(path == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetCscPath() == nullptr)
    *path = const_cast<char*>("");
  else
    *path = const_cast<char*>(info->pkg_info->GetCscPath());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_res_type(pkgmgrinfo_pkginfo_h handle,
    char **res_type)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(res_type == nullptr, PMINFO_R_EINVAL,
      "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetResType() == nullptr)
    return PMINFO_R_ENOENT;

  *res_type = const_cast<char*>(info->pkg_info->GetResType());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_res_version(pkgmgrinfo_pkginfo_h handle,
    char **res_version)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(res_version == nullptr, PMINFO_R_EINVAL,
      "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetResVersion() == nullptr)
    return PMINFO_R_ENOENT;

  *res_version = const_cast<char*>(info->pkg_info->GetResVersion());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_light_user_switch_mode(pkgmgrinfo_pkginfo_h handle, char **mode)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(mode == nullptr, PMINFO_R_EINVAL,
      "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetLightUserSwitchMode() == nullptr)
    return PMINFO_R_ERROR;

  *mode = const_cast<char*>(info->pkg_info->GetLightUserSwitchMode());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_first_installed_time(pkgmgrinfo_pkginfo_h handle, time_t *first_installed_time)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(first_installed_time == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetFirstInstalledTime() == nullptr)
    return PMINFO_R_ERROR;

  *first_installed_time = atol(info->pkg_info->GetFirstInstalledTime());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_support_mode(pkgmgrinfo_pkginfo_h handle, int *support_mode)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(support_mode == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
  if (info->pkg_info != nullptr && info->pkg_info->GetSupportMode() != nullptr)
    *support_mode = atoi(info->pkg_info->GetSupportMode());
  else
    *support_mode = 0;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_accessible(pkgmgrinfo_pkginfo_h handle, bool *accessible)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(accessible == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

#if 0 /* smack issue occured, check later */
  char *pkgid = nullptr;
  pkgmgrinfo_pkginfo_get_pkgid(handle, &pkgid);
  if (pkgid == nullptr) {
     _LOGD("invalid func parameters\n");
     return PMINFO_R_ERROR;
  }
   _LOGD("pkgmgr_get_pkg_external_validation() called\n");

  FILE *fp = nullptr;
  char app_mmc_path[FILENAME_MAX] = { 0, };
  char app_dir_path[FILENAME_MAX] = { 0, };
  char app_mmc_internal_path[FILENAME_MAX] = { 0, };
  snprintf(app_dir_path, FILENAME_MAX, "%s%s", PKG_INSTALLATION_PATH, pkgid);
  snprintf(app_mmc_path, FILENAME_MAX, "%s%s", PKG_SD_PATH, pkgid);
  snprintf(app_mmc_internal_path, FILENAME_MAX, "%s%s/.mmc", PKG_INSTALLATION_PATH, pkgid);

  /*check whether application is in external memory or not */
  fp = fopen(app_mmc_path, "r");
  if (fp == nullptr) {
    _LOGD(" app path in external memory not accesible\n");
  } else {
    fclose(fp);
    fp = nullptr;
    *accessible = 1;
    _LOGD("pkgmgr_get_pkg_external_validation() : SD_CARD \n");
    return PMINFO_R_OK;
  }

  /*check whether application is in internal or not */
  if (fp == nullptr) {
    _LOGD(" app path in internal memory not accesible\n");
    *accessible = 0;
    return PMINFO_R_ERROR;
  } else {
    fclose(fp);
    /*check whether the application is installed in SD card
    but SD card is not present*/
    fp = fopen(app_mmc_internal_path, "r");
    if (fp == nullptr) {
      *accessible = 1;
      _LOGD("pkgmgr_get_pkg_external_validation() : INTERNAL_MEM \n");
      return PMINFO_R_OK;
    } else {
      *accessible = 0;
      _LOGD("pkgmgr_get_pkg_external_validation() : ERROR_MMC_STATUS \n");
    }
    fclose(fp);
  }

  _LOGD("pkgmgr_get_pkg_external_validation() end\n");
#endif

  *accessible = 1;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_removable(pkgmgrinfo_pkginfo_h handle, bool *removable)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(removable == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetRemovable() == nullptr)
    return PMINFO_R_ERROR;

  *removable = _get_bool_value(info->pkg_info->GetRemovable());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_movable(pkgmgrinfo_pkginfo_h handle, bool *movable)
{
  char *val;
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(movable == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetInstallLocation() == nullptr)
    return PMINFO_R_ERROR;

  val = const_cast<char*>(info->pkg_info->GetInstallLocation());
  if (strcmp(val, "internal-only") == 0)
    *movable = 0;
  else
    *movable = 1;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_preload(pkgmgrinfo_pkginfo_h handle, bool *preload)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(preload == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetPreload() == nullptr)
    return PMINFO_R_ERROR;

  *preload = _get_bool_value(info->pkg_info->GetPreload());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_system(pkgmgrinfo_pkginfo_h handle, bool *system)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(system == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetSystem() == nullptr)
    return PMINFO_R_ERROR;

  *system = _get_bool_value(info->pkg_info->GetSystem());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_readonly(pkgmgrinfo_pkginfo_h handle, bool *readonly)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(readonly == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetReadonly() == nullptr)
    return PMINFO_R_ERROR;

  *readonly = _get_bool_value(info->pkg_info->GetReadonly());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_update(pkgmgrinfo_pkginfo_h handle, bool *update)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(update == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetUpdate() == nullptr)
    return PMINFO_R_ERROR;

  *update = _get_bool_value(info->pkg_info->GetUpdate());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_support_disable(pkgmgrinfo_pkginfo_h handle, bool *support_disable)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(support_disable == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetSupportDisable() == nullptr)
    return PMINFO_R_ERROR;

  *support_disable = _get_bool_value(info->pkg_info->GetSupportDisable());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_global(pkgmgrinfo_pkginfo_h handle, bool *global)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(global == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetForAllUsers() == nullptr)
    return PMINFO_R_ERROR;

  *global = _get_bool_value(info->pkg_info->GetForAllUsers());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_for_all_users(pkgmgrinfo_pkginfo_h handle, bool *for_all_users)
{
  return pkgmgrinfo_pkginfo_is_global(handle, for_all_users);
}

API int pkgmgrinfo_pkginfo_is_lib(pkgmgrinfo_pkginfo_h handle, bool *lib)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(lib == nullptr, PMINFO_R_EINVAL,
      "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetLib() == nullptr)
    return PMINFO_R_ERROR;

  *lib = _get_bool_value(info->pkg_info->GetLib());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_destroy_pkginfo(pkgmgrinfo_pkginfo_h handle)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");

  __cleanup_pkginfo(info);

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_create(pkgmgrinfo_pkginfo_filter_h *handle)
{
  pkgmgrinfo_filter_x *filter;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "Filter handle output parameter is nullptr\n");

  filter = (pkgmgrinfo_filter_x *)calloc(1, sizeof(pkgmgrinfo_filter_x));
  if (filter == nullptr) {
    _LOGE("Out of Memory!!!");
    return PMINFO_R_ERROR;
  }

  *handle = filter;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_destroy(pkgmgrinfo_pkginfo_filter_h handle)
{
  pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "Filter handle input parameter is nullptr\n");

  if (filter->list)
    g_slist_free_full(filter->list,
        (GDestroyNotify)_pkgmgrinfo_node_destroy);

  if (filter->list_metadata)
    g_slist_free_full(filter->list_metadata,
        __destroy_metadata_node);
  if (filter->list_pkg_metadata)
    g_slist_free_full(filter->list_pkg_metadata,
        __destroy_metadata_node);

  free(filter);

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_add_int(pkgmgrinfo_pkginfo_filter_h handle,
        const char *property, const int value)
{
  char buf[PKG_VALUE_STRING_LEN_MAX] = {'\0'};
  char *val;
  GSList *link;
  int prop;
  pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
  pkgmgrinfo_node_x *node;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "Filter handle input parameter is nullptr\n");
  retvm_if(property == nullptr, PMINFO_R_EINVAL, "Filter handle input parameter is nullptr\n");

  prop = _pminfo_pkginfo_convert_to_prop_int(property);
  if (prop < E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_INT ||
    prop > E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_INT) {
    _LOGE("Invalid Integer Property\n");
    return PMINFO_R_EINVAL;
  }
  node = (pkgmgrinfo_node_x *)calloc(1, sizeof(pkgmgrinfo_node_x));
  if (node == nullptr) {
    _LOGE("Out of Memory!!!\n");
    return PMINFO_R_ERROR;
  }
  snprintf(buf, PKG_VALUE_STRING_LEN_MAX - 1, "%d", value);
  val = strndup(buf, PKG_VALUE_STRING_LEN_MAX - 1);
  if (val == nullptr) {
    _LOGE("Out of Memory\n");
    free(node);
    return PMINFO_R_ERROR;
  }
  node->prop = prop;
  node->value = val;
  /*If API is called multiple times for same property, we should override the previous values.
  Last value set will be used for filtering.*/
  link = g_slist_find_custom(filter->list, (gconstpointer)node, __compare_func);
  if (link) {
    _pkgmgrinfo_node_destroy(reinterpret_cast<pkgmgrinfo_node_x*>(link->data));
    filter->list = g_slist_delete_link(filter->list, link);
  }
  filter->list = g_slist_append(filter->list, (gpointer)node);
  return PMINFO_R_OK;

}

API int pkgmgrinfo_pkginfo_filter_add_bool(pkgmgrinfo_pkginfo_filter_h handle,
        const char *property, const bool value)
{
  char *val;
  GSList *link;
  int prop;
  pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
  pkgmgrinfo_node_x *node;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "Filter handle input parameter is nullptr\n");
  retvm_if(property == nullptr, PMINFO_R_EINVAL, "Filter handle input parameter is nullptr\n");

  prop = _pminfo_pkginfo_convert_to_prop_bool(property);
  if (prop < E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_BOOL ||
    prop > E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_BOOL) {
    _LOGE("Invalid Boolean Property\n");
    return PMINFO_R_EINVAL;
  }
  node = (pkgmgrinfo_node_x *)calloc(1, sizeof(pkgmgrinfo_node_x));
  if (node == nullptr) {
    _LOGE("Out of Memory!!!\n");
    return PMINFO_R_ERROR;
  }
  if (value)
    val = strndup("true", 4);
  else
    val = strndup("false", 5);
  if (val == nullptr) {
    _LOGE("Out of Memory\n");
    free(node);
    return PMINFO_R_ERROR;
  }
  node->prop = prop;
  node->value = val;
  /*If API is called multiple times for same property, we should override the previous values.
  Last value set will be used for filtering.*/
  link = g_slist_find_custom(filter->list, (gconstpointer)node, __compare_func);
  if (link) {
    _pkgmgrinfo_node_destroy(reinterpret_cast<pkgmgrinfo_node_x*>(link->data));
    filter->list = g_slist_delete_link(filter->list, link);
  }
  filter->list = g_slist_append(filter->list, (gpointer)node);
  return PMINFO_R_OK;

}

API int pkgmgrinfo_pkginfo_filter_add_string(pkgmgrinfo_pkginfo_filter_h handle,
        const char *property, const char *value)
{
  char *val;
  GSList *link;
  int prop;
  pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
  pkgmgrinfo_node_x *node;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "Filter handle input parameter is nullptr\n");
  retvm_if(property == nullptr, PMINFO_R_EINVAL, "Filter handle input parameter is nullptr\n");
  retvm_if(value == nullptr, PMINFO_R_EINVAL, "Filter handle input parameter is nullptr\n");

  prop = _pminfo_pkginfo_convert_to_prop_str(property);
  if (prop < E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_STR ||
    prop > E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_STR) {
    _LOGE("Invalid String Property\n");
    return PMINFO_R_EINVAL;
  }
  node = (pkgmgrinfo_node_x *)calloc(1, sizeof(pkgmgrinfo_node_x));
  if (node == nullptr) {
    _LOGE("Out of Memory!!!\n");
    return PMINFO_R_ERROR;
  }
  if (strcmp(value, PMINFO_PKGINFO_INSTALL_LOCATION_AUTO) == 0)
    val = strndup("auto", PKG_STRING_LEN_MAX - 1);
  else if (strcmp(value, PMINFO_PKGINFO_INSTALL_LOCATION_INTERNAL) == 0)
    val = strndup("internal-only", PKG_STRING_LEN_MAX - 1);
  else if (strcmp(value, PMINFO_PKGINFO_INSTALL_LOCATION_EXTERNAL) == 0)
    val = strndup("prefer-external", PKG_STRING_LEN_MAX - 1);
  else if (strcmp(value, "installed_internal") == 0)
    val = strndup("installed_internal", PKG_STRING_LEN_MAX - 1);
  else if (strcmp(value, "installed_external") == 0)
    val = strndup("installed_external", PKG_STRING_LEN_MAX - 1);
  else
    val = strndup(value, PKG_STRING_LEN_MAX - 1);
  if (val == nullptr) {
    _LOGE("Out of Memory\n");
    free(node);
    return PMINFO_R_ERROR;
  }
  node->prop = prop;
  node->value = val;
  /*If API is called multiple times for same property, we should override the previous values.
  Last value set will be used for filtering.*/
  link = g_slist_find_custom(filter->list, (gconstpointer)node, __compare_func);
  if (link) {
    _pkgmgrinfo_node_destroy(reinterpret_cast<pkgmgrinfo_node_x*>(link->data));
    filter->list = g_slist_delete_link(filter->list, link);
  }
  filter->list = g_slist_append(filter->list, (gpointer)node);
  return PMINFO_R_OK;

}

API int pkgmgrinfo_pkginfo_usr_filter_count(pkgmgrinfo_pkginfo_filter_h filter, int *count, uid_t uid)
{
  int ret;
  std::list<pc::PkgInfoHandle> list;

  if (filter == nullptr || count == nullptr) {
    _LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (__check_disable_filter_exist((pkgmgrinfo_filter_x *)filter) == false) {
    ret = pkgmgrinfo_pkginfo_filter_add_bool(filter,
        PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
    if (ret != PMINFO_R_OK)
      return PMINFO_R_ERROR;
  }

  pc::socket::SocketActivator::ActivateServer();
  if (!_need_db_access()) {
    LOGI("Read from ShmPkgReader start");
    ps::ShmPkgReader reader(uid);
    ret = reader.GetHandles(reinterpret_cast<pkgmgrinfo_filter_x*>(filter), list);
    LOGI("Read from ShmPkgReader end, list size(%zu)", list.size());
    if (ret != PMINFO_R_OK) {
      ret = _pkginfo_get_packages(uid,
          reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
          PMINFO_PKGINFO_GET_ALL, &list);
    }
  } else {
    ret = _pkginfo_get_packages(uid,
        reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
        PMINFO_PKGINFO_GET_ALL, &list);
  }
  if (ret == PMINFO_R_ERROR)
    return ret;

  *count = list.size();
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_count(pkgmgrinfo_pkginfo_filter_h handle, int *count)
{
  return pkgmgrinfo_pkginfo_usr_filter_count(handle, count, _getuid());
}

API int pkgmgrinfo_pkginfo_usr_filter_foreach_pkginfo(
    pkgmgrinfo_pkginfo_filter_h handle,
    pkgmgrinfo_pkg_list_cb pkg_cb, void *user_data, uid_t uid)
{
  if (handle == nullptr || pkg_cb == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  return _pkginfo_get_filtered_foreach_pkginfo(uid,
      reinterpret_cast<pkgmgrinfo_filter_x*>(handle),
      PMINFO_PKGINFO_GET_ALL, pkg_cb, user_data);
}

API int pkgmgrinfo_pkginfo_filter_foreach_pkginfo(pkgmgrinfo_pkginfo_filter_h handle,
        pkgmgrinfo_pkg_list_cb pkg_cb, void *user_data)
{
  return pkgmgrinfo_pkginfo_usr_filter_foreach_pkginfo(handle, pkg_cb, user_data, _getuid());
}

API int pkgmgrinfo_pkginfo_foreach_privilege(pkgmgrinfo_pkginfo_h handle,
      pkgmgrinfo_pkg_privilege_list_cb privilege_func, void *user_data)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr");
  retvm_if(privilege_func == nullptr, PMINFO_R_EINVAL, "Callback function is nullptr");

  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto priv : info->pkg_info->GetPrivileges()) {
    if (privilege_func(priv.Value(), user_data) < 0)
      return PMINFO_R_OK;
  }

  for (auto priv : info->pkg_info->GetAppdefinedPrivileges()) {
    if (privilege_func(priv.Value(), user_data) < 0)
      return PMINFO_R_OK;
  }
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_privilege_v2(pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_privilege_list_cb_v2 privilege_func,
    void *user_data)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr");
  retvm_if(privilege_func == nullptr, PMINFO_R_EINVAL, "Callback function is nullptr");
  int ret;
  pkgmgrinfo_privilege_x privilege_handle;
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto priv : info->pkg_info->GetPrivileges()) {
    privilege_handle.category = PMINFO_PRIVILEGE_NORMAL;
    privilege_handle.priv = reinterpret_cast<const void*>(&priv);
    ret = privilege_func(
        reinterpret_cast<pkgmgrinfo_pkginfo_privilege_h>(&privilege_handle),
        user_data);
    if (ret < 0)
      return PMINFO_R_OK;
  }

  for (auto priv : info->pkg_info->GetAppdefinedPrivileges()) {
    privilege_handle.category = PMINFO_PRIVILEGE_APPDEFINES;
    privilege_handle.priv = reinterpret_cast<const void*>(&priv);
    ret = privilege_func(
        reinterpret_cast<pkgmgrinfo_pkginfo_privilege_h>(&privilege_handle),
        user_data);
    if (ret < 0)
      return PMINFO_R_OK;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_get_privilege_category(pkgmgrinfo_pkginfo_privilege_h handle, pkgmgrinfo_privilege_category *category)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "privilege handle is nullptr");
  retvm_if(category == nullptr, PMINFO_R_EINVAL,
      "Argument supplied to hold return value is nullptr");

  *category = reinterpret_cast<pkgmgrinfo_privilege_x*>(handle)->category;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_get_privilege_name(pkgmgrinfo_pkginfo_privilege_h handle, char **name)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "privilege handle is nullptr");
  retvm_if(name == nullptr, PMINFO_R_EINVAL,
      "Argument supplied to hold return value is nullptr");

  int ret = PMINFO_R_OK;
  pkgmgrinfo_privilege_x *privilege_handle =
      reinterpret_cast<pkgmgrinfo_privilege_x*>(handle);
  switch (privilege_handle->category) {
  case PMINFO_PRIVILEGE_NORMAL:
    *name = const_cast<char*>(reinterpret_cast<const pc::Privilege*>(privilege_handle->priv)->Value());
    break;
  case PMINFO_PRIVILEGE_APPDEFINES:
    *name = const_cast<char*>(reinterpret_cast<const pc::AppdefinedPrivilege*>(
        privilege_handle->priv)->Value());
    break;
  default:
    LOGE("Invalid privilege category : %d",
        privilege_handle->category);
    ret = PMINFO_R_ERROR;
    break;
  }

  return ret;
}

API int pkgmgrinfo_get_privilege_type(pkgmgrinfo_pkginfo_privilege_h handle, char **type)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "privilege handle is nullptr");
  retvm_if(type == nullptr, PMINFO_R_EINVAL,
      "Argument supplied to hold return value is nullptr");

  int ret = PMINFO_R_OK;
  pkgmgrinfo_privilege_x *privilege_handle = (pkgmgrinfo_privilege_x *)handle;
  switch (privilege_handle->category) {
  case PMINFO_PRIVILEGE_NORMAL:
    *type = reinterpret_cast<const privilege_x*>(privilege_handle->priv)->type;
    break;
  case PMINFO_PRIVILEGE_APPDEFINES:
    *type = reinterpret_cast<const appdefined_privilege_x*>(
        privilege_handle->priv)->type;
    break;
  default:
    LOGE("Invalid privilege category : %d",
        privilege_handle->category);
    ret = PMINFO_R_ERROR;
    break;
  }

  return ret;
}

API int pkgmgrinfo_pkginfo_foreach_plugin(pkgmgrinfo_pkginfo_h handle,
      pkgmgrinfo_plugin_list_cb plugin_func, void *user_data)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr");
  retvm_if(plugin_func == nullptr, PMINFO_R_EINVAL,
      "Callback function is nullptr");
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto plugin : info->pkg_info->GetPlugin()) {
    if (plugin_func(plugin.Pkgid(), plugin.Appid(),
        plugin.PluginType(), plugin.PluginName(), user_data) < 0)
      return PMINFO_R_OK;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_appdefined_privilege(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_appdefined_privilege_list_cb privilege_func,
    void *user_data)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr");
  retvm_if(privilege_func == nullptr, PMINFO_R_EINVAL,
      "Callback function is nullptr");
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto priv : info->pkg_info->GetAppdefinedPrivileges()) {
    if (privilege_func(priv.Value(), priv.License(), user_data) < 0)
      break;
  }
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_dependency(pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_dependency_list_cb dependency_cb,
    void *user_data)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;
  if (handle == nullptr || dependency_cb == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto dep : info->pkg_info->GetDependencies()) {
    if (dependency_cb(info->pkg_info->GetPackage(), dep.DependsOn(),
        dep.Type(), dep.RequiredVersion(), user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

static void __free_depends_on(gpointer data)
{
  dependency_x *dep = (dependency_x *)data;
  pkgmgrinfo_basic_free_dependency(dep);
}

extern "C" {

/* This API is not exported at the header file */
API int pkgmgrinfo_pkginfo_foreach_depends_on_by_pkgid(const char *pkgid,
    pkgmgrinfo_pkg_dependency_list_cb dependency_cb,
    void *user_data, uid_t uid)
{
  int ret;
  GList *pkg_list = nullptr;
  GList *l;
  dependency_x *dep;

  if (pkgid == nullptr || dependency_cb == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  ret = _pkginfo_get_depends_on(uid, pkgid, &pkg_list);
  if (ret != PMINFO_R_OK)
    return PMINFO_R_ERROR;

  for (l = pkg_list; l != nullptr; l = g_list_next(l)) {
    dep = (dependency_x *)l->data;
    ret = dependency_cb(dep->pkgid, dep->depends_on,
        dep->type, dep->required_version, user_data);
    if (ret < 0)
      break;
  }
  g_list_free_full(pkg_list, __free_depends_on);

  return PMINFO_R_OK;
}

}

API int pkgmgrinfo_pkginfo_foreach_depends_on(pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_dependency_list_cb dependency_cb,
    void *user_data)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  if (handle == nullptr || dependency_cb == nullptr || info->pkg_info == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  return pkgmgrinfo_pkginfo_foreach_depends_on_by_pkgid(
                        info->pkg_info->GetPackage(), dependency_cb, user_data,
                        info->uid);
}

API int pkgmgrinfo_pkginfo_foreach_res_allowed_package(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_res_allowed_package_list_cb res_allowed_package_cb,
    void *user_data)
{
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  if (handle == nullptr || res_allowed_package_cb == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto res_allowed_package :
      info->pkg_info->GetResAllowedPackages()) {
    auto required_privilege =
        res_allowed_package.GetRequiredPrivileges();
    if (res_allowed_package_cb(
        res_allowed_package.AllowedPackage(),
        &required_privilege,
        user_data) < 0)
      return PMINFO_R_OK;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_required_privilege(
    required_privilege_h handle,
    pkgmgrinfo_pkg_privilege_list_cb privilege_func,
    void *user_data)
{
  auto* privs = reinterpret_cast<pc::Iterable<const char*>*>(handle);

  if (privilege_func == nullptr || privs == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  for (auto priv : *privs)
    if (privilege_func((char*)priv, user_data) < 0)
      return PMINFO_R_OK;

  return PMINFO_R_OK;
}

int __compare_package_version(const char *version, int *major,
    int *minor, int *macro, int *nano)
{
  char *version_temp = nullptr;
  char *major_str = nullptr;
  char *minor_str = nullptr;
  char *macro_str = nullptr;
  char *nano_str = nullptr;
  char *save_str = nullptr;

  if (version == nullptr || major == nullptr || minor == nullptr ||
    macro == nullptr || nano == nullptr) {
    return PMINFO_R_EINVAL;
  }

  version_temp = strdup(version);
  if (version_temp == nullptr) {
    LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  major_str = strtok_r(version_temp, ".", &save_str);
  if (major_str == nullptr) {
    _LOGE("major version is nullptr");
    free(version_temp);
    return PMINFO_R_ERROR;
  }

  minor_str = strtok_r(nullptr, ".", &save_str);
  if (minor_str == nullptr) {
    _LOGE("minor version is nullptr");
    free(version_temp);
    return PMINFO_R_ERROR;
  }

  *major = atoi(major_str);
  *minor = atoi(minor_str);
  *macro = 0;
  *nano = 0;
  macro_str = strtok_r(nullptr, ".", &save_str);
  if (macro_str == nullptr) {
    _LOGD("macro version is nullptr");
  } else {
    *macro = atoi(macro_str);
    nano_str = strtok_r(nullptr, ".", &save_str);
    if (nano_str) {
      *nano = atoi(nano_str);
      _LOGD("nano version exists");
    }
  }
  _LOGD("version = [%s] -> major = [%d], minor = [%d]," \
    " macro = [%d], nano = [%d]", version, *major,
    *minor, *macro, *nano);

  free(version_temp);

  return PMINFO_R_OK;
}

API int pkgmgrinfo_compare_package_version(const char *current_version,
    const char *target_version,
    pkgmgrinfo_version_compare_type *res)
{
  int ret = 0;
  int current_version_major = 0;
  int current_version_minor = 0;
  int current_version_macro = 0;
  int current_version_nano = 0;
  int target_version_major = 0;
  int target_version_minor = 0;
  int target_version_macro = 0;
  int target_version_nano = 0;

  if (current_version == nullptr || target_version == nullptr ||
    res == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  ret = __compare_package_version(target_version,
    &target_version_major, &target_version_minor,
    &target_version_macro, &target_version_nano);
  if (ret < 0) {
    _LOGE("Failed to compare target version(%d)", ret);
    return PMINFO_R_ERROR;
  }

  ret = __compare_package_version(current_version,
    &current_version_major,  &current_version_minor,
    &current_version_macro, &current_version_nano);
  if (ret < 0) {
    _LOGE("Failed to compare current version(%d)", ret);
    return PMINFO_R_ERROR;
  }

  _LOGD("new[%d.%d.%d.%d] old[%d.%d.%d.%d]", target_version_major,
    target_version_minor, target_version_macro,
    target_version_nano, current_version_major,
    current_version_minor, current_version_macro,
    target_version_nano);

  if (target_version_major > current_version_major)
    *res = PMINFO_VERSION_NEW;
  else if (target_version_major < current_version_major)
    *res = PMINFO_VERSION_OLD;
  else if (target_version_minor > current_version_minor)
    *res = PMINFO_VERSION_NEW;
  else if (target_version_minor < current_version_minor)
    *res = PMINFO_VERSION_OLD;
  else if (target_version_macro > current_version_macro)
    *res = PMINFO_VERSION_NEW;
  else if (target_version_macro < current_version_macro)
    *res = PMINFO_VERSION_OLD;
  else if (target_version_nano > current_version_nano)
    *res = PMINFO_VERSION_NEW;
  else if (target_version_nano < current_version_nano)
    *res = PMINFO_VERSION_OLD;
  else
    *res = PMINFO_VERSION_SAME;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_metadata(pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_metadata_list_cb metadata_func, void *user_data)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr");
  retvm_if(metadata_func == nullptr, PMINFO_R_EINVAL,
      "Callback function is nullptr");
  int ret = -1;
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto metadata : info->pkg_info->GetMetadata()) {
    if (metadata.Key()) {
      ret = metadata_func(metadata.Key(), metadata.Value() ?
          metadata.Value() : "", user_data);
      if (ret < 0)
        break;
    }
  }
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_metadata_filter_create(
    pkgmgrinfo_pkginfo_metadata_filter_h *handle)
{
  return pkgmgrinfo_pkginfo_filter_create(handle);
}

API int pkgmgrinfo_pkginfo_metadata_filter_destroy(
    pkgmgrinfo_pkginfo_metadata_filter_h handle)
{
  return pkgmgrinfo_pkginfo_filter_destroy(handle);
}

API int pkgmgrinfo_pkginfo_metadata_filter_add(
    pkgmgrinfo_pkginfo_metadata_filter_h handle,
    const char *key, const char *value)
{
  pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
  pkgmgrinfo_metadata_node_x *node;

  /* value can be nullptr.
   * In that case all pkgs with specified key should be displayed
   */
  if (handle == nullptr || key == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  node = reinterpret_cast<pkgmgrinfo_metadata_node_x*>(
      calloc(1, sizeof(pkgmgrinfo_metadata_node_x)));
  if (node == nullptr) {
    LOGE("out of memory");
    return PMINFO_R_ERROR;
  }

  node->key = strdup(key);
  if (value && strlen(value))
    node->value = strdup(value);

  filter->list_pkg_metadata = g_slist_append(filter->list_pkg_metadata,
      (gpointer)node);

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_usr_metadata_filter_foreach(
    pkgmgrinfo_pkginfo_metadata_filter_h handle,
    pkgmgrinfo_pkg_list_cb pkg_cb, void *user_data, uid_t uid)
{
  if (handle == nullptr || pkg_cb == nullptr) {
    LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;

  if (pkgmgrinfo_pkginfo_filter_add_bool(filter,
      PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false))
    return PMINFO_R_ERROR;

  return _pkginfo_get_filtered_foreach_pkginfo(uid,
      reinterpret_cast<pkgmgrinfo_filter_x*>(handle),
      PMINFO_PKGINFO_GET_ALL, pkg_cb, user_data);
}

API int pkgmgrinfo_pkginfo_metadata_filter_foreach(
    pkgmgrinfo_pkginfo_metadata_filter_h handle,
    pkgmgrinfo_pkg_list_cb pkg_cb, void *user_data)
{
  return pkgmgrinfo_pkginfo_usr_metadata_filter_foreach(handle, pkg_cb,
      user_data, _getuid());
}

API int pkgmgrinfo_pkginfo_get_metadata_value(
    pkgmgrinfo_pkginfo_h handle, const char *metadata_key,
    char **metadata_value)
{
  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr %d", 1);
  retvm_if(metadata_key == nullptr, PMINFO_R_EINVAL, "metadata_key is nullptr");
  retvm_if(metadata_value == nullptr, PMINFO_R_EINVAL,
      "metadata_value is nullptr");

  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  for (auto metadata : info->pkg_info->GetMetadata()) {
    if (!metadata.Key())
      continue;

    if (strcasecmp(metadata.Key(), metadata_key) == 0) {
      if (metadata.Value() == nullptr)
        *metadata_value = const_cast<char*>("");
      else
        *metadata_value = const_cast<char*>(metadata.Value());
      return PMINFO_R_OK;
    }
  }

  return PMINFO_R_EINVAL;
}

API int pkgmgrinfo_pkginfo_to_parcel(pkgmgrinfo_pkginfo_h handle, parcel_h* parcel)
{
  int ret;
  parcel_h result;
  constexpr uint32_t metadata_size = 4;
  uint32_t metadata[metadata_size];
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  if (info == nullptr || info->pkg_info == nullptr || parcel == nullptr) {
    _LOGE("invalid parameter");
    return PMINFO_R_ERROR;
  }

  // ad-hoc, to handle architecture issue (32 vs 64, BE vs LE)
  // we should send all integers in parcel API (not burst)
  metadata[0] = sizeof(void *);
  metadata[1] = sizeof(package_x);
  metadata[2] = info->uid;
  metadata[3] = info->pkg_info->GetDataSize();

  if (parcel_create(&result) != PARCEL_ERROR_NONE) {
    _LOGE("parcel_create fail");
    return PMINFO_R_ERROR;
  }

  for(uint32_t i = 0; i < metadata_size; i++) {
    ret = parcel_write_uint32(result, static_cast<uint32_t>(metadata[i]));
    if (ret != PARCEL_ERROR_NONE) {
      _LOGE("Failed to write metadata");
      parcel_destroy(result);
      return PMINFO_R_ERROR;
    }
  }

  uint32_t pure_data_size = info->pkg_info->GetDataSize() - sizeof(package_x);
  ret = parcel_burst_write(result, info->pkg_info->GetData(), pure_data_size);
  if (ret != PARCEL_ERROR_NONE) {
    _LOGE("Failed to write pkginfo data");
    parcel_destroy(result);
    return PMINFO_R_ERROR;
  }

  constexpr int n_item = sizeof(package_x) / (sizeof(void*));
  void **pkgx = (void **)(info->pkg_info->GetData() + pure_data_size);

  for(int i = 0; i < n_item; i++) {
    ret = parcel_write_int32(result,GPOINTER_TO_INT(pkgx[i]));
    if (ret != PARCEL_ERROR_NONE) {
      _LOGE("Failed to write pkginfo data");
      parcel_destroy(result);
      return PMINFO_R_ERROR;
    }
  }

  *parcel = result;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_from_parcel(parcel_h parcel, pkgmgrinfo_pkginfo_h* handle)
{
  int ret;
  pkgmgr_pkginfo_x *result;
  constexpr uint32_t metadata_size = 4;
  uint32_t metadata[metadata_size];

  if (handle == nullptr) {
    _LOGE("invalid parameter");
    return PMINFO_R_ERROR;
  }

  for(uint32_t i = 0; i<metadata_size; i++) {
    ret = parcel_read_uint32(parcel, &metadata[i]);
    if (ret != PARCEL_ERROR_NONE) {
      _LOGE("Failed to write metadata");
      return PMINFO_R_ERROR;
    }
  }
  // ad-hoc, to handle architecture issue (32 vs 64, BE vs LE)
  // metadata[0] : creator's ptr size
  // metadata[1] : creator's package_x size
  // metadata[2] : creator's uid
  // metadata[3] : size of following data

  uint32_t data_size = metadata[3] - metadata[1] + sizeof(package_x);
  uint32_t pure_data_size = metadata[3] - metadata[1];

  uint8_t* data = (uint8_t*)calloc(data_size, sizeof(uint8_t));
  if(data == nullptr) {
    _LOGE("out of memory");
    return PMINFO_R_ERROR;
  }

  ret = parcel_burst_read(parcel, data, metadata[3] - metadata[1]);
  if (ret != PARCEL_ERROR_NONE) {
    _LOGE("Failed to read data data");
    free(data);
    return PMINFO_R_ERROR;
  }

  // ad-hoc, to handle architecture issue (32 vs 64, BE vs LE)
  constexpr int pkgx_item_num = sizeof(package_x) / (sizeof(void*));
  void** pkgx = (void**)(data + pure_data_size);
  for(int i = 0; i < pkgx_item_num; i++) {
    int32_t value = 0;
    ret = parcel_read_int32(parcel, &value);
    if (ret != PARCEL_ERROR_NONE) {
      _LOGE("Failed to read pkginfo data");
      free(data);
      return PMINFO_R_ERROR;
    }

    if constexpr(sizeof(void*) == 4) {
      pkgx[i] = reinterpret_cast<void*>(value);
    } else {
      int64_t tmp = static_cast<int64_t>(value);
      pkgx[i] = reinterpret_cast<void*>(tmp);
    }
  }

  result = (pkgmgr_pkginfo_x*)calloc(1, sizeof(pkgmgr_pkginfo_x));
  if(result == nullptr) {
    _LOGE("out of memory");
    free(data);
    return PMINFO_R_ERROR;
  }

  result->pkg_info = new (std::nothrow) pc::PkgInfoHandle(data, data_size);
  if(result->pkg_info == nullptr) {
    _LOGE("Out of memory");
    free(data);
    __cleanup_pkginfo(result);
    return PMINFO_R_ERROR;
  }

  result->uid = metadata[2];
  result->locale = strdup(result->pkg_info->GetLocale());
  if(result->locale == nullptr) {
    _LOGE("Out of memory");
    __cleanup_pkginfo(result);
    return PMINFO_R_ERROR;
  }

  *handle = result;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_light_user_supported(
    pkgmgrinfo_pkginfo_h handle, bool *supported) {
  pkgmgr_pkginfo_x *info = (pkgmgr_pkginfo_x *)handle;

  retvm_if(handle == nullptr, PMINFO_R_EINVAL, "pkginfo handle is nullptr\n");
  retvm_if(supported == nullptr, PMINFO_R_EINVAL, "Argument supplied to hold return value is nullptr\n");

  if (info->pkg_info == nullptr || info->pkg_info->GetLightUserSwitchMode() == nullptr)
    return PMINFO_R_ERROR;

  *supported = strcasecmp(info->pkg_info->GetLightUserSwitchMode(), "default") ?
      true : false;

  return PMINFO_R_OK;
}
