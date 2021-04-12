/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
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

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/smack.h>
#include <linux/limits.h>
#include <libgen.h>
#include <sys/stat.h>

#include <sqlite3.h>
#include <glib.h>

#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgrinfo_internal.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgr-info.h"

static int _pkginfo_get_cert(sqlite3 *db, int cert_id[], char *cert_info[])
{
	static const char query[] =
			"SELECT cert_info "
			"FROM package_cert_index_info WHERE cert_id=?";
	int ret;
	sqlite3_stmt *stmt;
	int i;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	for (i = 0; i < MAX_CERT_TYPE; i++) {
		ret = sqlite3_bind_int(stmt, 1, cert_id[i]);
		if (ret != SQLITE_OK) {
			sqlite3_finalize(stmt);
			_LOGE("bind failed: %s", sqlite3_errmsg(db));
			return PMINFO_R_ERROR;
		}

		ret = sqlite3_step(stmt);
		if (ret == SQLITE_DONE) {
			sqlite3_reset(stmt);
			sqlite3_clear_bindings(stmt);
			continue;
		} else if (ret != SQLITE_ROW) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}

		_save_column_str(stmt, 0, &cert_info[i]);
		sqlite3_reset(stmt);
		sqlite3_clear_bindings(stmt);
	}

	sqlite3_finalize(stmt);

	return PMINFO_R_OK;
}

