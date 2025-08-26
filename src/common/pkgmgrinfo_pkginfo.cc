/*
 * Copyright (c) 2000 - 2025 Samsung Electronics Co., Ltd. All rights reserved.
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

#include "pkgmgr-info.h"

#include <ctype.h>
#include <glib.h>
#include <linux/limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/smack.h>
#include <sys/stat.h>
#include <unistd.h>

#include <chrono>
#include <string>
#include <memory>

#include "common/shared_memory/shm_pkg_reader.hh"
#include "manager/pkginfo_manager.h"
#include "pkgmgr_info_handle.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_extension.h"
#include "pkgmgrinfo_private.h"
#include "socket/socket_activator.hh"
#include "utils/logging.hh"

namespace pc = pkgmgr_common;
namespace ps = pkgmgr_common::shared_memory;

struct pkgmgr_pkginfo_x {
  uid_t uid;
  const pc::PkgInfoHandle* pkg_info;
  char* locale;
};

static bool GetBoolValue(const char* str) {
  if (str && !strcmp(str, "true"))
    return true;

  return false;
}

static gint CompareFunc(gconstpointer data1, gconstpointer data2) {
  const pkgmgrinfo_node_x* node1 =
      reinterpret_cast<const pkgmgrinfo_node_x*>(data1);
  const pkgmgrinfo_node_x* node2 =
      reinterpret_cast<const pkgmgrinfo_node_x*>(data2);
  if (node1->prop == node2->prop)
    return 0;

  if (node1->prop > node2->prop)
    return 1;

  return -1;
}

static gint PackageDisableCheckFunc(gconstpointer data1, gconstpointer data2) {
  const pkgmgrinfo_node_x* node =
      reinterpret_cast<const pkgmgrinfo_node_x*>(data1);
  if (node->prop == E_PMINFO_PKGINFO_PROP_PACKAGE_DISABLE)
    return 0;

  return 1;
}

static void DestroyMetadataNode(gpointer data) {
  pkgmgrinfo_metadata_node_x* node =
      reinterpret_cast<pkgmgrinfo_metadata_node_x*>(data);
  free(node->key);
  free(node->value);
  free(node);
}

static void CleanUpPkgInfo(pkgmgr_pkginfo_x* data) {
  if (data == nullptr)
    return;

  if (data->pkg_info)
    delete data->pkg_info;

  free(data);
}

static bool CheckDisableFilterExist(pkgmgrinfo_filter_x* filter) {
  if (filter == nullptr)
    return false;

  GSList* link =
      g_slist_find_custom(filter->list, nullptr, PackageDisableCheckFunc);
  if (link)
    return true;

  return false;
}

static int PkgInfoGetFilteredForeachPkgInfo(uid_t uid,
                                            pkgmgrinfo_filter_x* filter,
                                            int flag,
                                            pkgmgrinfo_pkg_list_cb pkg_list_cb,
                                            void* user_data) {
  int ret;
  std::list<pc::PkgInfoHandle> list;
  pkgmgr_pkginfo_x info;

  if (CheckDisableFilterExist(filter) == false) {
    ret = pkgmgrinfo_pkginfo_filter_add_bool(
        filter, PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
    if (ret != PMINFO_R_OK) {
      _LOGE("Failed to add filter");
      return PMINFO_R_ERROR;
    }
  }

  pc::socket::SocketActivator::ActivateServer();
  if (!_need_db_access()) {
    LOGI("Read from ShmPkgReader start");
    ps::ShmPkgReader reader(uid);
    ret =
        reader.GetHandles(reinterpret_cast<pkgmgrinfo_filter_x*>(filter), list);
    LOGI("Read from ShmPkgReader end, list size(%zu)", list.size());
    if (ret != PMINFO_R_OK) {
      ret = _pkginfo_get_packages(
          uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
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

static int PkgMgrInfoGetPkgInfo(const char* pkgid,
                                uid_t uid,
                                pkgmgrinfo_pkginfo_filter_h filter,
                                pkgmgrinfo_pkginfo_h* handle) {
  if (pkgid == nullptr || filter == nullptr || handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int ret;
  std::list<pc::PkgInfoHandle> list;
  pc::socket::SocketActivator::ActivateServer();
  if (!_need_db_access()) {
    LOGI("Read from ShmPkgReader start");
    ps::ShmPkgReader reader(uid);
    LOGI("Read from ShmPkgReader end, list size(%zu)", list.size());
    ret =
        reader.GetHandles(reinterpret_cast<pkgmgrinfo_filter_x*>(filter), list);
    LOGI("Read from ShmPkgReader end, list size(%zu)", list.size());
    if (ret != PMINFO_R_OK) {
      ret = _pkginfo_get_packages(
          uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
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

  pkgmgr_pkginfo_x* info =
      reinterpret_cast<pkgmgr_pkginfo_x*>(calloc(1, sizeof(pkgmgr_pkginfo_x)));
  if (info == nullptr) {
    _LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  info->uid = uid;
  info->pkg_info = new pc::PkgInfoHandle(std::move(list.front()));
  info->locale = const_cast<char*>(info->pkg_info->GetLocale());
  *handle = info;
  return ret;
}

API int pkgmgrinfo_pkginfo_get_usr_pkginfo(const char* pkgid,
                                           uid_t uid,
                                           pkgmgrinfo_pkginfo_h* handle) {
  if (pkgid == nullptr || handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_pkginfo_filter_h filter;
  int ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = pkgmgrinfo_pkginfo_filter_add_string(
      filter, PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = pkgmgrinfo_pkginfo_filter_add_bool(
      filter, PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }
  ret = PkgMgrInfoGetPkgInfo(pkgid, uid, filter, handle);
  pkgmgrinfo_pkginfo_filter_destroy(filter);

  return ret;
}

API int pkgmgrinfo_pkginfo_get_pkginfo(const char* pkgid,
                                       pkgmgrinfo_pkginfo_h* handle) {
  return pkgmgrinfo_pkginfo_get_usr_pkginfo(pkgid, _getuid(), handle);
}

API int pkgmgrinfo_pkginfo_get_usr_disabled_pkginfo(
    const char* pkgid,
    uid_t uid,
    pkgmgrinfo_pkginfo_h* handle) {
  if (pkgid == nullptr || handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_pkginfo_filter_h filter;
  int ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK) {
    return ret;
  }

  ret = pkgmgrinfo_pkginfo_filter_add_string(
      filter, PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = pkgmgrinfo_pkginfo_filter_add_bool(
      filter, PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, true);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = PkgMgrInfoGetPkgInfo(pkgid, uid, filter, handle);
  if (ret == PMINFO_R_ENOENT)
    LOGE("disabled pkginfo for [%s] is not existed for user [%d]", pkgid, uid);
  pkgmgrinfo_pkginfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_pkginfo_get_usr_all_pkginfo(const char* pkgid,
                                               uid_t uid,
                                               pkgmgrinfo_pkginfo_h* handle) {
  if (pkgid == nullptr || handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_pkginfo_filter_h filter;
  int ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = pkgmgrinfo_pkginfo_filter_add_string(
      filter, PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = pkgmgrinfo_pkginfo_filter_add_bool(
      filter, PMINFO_PKGINFO_PROP_PACKAGE_CHECK_STORAGE, false);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = PkgMgrInfoGetPkgInfo(pkgid, uid, filter, handle);
  pkgmgrinfo_pkginfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_pkginfo_get_disabled_pkginfo(const char* pkgid,
                                                pkgmgrinfo_pkginfo_h* handle) {
  return pkgmgrinfo_pkginfo_get_usr_disabled_pkginfo(pkgid, _getuid(), handle);
}

API int pkgmgrinfo_pkginfo_get_all_pkginfo(const char* pkgid,
                                           pkgmgrinfo_pkginfo_h* handle) {
  return pkgmgrinfo_pkginfo_get_usr_all_pkginfo(pkgid, _getuid(), handle);
}

API int pkgmgrinfo_pkginfo_get_usr_list_full(pkgmgrinfo_pkg_list_cb pkg_list_cb,
                                             int flag,
                                             void* user_data,
                                             uid_t uid) {
  if (pkg_list_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  /* create an empty filter */
  pkgmgrinfo_pkginfo_filter_h filter;
  int ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = PkgInfoGetFilteredForeachPkgInfo(
      uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter), flag, pkg_list_cb,
      user_data);
  pkgmgrinfo_pkginfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_pkginfo_get_list_full(pkgmgrinfo_pkg_list_cb pkg_list_cb,
                                         int flag,
                                         void* user_data) {
  return pkgmgrinfo_pkginfo_get_usr_list_full(pkg_list_cb, flag, user_data,
                                              _getuid());
}

