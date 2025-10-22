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
#include <unistd.h>

#include "pkgmgr-info.h"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_private.h"

namespace {

int GetCertInfo(const tizen_base::Database& db, int cert_id[],
                char* cert_info[]) {
  auto q = tizen_base::Database::Sql(
      "SELECT cert_info "
      "FROM package_cert_index_info WHERE cert_id=?");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  for (int i = 0; i < MAX_CERT_TYPE; i++) {
    q.Reset().Bind(cert_id[i]);
    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
      return PMINFO_R_ERROR;
    }

    auto rec = r.GetFirstRecord();
    if (!rec) continue;
    std::string str = static_cast<std::string>(rec->Get(0));
    cert_info[i] = strdup(str.c_str());
  }

  return PMINFO_R_OK;
}

int GetCertId(const tizen_base::Database& db, std::string_view pkgid,
              int (&cert_id)[MAX_CERT_TYPE]) {
  auto q = std::move(tizen_base::Database::Sql(
                         "SELECT author_root_cert, author_im_cert, "
                         "author_signer_cert, dist_root_cert, "
                         "dist_im_cert, dist_signer_cert, dist2_root_cert, "
                         "dist2_im_cert, dist2_signer_cert "
                         "FROM package_cert_info WHERE package=?")
                         .Bind(std::string(pkgid)));

  auto r = db.Exec(q);
  if (!r) {
    _LOGE("Exec failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  auto rec = r.GetFirstRecord();
  if (!rec) return PMINFO_R_ERROR;

  for (int i = 0; i < MAX_CERT_TYPE; i++) {
    std::optional<int> id = rec->Get(i);
    if (!id)
      cert_id[i] = 0;
    else
      cert_id[i] = *id;
  }

  return PMINFO_R_OK;
}

int GetCert(const tizen_base::Database& db, std::string_view pkgid,
            pkgmgr_certinfo_x* info) {
  int ret;

  ret = GetCertId(db, pkgid, info->cert_id);
  if (ret != PMINFO_R_OK) return ret;

  ret = GetCertInfo(db, info->cert_id, info->cert_info);
  if (ret != PMINFO_R_OK) return ret;

  return PMINFO_R_OK;
}

int SaveCertIndex(const tizen_base::Database& db, char* cert_info[]) {
  auto q = tizen_base::Database::Sql(
      "INSERT OR REPLACE INTO package_cert_index_info "
      "(cert_info, cert_id, cert_ref_count) "
      "VALUES ( "
      " ?, "
      " (SELECT cert_id FROM package_cert_index_info "
      "  WHERE cert_info=?), "
      " COALESCE( "
      "  ((SELECT cert_ref_count FROM package_cert_index_info "
      "    WHERE cert_info=?) + 1), 1))");
  auto r = db.Prepare(q);
  if (!r) {
    _LOGE("db.Prepare() failed: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  for (int i = 0; i < MAX_CERT_TYPE; i++) {
    if (cert_info[i] == nullptr) continue;
    q.Reset().Bind(cert_info[i]).Bind(cert_info[i]).Bind(cert_info[i]);
    if (!db.Exec(q, r)) {
      _LOGE("db.Exec() failed: %s", static_cast<const char*>(r));
      return PMINFO_R_ERROR;
    }
  }

  return PMINFO_R_OK;
}

int SaveCertInfo(const tizen_base::Database& db, std::string_view pkgid,
                 char* cert_info[]) {
  auto q_insert =
      std::move(tizen_base::Database::Sql(
                    "INSERT OR REPLACE INTO package_cert_info (package,"
                    " author_root_cert, author_im_cert, author_signer_cert,"
                    " dist_root_cert, dist_im_cert, dist_signer_cert,"
                    " dist2_root_cert, dist2_im_cert, dist2_signer_cert) "
                    "VALUES(?,"
                    " (SELECT cert_id FROM package_cert_index_info"
                    "	WHERE cert_info=?),"
                    " (SELECT cert_id FROM package_cert_index_info"
                    "	WHERE cert_info=?),"
                    " (SELECT cert_id FROM package_cert_index_info"
                    "	WHERE cert_info=?),"
                    " (SELECT cert_id FROM package_cert_index_info"
                    "	WHERE cert_info=?),"
                    " (SELECT cert_id FROM package_cert_index_info"
                    "	WHERE cert_info=?),"
                    " (SELECT cert_id FROM package_cert_index_info"
                    "	WHERE cert_info=?),"
                    " (SELECT cert_id FROM package_cert_index_info"
                    "	WHERE cert_info=?),"
                    " (SELECT cert_id FROM package_cert_index_info"
                    "	WHERE cert_info=?),"
                    " (SELECT cert_id FROM package_cert_index_info"
                    "	WHERE cert_info=?))")
                    .Bind(std::string(pkgid)));

  for (int i = 0; i < MAX_CERT_TYPE; i++) q_insert.Bind(cert_info[i]);

  auto r = db.Exec(q_insert);
  if (static_cast<int>(r) != SQLITE_DONE) {
    _LOGE("error: %s", static_cast<const char*>(r));
    return PMINFO_R_ERROR;
  }

  return PMINFO_R_OK;
}

}  // namespace

namespace pkgmgr_server::internal {

int CertInfoGet(const tizen_base::Database& db, std::string_view pkgid,
                uid_t uid, pkgmgrinfo_certinfo_h certinfo) {
  pkgmgr_certinfo_x* info = static_cast<pkgmgr_certinfo_x*>(certinfo);

  if (pkgid.empty() || certinfo == nullptr) return PMINFO_R_EINVAL;

  int ret;
  try {
    ret = GetCert(db, pkgid, info);
    if (ret != PMINFO_R_OK)
      _LOGE("failed to get certinfo of %s ", pkgid.data());
  } catch (const tizen_base::DbException& e) {
    _LOGE("Exception: %s", e.msg());
    return PMINFO_R_ERROR;
  }

  return ret;
}

int CertInfoSet(const tizen_base::Database& db, std::string_view pkgid,
                pkgmgrinfo_instcertinfo_h handle, uid_t uid) {
  pkgmgr_certinfo_x* info = static_cast<pkgmgr_certinfo_x*>(handle);

  if (pkgid.empty() || handle == nullptr) {
    _LOGE("invalid parameter");
    return PMINFO_R_EINVAL;
  }

  try {
    auto guard = db.CreateTransactionGuard();

    if (SaveCertIndex(db, info->cert_info)) {
      _LOGE("failed to save cert index info, rollback now");
      return PMINFO_R_ERROR;
    }

    if (SaveCertInfo(db, pkgid, info->cert_info)) {
      _LOGE("failed to save cert info, rollback now");
      return PMINFO_R_ERROR;
    }

    guard.Commit();
  } catch (const tizen_base::DbException& e) {
    _LOGE("Exception: %s", e.msg());
    return PMINFO_R_ERROR;
  }

  return PMINFO_R_OK;
}

}  // namespace pkgmgr_server::internal