static int _pkginfo_get_certid(sqlite3 *db, const char *pkgid, int cert_id[])
{
	static const char query[] =
			"SELECT author_root_cert, author_im_cert, "
			"author_signer_cert, dist_root_cert, "
			"dist_im_cert, dist_signer_cert, dist2_root_cert, "
			"dist2_im_cert, dist2_signer_cert "
			"FROM package_cert_info WHERE package=?";
	int ret;
	sqlite3_stmt *stmt;
	int idx;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare failed: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	ret = sqlite3_bind_text(stmt, 1, pkgid, -1, SQLITE_STATIC);
	if (ret != SQLITE_OK) {
		_LOGE("bind failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return PMINFO_R_ERROR;
	}

	ret = sqlite3_step(stmt);
	if (ret == SQLITE_DONE) {
		sqlite3_finalize(stmt);
		return PMINFO_R_ENOENT;
	} else if (ret != SQLITE_ROW) {
		_LOGE("step failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return PMINFO_R_ERROR;
	}

	idx = 0;
	_save_column_int(stmt, idx++, &cert_id[PMINFO_AUTHOR_ROOT_CERT]);
	_save_column_int(stmt, idx++,
			&cert_id[PMINFO_AUTHOR_INTERMEDIATE_CERT]);
	_save_column_int(stmt, idx++, &cert_id[PMINFO_AUTHOR_SIGNER_CERT]);
	_save_column_int(stmt, idx++, &cert_id[PMINFO_DISTRIBUTOR_ROOT_CERT]);
	_save_column_int(stmt, idx++,
			&cert_id[PMINFO_DISTRIBUTOR_INTERMEDIATE_CERT]);
	_save_column_int(stmt, idx++, &cert_id[PMINFO_DISTRIBUTOR_SIGNER_CERT]);
	_save_column_int(stmt, idx++, &cert_id[PMINFO_DISTRIBUTOR2_ROOT_CERT]);
	_save_column_int(stmt, idx++,
			&cert_id[PMINFO_DISTRIBUTOR2_INTERMEDIATE_CERT]);
	_save_column_int(stmt, idx++,
			&cert_id[PMINFO_DISTRIBUTOR2_SIGNER_CERT]);

	sqlite3_finalize(stmt);

	return PMINFO_R_OK;
}

static int _pkginfo_get_certinfo(sqlite3 *db,
		const char *pkgid, pkgmgr_certinfo_x *info)
{
	int ret;

	ret = _pkginfo_get_certid(db, pkgid, info->cert_id);
	if (ret != PMINFO_R_OK) {
		sqlite3_close_v2(db);
		return ret;
	}

	ret = _pkginfo_get_cert(db, info->cert_id, info->cert_info);
	if (ret != PMINFO_R_OK) {
		sqlite3_close_v2(db);
		return ret;
	}

	return PMINFO_R_OK;
}

API int certinfo_internal_get(sqlite3 *db, const char *pkgid, uid_t uid,
		pkgmgrinfo_certinfo_h certinfo)
{
	int ret;
	pkgmgr_certinfo_x *info = (pkgmgr_certinfo_x *)certinfo;

	if (db == NULL || pkgid == NULL || certinfo == NULL)
		return PMINFO_R_EINVAL;
	ret = _pkginfo_get_certinfo(db, pkgid, info);
	if (ret != PMINFO_R_OK)
		_LOGE("failed to get certinfo of %s ", pkgid);

	return ret;
}

static int _pkginfo_save_cert_index_info(sqlite3 *db, char *cert_info[])
{
	static const char query[] =
			"INSERT OR REPLACE INTO package_cert_index_info "
			"(cert_info, cert_id, cert_ref_count) "
			"VALUES ( "
			" ?, "
			" (SELECT cert_id FROM package_cert_index_info "
			"  WHERE cert_info=?), "
			" COALESCE( "
			"  ((SELECT cert_ref_count FROM package_cert_index_info "
			"    WHERE cert_info=?) + 1), 1))";
	int ret;
	sqlite3_stmt *stmt;
	int i;
	int idx;

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare error: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	for (i = 0; i < MAX_CERT_TYPE; i++) {
		if (cert_info[i] == NULL)
			continue;
		idx = 1;
		ret = sqlite3_bind_text(stmt, idx++,
				cert_info[i], -1, SQLITE_STATIC);
		if (ret != SQLITE_OK) {
			_LOGE("bind failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}
		ret = sqlite3_bind_text(stmt, idx++,
				cert_info[i], -1, SQLITE_STATIC);
		if (ret != SQLITE_OK) {
			_LOGE("bind failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}
		ret = sqlite3_bind_text(stmt, idx++,
				cert_info[i], -1, SQLITE_STATIC);
		if (ret != SQLITE_OK) {
			_LOGE("bind failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}

		ret = sqlite3_step(stmt);
		if (ret != SQLITE_DONE) {
			_LOGE("step failed: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}

		sqlite3_reset(stmt);
		sqlite3_clear_bindings(stmt);
	}

	sqlite3_finalize(stmt);

	return PMINFO_R_OK;
}

static int _pkginfo_save_cert_info(sqlite3 *db,
		const char *pkgid, char *cert_info[])
{
	static const char query_insert[] =
			"INSERT INTO package_cert_info (package, package_count,"
			" author_root_cert, author_im_cert, author_signer_cert,"
			" dist_root_cert, dist_im_cert, dist_signer_cert,"
			" dist2_root_cert, dist2_im_cert, dist2_signer_cert) "
			"VALUES(?, 1,"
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
			"	WHERE cert_info=?))";
	static const char query_update[] =
			"UPDATE package_cert_info "
			"SET package_count = package_count + 1 "
			"WHERE package=?";
	int ret;
	sqlite3_stmt *stmt;
	int i;
	int idx;

	ret = sqlite3_prepare_v2(db, query_insert,
			strlen(query_insert), &stmt, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("prepare error: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	idx = 1;
	ret = sqlite3_bind_text(stmt, idx++, pkgid, -1, SQLITE_STATIC);
	if (ret != SQLITE_OK) {
		_LOGE("bind failed: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return PMINFO_R_ERROR;
	}

	for (i = 0; i < MAX_CERT_TYPE; i++) {
		if (sqlite3_bind_text(stmt, idx++,
				cert_info[i], -1, SQLITE_STATIC)) {
			_LOGE("bind error: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}
	}

	ret = sqlite3_step(stmt);
	sqlite3_finalize(stmt);
	if (ret == SQLITE_CONSTRAINT) {
		ret = sqlite3_prepare_v2(db, query_update,
				strlen(query_update), &stmt, NULL);
		if (ret != SQLITE_OK) {
			_LOGE("prepare error: %s", sqlite3_errmsg(db));
			return PMINFO_R_ERROR;
		}

		if (sqlite3_bind_text(stmt, 1, pkgid, -1, SQLITE_STATIC)) {
			_LOGE("bind error: %s", sqlite3_errmsg(db));
			sqlite3_finalize(stmt);
			return PMINFO_R_ERROR;
		}

		ret = sqlite3_step(stmt);
		sqlite3_finalize(stmt);
	}

	if (ret != SQLITE_DONE) {
		_LOGE("step error: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	return PMINFO_R_OK;
}

API int certinfo_internal_set(sqlite3 *db, const char *pkgid,
		pkgmgrinfo_instcertinfo_h handle, uid_t uid)
{
	int ret;
	pkgmgr_certinfo_x *info = (pkgmgr_certinfo_x *)handle;

	if (db == NULL || pkgid == NULL || handle == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = sqlite3_exec(db, "BEGIN DEFERRED", NULL, NULL, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("failed to begin transaction");
		return PMINFO_R_ERROR;
	}

	if (_pkginfo_save_cert_index_info(db, info->cert_info)) {
		_LOGE("failed to save cert index info, rollback now");
		ret = sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
		if (ret != SQLITE_OK)
			LOGE("Rollback is failed. error(%s)",
					sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	if (_pkginfo_save_cert_info(db, pkgid, info->cert_info)) {
		_LOGE("failed to save cert info, rollback now");
		ret = sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
		if (ret != SQLITE_OK)
			LOGE("Rollback is failed. error(%s)",
					sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	ret = sqlite3_exec(db, "COMMIT", NULL, NULL, NULL);
	if (ret != SQLITE_OK) {
		_LOGE("failed to commit transaction, rollback now");
		ret = sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
		if (ret != SQLITE_OK)
			LOGE("Rollback is failed. error(%s)",
					sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}


	return PMINFO_R_OK;
}

API int certinfo_internal_delete(sqlite3 *db, const char *pkgid)
{
	char *query = NULL;
	int ret;
	sqlite3_stmt *stmt;

	if (db == NULL || pkgid == NULL)
		return PMINFO_R_EINVAL;

	query = sqlite3_mprintf("UPDATE package_cert_info "
			"SET package_count = package_count - 1 "
			"WHERE package=%Q", pkgid);

	ret = sqlite3_prepare_v2(db, query, strlen(query), &stmt, NULL);
	sqlite3_free(query);
	if (ret != SQLITE_OK) {
		_LOGE("prepare error: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	ret = sqlite3_bind_text(stmt, 1, pkgid, -1, SQLITE_STATIC);
	if (ret != SQLITE_OK) {
		_LOGE("bind error: %s", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return PMINFO_R_ERROR;
	}

	ret = sqlite3_step(stmt);
	sqlite3_finalize(stmt);
	if (ret != SQLITE_DONE) {
		_LOGE("step error: %s", sqlite3_errmsg(db));
		return PMINFO_R_ERROR;
	}

	return PMINFO_R_OK;

}