API int pkgmgrinfo_pkginfo_get_usr_list(pkgmgrinfo_pkg_list_cb pkg_list_cb,
                                        void* user_data,
                                        uid_t uid) {
  if (pkg_list_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  /* create an empty filter */
  pkgmgrinfo_pkginfo_filter_h filter;
  int ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = PkgInfoGetFilteredForeachPkgInfo(
      uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
      PMINFO_PKGINFO_GET_ALL, pkg_list_cb, user_data);
  pkgmgrinfo_pkginfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_pkginfo_get_list(pkgmgrinfo_pkg_list_cb pkg_list_cb,
                                    void* user_data) {
  return pkgmgrinfo_pkginfo_get_usr_list(pkg_list_cb, user_data, _getuid());
}

API int pkgmgrinfo_pkginfo_get_usr_disabled_list(
    pkgmgrinfo_pkg_list_cb pkg_list_cb,
    void* user_data,
    uid_t uid) {
  if (pkg_list_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_pkginfo_filter_h filter;
  int ret = pkgmgrinfo_pkginfo_filter_create(&filter);
  if (ret != PMINFO_R_OK)
    return ret;

  ret = pkgmgrinfo_pkginfo_filter_add_bool(
      filter, PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, true);
  if (ret != PMINFO_R_OK) {
    pkgmgrinfo_pkginfo_filter_destroy(filter);
    return PMINFO_R_ERROR;
  }

  ret = PkgInfoGetFilteredForeachPkgInfo(
      uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
      PMINFO_PKGINFO_GET_ALL, pkg_list_cb, user_data);
  pkgmgrinfo_pkginfo_filter_destroy(filter);
  return ret;
}

API int pkgmgrinfo_pkginfo_get_disabled_list(pkgmgrinfo_pkg_list_cb pkg_list_cb,
                                             void* user_data) {
  return pkgmgrinfo_pkginfo_get_usr_disabled_list(pkg_list_cb, user_data,
                                                  _getuid());
}

API int pkgmgrinfo_pkginfo_get_pkgname(pkgmgrinfo_pkginfo_h handle,
                                       char** pkg_name) {
  if (handle == nullptr || pkg_name == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetPackage() == nullptr)
    return PMINFO_R_ERROR;

  *pkg_name = const_cast<char*>(info->pkg_info->GetPackage());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_pkgid(pkgmgrinfo_pkginfo_h handle,
                                     char** pkgid) {
  if (handle == nullptr || pkgid == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetPackage() == nullptr)
    return PMINFO_R_ERROR;

  *pkgid = const_cast<char*>(info->pkg_info->GetPackage());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_type(pkgmgrinfo_pkginfo_h handle, char** type) {
  if (handle == nullptr || type == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetType() == nullptr)
    *type = const_cast<char*>("");
  else
    *type = const_cast<char*>(info->pkg_info->GetType());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_version(pkgmgrinfo_pkginfo_h handle,
                                       char** version) {
  if (handle == nullptr || version == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetVersion() == nullptr)
    *version = const_cast<char*>("");
  else
    *version = const_cast<char*>(info->pkg_info->GetVersion());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_api_version(pkgmgrinfo_pkginfo_h handle,
                                           char** api_version) {
  if (handle == nullptr || api_version == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetApiVersion() == nullptr)
    *api_version = const_cast<char*>("");
  else
    *api_version = const_cast<char*>(info->pkg_info->GetApiVersion());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_tep_name(pkgmgrinfo_pkginfo_h handle,
                                        char** tep_name) {
  if (handle == nullptr || tep_name == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetTepName() == nullptr)
    return PMINFO_R_ERROR;

  *tep_name = const_cast<char*>(info->pkg_info->GetTepName());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_zip_mount_file(pkgmgrinfo_pkginfo_h handle,
                                              char** zip_mount_file) {
  if (handle == nullptr || zip_mount_file == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetZipMountFile() == nullptr)
    *zip_mount_file = const_cast<char*>("");
  else
    *zip_mount_file = const_cast<char*>(info->pkg_info->GetZipMountFile());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_external_image_path(pkgmgrinfo_pkginfo_h handle,
                                                   char** ext_image_path) {
  if (handle == nullptr || ext_image_path == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetExternalPath() == nullptr)
    return PMINFO_R_ENOENT;

  *ext_image_path = const_cast<char*>(info->pkg_info->GetExternalPath());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_install_location(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_install_location* location) {
  if (handle == nullptr || location == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr ||
      info->pkg_info->GetInstallLocation() == nullptr)
    return PMINFO_R_ERROR;

  const char* val = info->pkg_info->GetInstallLocation();
  if (strcmp(val, "internal-only") == 0)
    *location = PMINFO_INSTALL_LOCATION_INTERNAL_ONLY;
  else if (strcmp(val, "prefer-external") == 0)
    *location = PMINFO_INSTALL_LOCATION_PREFER_EXTERNAL;
  else
    *location = PMINFO_INSTALL_LOCATION_AUTO;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_package_size(pkgmgrinfo_pkginfo_h handle,
                                            int* size) {
  if (handle == nullptr || size == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetPackageSize() == nullptr) {
    *size = 0;
    return PMINFO_R_OK;
  }

  *size = atoi(info->pkg_info->GetPackageSize());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_icon(pkgmgrinfo_pkginfo_h handle, char** icon) {
  if (handle == nullptr || icon == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  auto iter = info->pkg_info->GetIcon();
  if (iter.begin() == iter.end())
    return PMINFO_R_ERROR;

  pc::Icon result(*iter.begin());
  if (result.Text() == nullptr)
    *icon = const_cast<char*>("");
  else
    *icon = const_cast<char*>(result.Text());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_label(pkgmgrinfo_pkginfo_h handle,
                                     char** label) {
  if (handle == nullptr || label == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  auto iter = info->pkg_info->GetLabel();
  if (iter.begin() == iter.end())
    return PMINFO_R_ERROR;

  pc::Label result(*iter.begin());
  if (result.Text() == nullptr)
    *label = const_cast<char*>("");
  else
    *label = const_cast<char*>(result.Text());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_description(pkgmgrinfo_pkginfo_h handle,
                                           char** description) {
  if (handle == nullptr || description == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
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

API int pkgmgrinfo_pkginfo_get_author_name(pkgmgrinfo_pkginfo_h handle,
                                           char** author_name) {
  if (handle == nullptr || author_name == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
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

API int pkgmgrinfo_pkginfo_get_author_email(pkgmgrinfo_pkginfo_h handle,
                                            char** author_email) {
  if (handle == nullptr || author_email == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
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

API int pkgmgrinfo_pkginfo_get_author_href(pkgmgrinfo_pkginfo_h handle,
                                           char** author_href) {
  if (handle == nullptr || author_href == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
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

API int pkgmgrinfo_pkginfo_get_installed_storage(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_installed_storage* storage) {
  if (handle == nullptr || storage == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  const char* installed_storage = info->pkg_info->GetInstalledStorage();
  if (installed_storage == nullptr)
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

API int pkgmgrinfo_pkginfo_get_installed_time(pkgmgrinfo_pkginfo_h handle,
                                              int* installed_time) {
  if (handle == nullptr || installed_time == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr ||
      info->pkg_info->GetInstalledTime() == nullptr)
    return PMINFO_R_ERROR;

  *installed_time = atoi(info->pkg_info->GetInstalledTime());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_storeclientid(pkgmgrinfo_pkginfo_h handle,
                                             char** storeclientid) {
  if (handle == nullptr || storeclientid == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetStoreClientId() == nullptr)
    *storeclientid = const_cast<char*>("");
  else
    *storeclientid = const_cast<char*>(info->pkg_info->GetStoreClientId());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_mainappid(pkgmgrinfo_pkginfo_h handle,
                                         char** mainappid) {
  if (handle == nullptr || mainappid == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetMainAppId() == nullptr)
    return PMINFO_R_ERROR;

  *mainappid = const_cast<char*>(info->pkg_info->GetMainAppId());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_url(pkgmgrinfo_pkginfo_h handle, char** url) {
  if (handle == nullptr || url == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetPackageUrl() == nullptr)
    *url = const_cast<char*>("");
  else
    *url = const_cast<char*>(info->pkg_info->GetPackageUrl());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_root_path(pkgmgrinfo_pkginfo_h handle,
                                         char** path) {
  if (handle == nullptr || path == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetRootPath() == nullptr)
    return PMINFO_R_ERROR;

  *path = const_cast<char*>(info->pkg_info->GetRootPath());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_csc_path(pkgmgrinfo_pkginfo_h handle,
                                        char** path) {
  if (handle == nullptr || path == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetCscPath() == nullptr)
    *path = const_cast<char*>("");
  else
    *path = const_cast<char*>(info->pkg_info->GetCscPath());

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_res_type(pkgmgrinfo_pkginfo_h handle,
                                        char** res_type) {
  if (handle == nullptr || res_type == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetResType() == nullptr)
    return PMINFO_R_ENOENT;

  *res_type = const_cast<char*>(info->pkg_info->GetResType());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_res_version(pkgmgrinfo_pkginfo_h handle,
                                           char** res_version) {
  if (handle == nullptr || res_version == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetResVersion() == nullptr)
    return PMINFO_R_ENOENT;

  *res_version = const_cast<char*>(info->pkg_info->GetResVersion());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_light_user_switch_mode(
    pkgmgrinfo_pkginfo_h handle,
    char** mode) {
  if (handle == nullptr || mode == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  if (info->pkg_info->GetLightUserSwitchMode() == nullptr)
    return PMINFO_R_ERROR;

  *mode = const_cast<char*>(info->pkg_info->GetLightUserSwitchMode());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_first_installed_time(
    pkgmgrinfo_pkginfo_h handle,
    time_t* first_installed_time) {
  if (handle == nullptr || first_installed_time == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr ||
      info->pkg_info->GetFirstInstalledTime() == nullptr)
    return PMINFO_R_ERROR;

  *first_installed_time = atol(info->pkg_info->GetFirstInstalledTime());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_get_support_mode(pkgmgrinfo_pkginfo_h handle,
                                            int* support_mode) {
  if (handle == nullptr || support_mode == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info != nullptr && info->pkg_info->GetSupportMode() != nullptr)
    *support_mode = atoi(info->pkg_info->GetSupportMode());
  else
    *support_mode = 0;

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_accessible(pkgmgrinfo_pkginfo_h handle,
                                         bool* accessible) {
  if (handle == nullptr || accessible == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

#if 0 /* smack issue occured, check later */
  char *pkgid = nullptr;
  pkgmgrinfo_pkginfo_get_pkgid(handle, &pkgid);
  if (pkgid == nullptr) {
     _LOGD("invalid func parameters");
     return PMINFO_R_ERROR;
  }
   _LOGD("pkgmgr_get_pkg_external_validation() called");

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
    _LOGD(" app path in external memory not accesible");
  } else {
    fclose(fp);
    fp = nullptr;
    *accessible = 1;
    _LOGD("pkgmgr_get_pkg_external_validation() : SD_CARD ");
    return PMINFO_R_OK;
  }

  /*check whether application is in internal or not */
  if (fp == nullptr) {
    _LOGD(" app path in internal memory not accesible");
    *accessible = 0;
    return PMINFO_R_ERROR;
  } else {
    fclose(fp);
    /*check whether the application is installed in SD card
    but SD card is not present*/
    fp = fopen(app_mmc_internal_path, "r");
    if (fp == nullptr) {
      *accessible = 1;
      _LOGD("pkgmgr_get_pkg_external_validation() : INTERNAL_MEM ");
      return PMINFO_R_OK;
    } else {
      *accessible = 0;
      _LOGD("pkgmgr_get_pkg_external_validation() : ERROR_MMC_STATUS ");
    }
    fclose(fp);
  }

  _LOGD("pkgmgr_get_pkg_external_validation() end");
#endif

  *accessible = 1;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_removable(pkgmgrinfo_pkginfo_h handle,
                                        bool* removable) {
  if (handle == nullptr || removable == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetRemovable() == nullptr)
    return PMINFO_R_ERROR;

  *removable = GetBoolValue(info->pkg_info->GetRemovable());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_movable(pkgmgrinfo_pkginfo_h handle,
                                      bool* movable) {
  if (handle == nullptr || movable == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr ||
      info->pkg_info->GetInstallLocation() == nullptr)
    return PMINFO_R_ERROR;

  char* val = const_cast<char*>(info->pkg_info->GetInstallLocation());
  *movable = (strcmp(val, "internal-only") == 0) ? 0 : 1;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_preload(pkgmgrinfo_pkginfo_h handle,
                                      bool* preload) {
  if (handle == nullptr || preload == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetPreload() == nullptr)
    return PMINFO_R_ERROR;

  *preload = GetBoolValue(info->pkg_info->GetPreload());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_system(pkgmgrinfo_pkginfo_h handle,
                                     bool* system) {
  if (handle == nullptr || system == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetSystem() == nullptr)
    return PMINFO_R_ERROR;

  *system = GetBoolValue(info->pkg_info->GetSystem());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_readonly(pkgmgrinfo_pkginfo_h handle,
                                       bool* readonly) {
  if (handle == nullptr || readonly == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetReadonly() == nullptr)
    return PMINFO_R_ERROR;

  *readonly = GetBoolValue(info->pkg_info->GetReadonly());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_update(pkgmgrinfo_pkginfo_h handle,
                                     bool* update) {
  if (handle == nullptr || update == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetUpdate() == nullptr)
    return PMINFO_R_ERROR;

  *update = GetBoolValue(info->pkg_info->GetUpdate());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_support_disable(pkgmgrinfo_pkginfo_h handle,
                                              bool* support_disable) {
  if (handle == nullptr || support_disable == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr ||
      info->pkg_info->GetSupportDisable() == nullptr)
    return PMINFO_R_ERROR;

  *support_disable = GetBoolValue(info->pkg_info->GetSupportDisable());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_global(pkgmgrinfo_pkginfo_h handle,
                                     bool* global) {
  if (handle == nullptr || global == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetForAllUsers() == nullptr)
    return PMINFO_R_ERROR;

  *global = GetBoolValue(info->pkg_info->GetForAllUsers());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_for_all_users(pkgmgrinfo_pkginfo_h handle,
                                            bool* for_all_users) {
  return pkgmgrinfo_pkginfo_is_global(handle, for_all_users);
}

API int pkgmgrinfo_pkginfo_is_lib(pkgmgrinfo_pkginfo_h handle, bool* lib) {
  if (handle == nullptr || lib == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr || info->pkg_info->GetLib() == nullptr)
    return PMINFO_R_ERROR;

  *lib = GetBoolValue(info->pkg_info->GetLib());
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_destroy_pkginfo(pkgmgrinfo_pkginfo_h handle) {
  if (handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  CleanUpPkgInfo(info);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_create(pkgmgrinfo_pkginfo_filter_h* handle) {
  if (handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(
      calloc(1, sizeof(pkgmgrinfo_filter_x)));
  if (filter == nullptr) {
    _LOGE("Out of Memory");
    return PMINFO_R_ERROR;
  }

  *handle = filter;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_destroy(pkgmgrinfo_pkginfo_filter_h handle) {
  if (handle == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  if (filter->list) {
    g_slist_free_full(filter->list, reinterpret_cast<GDestroyNotify>(
                                        _pkgmgrinfo_node_destroy));
  }

  if (filter->list_metadata)
    g_slist_free_full(filter->list_metadata, DestroyMetadataNode);
  if (filter->list_pkg_metadata)
    g_slist_free_full(filter->list_pkg_metadata, DestroyMetadataNode);

  free(filter);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_add_int(pkgmgrinfo_pkginfo_filter_h handle,
                                          const char* property,
                                          const int value) {
  if (handle == nullptr || property == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int prop = _pminfo_pkginfo_convert_to_prop_int(property);
  if (prop < E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_INT ||
      prop > E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_INT) {
    _LOGE("Invalid Integer Property");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_node_x* node = reinterpret_cast<pkgmgrinfo_node_x*>(
      calloc(1, sizeof(pkgmgrinfo_node_x)));
  if (node == nullptr) {
    _LOGE("Out of Memory");
    return PMINFO_R_ERROR;
  }

  char* val = strdup(std::to_string(value).c_str());
  if (val == nullptr) {
    _LOGE("Out of Memory");
    free(node);
    return PMINFO_R_ERROR;
  }

  node->prop = prop;
  node->value = val;

  /*If API is called multiple times for same property, we should override the
  previous values. Last value set will be used for filtering.*/
  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  GSList* link = g_slist_find_custom(filter->list, node, CompareFunc);
  if (link) {
    _pkgmgrinfo_node_destroy(reinterpret_cast<pkgmgrinfo_node_x*>(link->data));
    filter->list = g_slist_delete_link(filter->list, link);
  }

  filter->list = g_slist_append(filter->list, node);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_add_bool(pkgmgrinfo_pkginfo_filter_h handle,
                                           const char* property,
                                           const bool value) {
  if (handle == nullptr || property == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int prop = _pminfo_pkginfo_convert_to_prop_bool(property);
  if (prop < E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_BOOL ||
      prop > E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_BOOL) {
    _LOGE("Invalid Boolean Property");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_node_x* node = reinterpret_cast<pkgmgrinfo_node_x*>(
      calloc(1, sizeof(pkgmgrinfo_node_x)));
  if (node == nullptr) {
    _LOGE("Out of Memory");
    return PMINFO_R_ERROR;
  }

  char* val = strdup(value ? "true" : "false");
  if (val == nullptr) {
    _LOGE("Out of Memory");
    free(node);
    return PMINFO_R_ERROR;
  }

  node->prop = prop;
  node->value = val;

  /*If API is called multiple times for same property, we should override the
  previous values. Last value set will be used for filtering.*/
  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  GSList* link = g_slist_find_custom(filter->list, node, CompareFunc);
  if (link) {
    _pkgmgrinfo_node_destroy(reinterpret_cast<pkgmgrinfo_node_x*>(link->data));
    filter->list = g_slist_delete_link(filter->list, link);
  }

  filter->list = g_slist_append(filter->list, node);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_filter_add_string(pkgmgrinfo_pkginfo_filter_h handle,
                                             const char* property,
                                             const char* value) {
  if (handle == nullptr || property == nullptr || value == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int prop = _pminfo_pkginfo_convert_to_prop_str(property);
  if (prop < E_PMINFO_PKGINFO_PROP_PACKAGE_MIN_STR ||
      prop > E_PMINFO_PKGINFO_PROP_PACKAGE_MAX_STR) {
    _LOGE("Invalid String Property");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_node_x* node = reinterpret_cast<pkgmgrinfo_node_x*>(
      calloc(1, sizeof(pkgmgrinfo_node_x)));
  if (node == nullptr) {
    _LOGE("Out of Memory!!!");
    return PMINFO_R_ERROR;
  }

  char* val;
  if (strcmp(value, PMINFO_PKGINFO_INSTALL_LOCATION_AUTO) == 0)
    val = strdup("auto");
  else if (strcmp(value, PMINFO_PKGINFO_INSTALL_LOCATION_INTERNAL) == 0)
    val = strdup("internal-only");
  else if (strcmp(value, PMINFO_PKGINFO_INSTALL_LOCATION_EXTERNAL) == 0)
    val = strdup("prefer-external");
  else if (strcmp(value, "installed_internal") == 0)
    val = strdup("installed_internal");
  else if (strcmp(value, "installed_external") == 0)
    val = strdup("installed_external");
  else
    val = strdup(value);

  if (val == nullptr) {
    _LOGE("Out of Memory");
    free(node);
    return PMINFO_R_ERROR;
  }

  node->prop = prop;
  node->value = val;

  /*If API is called multiple times for same property, we should override the
  previous values. Last value set will be used for filtering.*/
  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  GSList* link = g_slist_find_custom(filter->list, node, CompareFunc);
  if (link) {
    _pkgmgrinfo_node_destroy(reinterpret_cast<pkgmgrinfo_node_x*>(link->data));
    filter->list = g_slist_delete_link(filter->list, link);
  }

  filter->list = g_slist_append(filter->list, node);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_usr_filter_count(pkgmgrinfo_pkginfo_filter_h filter,
                                            int* count,
                                            uid_t uid) {
  if (filter == nullptr || count == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int ret;
  if (CheckDisableFilterExist(
          reinterpret_cast<pkgmgrinfo_filter_x*>(filter)) == false) {
    ret = pkgmgrinfo_pkginfo_filter_add_bool(
        filter, PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false);
    if (ret != PMINFO_R_OK)
      return PMINFO_R_ERROR;
  }

  pc::socket::SocketActivator::ActivateServer();
  std::list<pc::PkgInfoHandle> list;
  if (!_need_db_access()) {
    LOGI("Read from ShmPkgReader start");
    ps::ShmPkgReader reader(uid);
    ret =
        reader.GetHandles(reinterpret_cast<pkgmgrinfo_filter_x*>(filter), list);
    LOGI("Read from ShmPkgReader end, list size(%zu)", list.size());
    if (ret != PMINFO_R_OK) {
      ret = _pkginfo_get_packages(
          uid, reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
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

API int pkgmgrinfo_pkginfo_filter_count(pkgmgrinfo_pkginfo_filter_h handle,
                                        int* count) {
  return pkgmgrinfo_pkginfo_usr_filter_count(handle, count, _getuid());
}

API int pkgmgrinfo_pkginfo_usr_filter_foreach_pkginfo(
    pkgmgrinfo_pkginfo_filter_h handle,
    pkgmgrinfo_pkg_list_cb pkg_cb,
    void* user_data,
    uid_t uid) {
  if (handle == nullptr || pkg_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  return PkgInfoGetFilteredForeachPkgInfo(
      uid, reinterpret_cast<pkgmgrinfo_filter_x*>(handle),
      PMINFO_PKGINFO_GET_ALL, pkg_cb, user_data);
}

API int pkgmgrinfo_pkginfo_filter_foreach_pkginfo(
    pkgmgrinfo_pkginfo_filter_h handle,
    pkgmgrinfo_pkg_list_cb pkg_cb,
    void* user_data) {
  return pkgmgrinfo_pkginfo_usr_filter_foreach_pkginfo(handle, pkg_cb,
                                                       user_data, _getuid());
}

API int pkgmgrinfo_pkginfo_foreach_privilege(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_privilege_list_cb privilege_func,
    void* user_data) {
  if (handle == nullptr || privilege_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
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

API int pkgmgrinfo_pkginfo_foreach_privilege_v2(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_privilege_list_cb_v2 privilege_func,
    void* user_data) {
  if (handle == nullptr || privilege_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  int ret;
  pkgmgrinfo_privilege_x privilege_handle;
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

API int pkgmgrinfo_get_privilege_category(
    pkgmgrinfo_pkginfo_privilege_h handle,
    pkgmgrinfo_privilege_category* category) {
  if (handle == nullptr || category == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  *category = reinterpret_cast<pkgmgrinfo_privilege_x*>(handle)->category;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_get_privilege_name(pkgmgrinfo_pkginfo_privilege_h handle,
                                      char** name) {
  if (handle == nullptr || name == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int ret = PMINFO_R_OK;
  pkgmgrinfo_privilege_x* privilege_handle =
      reinterpret_cast<pkgmgrinfo_privilege_x*>(handle);
  switch (privilege_handle->category) {
    case PMINFO_PRIVILEGE_NORMAL:
      *name = const_cast<char*>(
          reinterpret_cast<const pc::Privilege*>(privilege_handle->priv)
              ->Value());
      break;
    case PMINFO_PRIVILEGE_APPDEFINES:
      *name =
          const_cast<char*>(reinterpret_cast<const pc::AppdefinedPrivilege*>(
                                privilege_handle->priv)
                                ->Value());
      break;
    default:
      LOGE("Invalid privilege category : %d", privilege_handle->category);
      ret = PMINFO_R_ERROR;
      break;
  }

  return ret;
}

API int pkgmgrinfo_get_privilege_type(pkgmgrinfo_pkginfo_privilege_h handle,
                                      char** type) {
  if (handle == nullptr || type == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int ret = PMINFO_R_OK;
  pkgmgrinfo_privilege_x* privilege_handle =
      reinterpret_cast<pkgmgrinfo_privilege_x*>(handle);
  switch (privilege_handle->category) {
    case PMINFO_PRIVILEGE_NORMAL:
      *type =
          reinterpret_cast<const privilege_x*>(privilege_handle->priv)->type;
      break;
    case PMINFO_PRIVILEGE_APPDEFINES:
      *type = reinterpret_cast<const appdefined_privilege_x*>(
                  privilege_handle->priv)
                  ->type;
      break;
    default:
      LOGE("Invalid privilege category : %d", privilege_handle->category);
      ret = PMINFO_R_ERROR;
      break;
  }

  return ret;
}

API int pkgmgrinfo_pkginfo_foreach_plugin(pkgmgrinfo_pkginfo_h handle,
                                          pkgmgrinfo_plugin_list_cb plugin_func,
                                          void* user_data) {
  if (handle == nullptr || plugin_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto plugin : info->pkg_info->GetPlugin()) {
    if (plugin_func(plugin.Pkgid(), plugin.Appid(), plugin.PluginType(),
                    plugin.PluginName(), user_data) < 0)
      return PMINFO_R_OK;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_appdefined_privilege(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_appdefined_privilege_list_cb privilege_func,
    void* user_data) {
  if (handle == nullptr || privilege_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto priv : info->pkg_info->GetAppdefinedPrivileges()) {
    if (privilege_func(priv.Value(), priv.License(), user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_dependency(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_dependency_list_cb dependency_cb,
    void* user_data) {
  if (handle == nullptr || dependency_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto dep : info->pkg_info->GetDependencies()) {
    if (dependency_cb(info->pkg_info->GetPackage(), dep.DependsOn(), dep.Type(),
                      dep.RequiredVersion(), user_data) < 0)
      break;
  }

  return PMINFO_R_OK;
}

static void FreeDependsOn(gpointer data) {
  dependency_x* dep = reinterpret_cast<dependency_x*>(data);
  pkgmgrinfo_basic_free_dependency(dep);
}

/* This API is not exported at the header file */
extern "C" API int pkgmgrinfo_pkginfo_foreach_depends_on_by_pkgid(
    const char* pkgid,
    pkgmgrinfo_pkg_dependency_list_cb dependency_cb,
    void* user_data,
    uid_t uid) {
  if (pkgid == nullptr || dependency_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  GList* pkg_list = nullptr;
  int ret = _pkginfo_get_depends_on(uid, pkgid, &pkg_list);
  if (ret != PMINFO_R_OK)
    return PMINFO_R_ERROR;

  for (GList* l = pkg_list; l != nullptr; l = g_list_next(l)) {
    dependency_x* dep = reinterpret_cast<dependency_x*>(l->data);
    ret = dependency_cb(dep->pkgid, dep->depends_on, dep->type,
                        dep->required_version, user_data);
    if (ret < 0)
      break;
  }

  g_list_free_full(pkg_list, FreeDependsOn);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_depends_on(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_dependency_list_cb dependency_cb,
    void* user_data) {
  if (handle == nullptr || dependency_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  return pkgmgrinfo_pkginfo_foreach_depends_on_by_pkgid(
      info->pkg_info->GetPackage(), dependency_cb, user_data, info->uid);
}

API int pkgmgrinfo_pkginfo_foreach_res_allowed_package(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_res_allowed_package_list_cb res_allowed_package_cb,
    void* user_data) {
  if (handle == nullptr || res_allowed_package_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  for (auto res_allowed_package : info->pkg_info->GetResAllowedPackages()) {
    auto required_privilege = res_allowed_package.GetRequiredPrivileges();
    if (res_allowed_package_cb(res_allowed_package.AllowedPackage(),
                               &required_privilege, user_data) < 0)
      return PMINFO_R_OK;
  }

  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_foreach_required_privilege(
    required_privilege_h handle,
    pkgmgrinfo_pkg_privilege_list_cb privilege_func,
    void* user_data) {
  auto* privs = reinterpret_cast<pc::Iterable<const char*>*>(handle);
  if (privilege_func == nullptr || privs == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  for (auto priv : *privs)
    if (privilege_func((char*)priv, user_data) < 0)
      return PMINFO_R_OK;

  return PMINFO_R_OK;
}

static int ComparePackageVersion(const char* version,
                                 int* major,
                                 int* minor,
                                 int* macro,
                                 int* nano) {
  if (version == nullptr || major == nullptr || minor == nullptr ||
      macro == nullptr || nano == nullptr) {
    return PMINFO_R_EINVAL;
  }

  char* version_temp = strdup(version);
  if (version_temp == nullptr) {
    LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  char* save_str = nullptr;
  char* major_str = strtok_r(version_temp, ".", &save_str);
  if (major_str == nullptr) {
    _LOGE("major version is nullptr");
    free(version_temp);
    return PMINFO_R_ERROR;
  }

  char* minor_str = strtok_r(nullptr, ".", &save_str);
  if (minor_str == nullptr) {
    _LOGE("minor version is nullptr");
    free(version_temp);
    return PMINFO_R_ERROR;
  }

  *major = atoi(major_str);
  *minor = atoi(minor_str);
  *macro = 0;
  *nano = 0;
  char* macro_str = strtok_r(nullptr, ".", &save_str);
  if (macro_str == nullptr) {
    _LOGD("macro version is nullptr");
  } else {
    *macro = atoi(macro_str);
    char* nano_str = strtok_r(nullptr, ".", &save_str);
    if (nano_str) {
      *nano = atoi(nano_str);
      _LOGD("nano version exists");
    }
  }
  _LOGD("version=[%s] -> major=[%d], minor=[%d], macro=[%d], nano=[%d]",
        version, *major, *minor, *macro, *nano);
  free(version_temp);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_compare_package_version(
    const char* current_version,
    const char* target_version,
    pkgmgrinfo_version_compare_type* res) {
  if (current_version == nullptr || target_version == nullptr ||
      res == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int current_version_major = 0;
  int current_version_minor = 0;
  int current_version_macro = 0;
  int current_version_nano = 0;
  int target_version_major = 0;
  int target_version_minor = 0;
  int target_version_macro = 0;
  int target_version_nano = 0;
  int ret = ComparePackageVersion(
      target_version, &target_version_major, &target_version_minor,
      &target_version_macro, &target_version_nano);
  if (ret < 0) {
    _LOGE("Failed to compare target version(%d)", ret);
    return PMINFO_R_ERROR;
  }

  ret = ComparePackageVersion(
      current_version, &current_version_major, &current_version_minor,
      &current_version_macro, &current_version_nano);
  if (ret < 0) {
    _LOGE("Failed to compare current version(%d)", ret);
    return PMINFO_R_ERROR;
  }

  _LOGD("new[%d.%d.%d.%d] old[%d.%d.%d.%d]", target_version_major,
        target_version_minor, target_version_macro, target_version_nano,
        current_version_major, current_version_minor, current_version_macro,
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

API int pkgmgrinfo_pkginfo_foreach_metadata(
    pkgmgrinfo_pkginfo_h handle,
    pkgmgrinfo_pkg_metadata_list_cb metadata_func,
    void* user_data) {
  if (handle == nullptr || metadata_func == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr)
    return PMINFO_R_ERROR;

  int ret = -1;
  for (auto metadata : info->pkg_info->GetMetadata()) {
    if (metadata.Key()) {
      ret = metadata_func(metadata.Key(),
                          metadata.Value() ? metadata.Value() : "", user_data);
      if (ret < 0)
        break;
    }
  }
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_metadata_filter_create(
    pkgmgrinfo_pkginfo_metadata_filter_h* handle) {
  return pkgmgrinfo_pkginfo_filter_create(handle);
}

API int pkgmgrinfo_pkginfo_metadata_filter_destroy(
    pkgmgrinfo_pkginfo_metadata_filter_h handle) {
  return pkgmgrinfo_pkginfo_filter_destroy(handle);
}

API int pkgmgrinfo_pkginfo_metadata_filter_add(
    pkgmgrinfo_pkginfo_metadata_filter_h handle,
    const char* key,
    const char* value) {
  /* value can be nullptr.
   * In that case all pkgs with specified key should be displayed
   */
  if (handle == nullptr || key == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  pkgmgrinfo_metadata_node_x* node =
      reinterpret_cast<pkgmgrinfo_metadata_node_x*>(
          calloc(1, sizeof(pkgmgrinfo_metadata_node_x)));
  if (node == nullptr) {
    LOGE("Out of memory");
    return PMINFO_R_ERROR;
  }

  node->key = strdup(key);
  if (value && strlen(value))
    node->value = strdup(value);

  filter->list_pkg_metadata = g_slist_append(filter->list_pkg_metadata,
                                             reinterpret_cast<gpointer>(node));
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_usr_metadata_filter_foreach(
    pkgmgrinfo_pkginfo_metadata_filter_h handle,
    pkgmgrinfo_pkg_list_cb pkg_cb,
    void* user_data,
    uid_t uid) {
  if (handle == nullptr || pkg_cb == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgrinfo_filter_x* filter = reinterpret_cast<pkgmgrinfo_filter_x*>(handle);
  if (pkgmgrinfo_pkginfo_filter_add_bool(
          filter, PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false))
    return PMINFO_R_ERROR;

  return PkgInfoGetFilteredForeachPkgInfo(
      uid, filter, PMINFO_PKGINFO_GET_ALL, pkg_cb, user_data);
}

API int pkgmgrinfo_pkginfo_metadata_filter_foreach(
    pkgmgrinfo_pkginfo_metadata_filter_h handle,
    pkgmgrinfo_pkg_list_cb pkg_cb,
    void* user_data) {
  return pkgmgrinfo_pkginfo_usr_metadata_filter_foreach(handle, pkg_cb,
                                                        user_data, _getuid());
}

API int pkgmgrinfo_pkginfo_get_metadata_value(pkgmgrinfo_pkginfo_h handle,
                                              const char* metadata_key,
                                              char** metadata_value) {
  if (handle == nullptr || metadata_key == nullptr ||
      metadata_value == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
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

API int pkgmgrinfo_pkginfo_to_parcel(pkgmgrinfo_pkginfo_h handle,
                                     parcel_h* parcel) {
  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info == nullptr || info->pkg_info == nullptr || parcel == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_ERROR;
  }

  // ad-hoc, to handle architecture issue (32 vs 64, BE vs LE)
  // we should send all integers in parcel API (not burst)
  constexpr uint32_t metadata_size = 4;
  uint32_t metadata[metadata_size];
  metadata[0] = sizeof(void*);
  metadata[1] = sizeof(package_x);
  metadata[2] = info->uid;
  metadata[3] = info->pkg_info->GetDataSize();

  parcel_h result;
  if (parcel_create(&result) != PARCEL_ERROR_NONE) {
    _LOGE("parcel_create fail");
    return PMINFO_R_ERROR;
  }

  int ret;
  for (uint32_t i = 0; i < metadata_size; i++) {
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
  void** pkgx = reinterpret_cast<void**>(
      const_cast<uint8_t*>(info->pkg_info->GetData() + pure_data_size));

  for (int i = 0; i < n_item; i++) {
    ret = parcel_write_int32(result, GPOINTER_TO_INT(pkgx[i]));
    if (ret != PARCEL_ERROR_NONE) {
      _LOGE("Failed to write pkginfo data");
      parcel_destroy(result);
      return PMINFO_R_ERROR;
    }
  }

  *parcel = result;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_from_parcel(parcel_h parcel,
                                       pkgmgrinfo_pkginfo_h* handle) {
  if (parcel == nullptr || handle == nullptr) {
    _LOGE("Invalid parameter");
    return PMINFO_R_ERROR;
  }

  pkgmgr_pkginfo_x* result;
  constexpr uint32_t metadata_size = 4;
  uint32_t metadata[metadata_size];
  int ret;
  for (uint32_t i = 0; i < metadata_size; i++) {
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

  uint8_t* data =
      reinterpret_cast<uint8_t*>(calloc(data_size, sizeof(uint8_t)));
  if (data == nullptr) {
    _LOGE("Out of memory");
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
  void** pkgx = reinterpret_cast<void**>(data + pure_data_size);
  for (int i = 0; i < pkgx_item_num; i++) {
    int32_t value = 0;
    ret = parcel_read_int32(parcel, &value);
    if (ret != PARCEL_ERROR_NONE) {
      _LOGE("Failed to read pkginfo data");
      free(data);
      return PMINFO_R_ERROR;
    }

    if constexpr (sizeof(void*) == 4) {
      pkgx[i] = reinterpret_cast<void*>(value);
    } else {
      int64_t tmp = static_cast<int64_t>(value);
      pkgx[i] = reinterpret_cast<void*>(tmp);
    }
  }

  result =
      reinterpret_cast<pkgmgr_pkginfo_x*>(calloc(1, sizeof(pkgmgr_pkginfo_x)));
  if (result == nullptr) {
    _LOGE("Out of memory");
    free(data);
    return PMINFO_R_ERROR;
  }

  result->pkg_info = new (std::nothrow) pc::PkgInfoHandle(data, data_size);
  if (result->pkg_info == nullptr) {
    _LOGE("Out of memory");
    free(data);
    CleanUpPkgInfo(result);
    return PMINFO_R_ERROR;
  }

  result->uid = metadata[2];
  result->locale = strdup(result->pkg_info->GetLocale());
  if (result->locale == nullptr) {
    _LOGE("Out of memory");
    CleanUpPkgInfo(result);
    return PMINFO_R_ERROR;
  }

  *handle = result;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_is_light_user_supported(pkgmgrinfo_pkginfo_h handle,
                                                   bool* supported) {
  if (handle == nullptr || supported == nullptr) {
    LOGE("Invalid parameter");
    return PMINFO_R_EINVAL;
  }

  pkgmgr_pkginfo_x* info = reinterpret_cast<pkgmgr_pkginfo_x*>(handle);
  if (info->pkg_info == nullptr ||
      info->pkg_info->GetLightUserSwitchMode() == nullptr)
    return PMINFO_R_ERROR;

  *supported = strcasecmp(info->pkg_info->GetLightUserSwitchMode(), "default")
                   ? true
                   : false;
  return PMINFO_R_OK;
}
