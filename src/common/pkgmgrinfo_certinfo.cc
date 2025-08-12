#include <glib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "manager/pkginfo_manager.h"
#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

API int pkgmgrinfo_pkginfo_create_certinfo(pkgmgrinfo_certinfo_h* handle) {
  retvm_if(handle == nullptr, PMINFO_R_EINVAL,
           "Argument supplied to hold return value is nullptr\n");

  auto certinfo = reinterpret_cast<pkgmgr_certinfo_x*>(
      calloc(1, sizeof(pkgmgr_certinfo_x)));
  *handle = nullptr;
  retvm_if(certinfo == nullptr, PMINFO_R_ERROR, "Malloc Failed\n");
  *handle = (void*)certinfo;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_compare_usr_pkg_cert_info(
    const char* lhs_package_id,
    const char* rhs_package_id,
    uid_t uid,
    pkgmgrinfo_cert_compare_result_type_e* compare_result) {
  if (lhs_package_id == nullptr || rhs_package_id == nullptr ||
      compare_result == nullptr) {
    _LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  return _certinfo_compare_pkg_certinfo(lhs_package_id, rhs_package_id,
                                        compare_result);
}

API int pkgmgrinfo_pkginfo_compare_pkg_cert_info(
    const char* lhs_package_id,
    const char* rhs_package_id,
    pkgmgrinfo_cert_compare_result_type_e* compare_result) {
  return pkgmgrinfo_pkginfo_compare_usr_pkg_cert_info(
      lhs_package_id, rhs_package_id, _getuid(), compare_result);
}

API int pkgmgrinfo_pkginfo_compare_usr_app_cert_info(
    const char* lhs_app_id,
    const char* rhs_app_id,
    uid_t uid,
    pkgmgrinfo_cert_compare_result_type_e* compare_result) {
  if (lhs_app_id == nullptr || rhs_app_id == nullptr ||
      compare_result == nullptr) {
    _LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  return _certinfo_compare_app_certinfo(uid, lhs_app_id, rhs_app_id,
                                        compare_result);
}

API int pkgmgrinfo_pkginfo_compare_app_cert_info(
    const char* lhs_app_id,
    const char* rhs_app_id,
    pkgmgrinfo_cert_compare_result_type_e* compare_result) {
  return pkgmgrinfo_pkginfo_compare_usr_app_cert_info(
      lhs_app_id, rhs_app_id, _getuid(), compare_result);
}

API int pkgmgrinfo_pkginfo_load_certinfo(const char* pkgid,
                                         pkgmgrinfo_certinfo_h handle,
                                         uid_t uid) {
  if (pkgid == nullptr || handle == nullptr) {
    _LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  int ret = _pkginfo_get_certinfo(
      pkgid, reinterpret_cast<pkgmgr_certinfo_x*>(handle), uid);
  if (ret != PMINFO_R_OK)
    _LOGE("failed to get certinfo of %s ", pkgid);

  return ret;
}

API int pkgmgrinfo_pkginfo_get_cert_value(pkgmgrinfo_certinfo_h handle,
                                          pkgmgrinfo_cert_type cert_type,
                                          const char** cert_value) {
  retvm_if(handle == nullptr, PMINFO_R_EINVAL,
           "Argument supplied is nullptr\n");
  retvm_if(cert_value == nullptr, PMINFO_R_EINVAL,
           "Argument supplied is nullptr\n");
  retvm_if(cert_type < PMINFO_AUTHOR_ROOT_CERT, PMINFO_R_EINVAL,
           "Invalid certificate type\n");
  retvm_if(cert_type > PMINFO_DISTRIBUTOR2_SIGNER_CERT, PMINFO_R_EINVAL,
           "Invalid certificate type\n");

  auto certinfo = reinterpret_cast<pkgmgr_certinfo_x*>(handle);
  if ((certinfo->cert_info)[cert_type])
    *cert_value = (certinfo->cert_info)[cert_type];
  else
    *cert_value = nullptr;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_pkginfo_destroy_certinfo(pkgmgrinfo_certinfo_h handle) {
  retvm_if(handle == nullptr, PMINFO_R_EINVAL,
           "Argument supplied is nullptr\n");

  auto certinfo = reinterpret_cast<pkgmgr_certinfo_x*>(handle);
  if (certinfo->pkgid) {
    free(certinfo->pkgid);
    certinfo->pkgid = nullptr;
  }
  for (int i = 0; i < MAX_CERT_TYPE; i++) {
    if ((certinfo->cert_info)[i]) {
      free((certinfo->cert_info)[i]);
      (certinfo->cert_info)[i] = nullptr;
    }
  }
  free(certinfo);
  certinfo = nullptr;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_create_certinfo_set_handle(
    pkgmgrinfo_instcertinfo_h* handle) {
  retvm_if(handle == nullptr, PMINFO_R_EINVAL,
           "Argument supplied to hold return value is nullptr\n");
  pkgmgr_certinfo_x* certinfo = nullptr;
  *handle = nullptr;
  certinfo = reinterpret_cast<pkgmgr_certinfo_x*>(
      calloc(1, sizeof(pkgmgr_certinfo_x)));
  retvm_if(certinfo == nullptr, PMINFO_R_ERROR, "Malloc Failed\n");
  *handle = reinterpret_cast<pkgmgrinfo_instcertinfo_h>(certinfo);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_set_cert_value(pkgmgrinfo_instcertinfo_h handle,
                                  pkgmgrinfo_instcert_type cert_type,
                                  char* cert_value) {
  retvm_if(handle == nullptr, PMINFO_R_EINVAL,
           "Argument supplied is nullptr\n");
  retvm_if(cert_value == nullptr, PMINFO_R_EINVAL,
           "Argument supplied is nullptr\n");
  retvm_if(cert_type < PMINFO_SET_AUTHOR_ROOT_CERT, PMINFO_R_EINVAL,
           "Invalid certificate type\n");
  retvm_if(cert_type > PMINFO_SET_DISTRIBUTOR2_SIGNER_CERT, PMINFO_R_EINVAL,
           "Invalid certificate type\n");

  auto certinfo = reinterpret_cast<pkgmgr_certinfo_x*>(handle);
  if (certinfo->cert_info[cert_type])
    free(certinfo->cert_info[cert_type]);
  (certinfo->cert_info)[cert_type] = strdup(cert_value);
  return PMINFO_R_OK;
}

API int pkgmgrinfo_save_certinfo(const char* pkgid,
                                 pkgmgrinfo_instcertinfo_h handle,
                                 uid_t uid) {
  if (pkgid == nullptr || handle == nullptr) {
    _LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }
  auto certinfo = reinterpret_cast<pkgmgr_certinfo_x*>(handle);
  if (certinfo->pkgid == nullptr) {
    certinfo->pkgid = strdup(pkgid);
    if (certinfo->pkgid == nullptr) {
      _LOGE("Out of memory");
      return PMINFO_R_ERROR;
    }
  }
  return _pkginfo_insert_certinfo(pkgid, certinfo, uid);
}

API int pkgmgrinfo_destroy_certinfo_set_handle(
    pkgmgrinfo_instcertinfo_h handle) {
  retvm_if(handle == nullptr, PMINFO_R_EINVAL,
           "Argument supplied is nullptr\n");
  auto certinfo = reinterpret_cast<pkgmgr_certinfo_x*>(handle);
  if (certinfo->pkgid) {
    free(certinfo->pkgid);
    certinfo->pkgid = nullptr;
  }
  for (int i = 0; i < MAX_CERT_TYPE; i++) {
    if ((certinfo->cert_info)[i]) {
      free((certinfo->cert_info)[i]);
      (certinfo->cert_info)[i] = nullptr;
    }
  }
  free(certinfo);
  certinfo = nullptr;
  return PMINFO_R_OK;
}

API int pkgmgrinfo_delete_usr_certinfo(const char* pkgid, uid_t uid) {
  if (pkgid == nullptr) {
    _LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  return _pkginfo_delete_certinfo(pkgid);
}

API int pkgmgrinfo_delete_certinfo(const char* pkgid) {
  return pkgmgrinfo_delete_usr_certinfo(pkgid, _getuid());
}
