/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd.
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

#include "manager/pkginfo_manager.h"

#include <sys/types.h>

#include <string>

#include "sqlite3.h"
#include "glib.h"

#include "pkgmgrinfo_private.h"

#include "logging.hh"
#include "common/parcel/appinfo_parcelable.hh"
#include "common/parcel/filter_parcelable.hh"
#include "common/parcel/pkginfo_parcelable.hh"
#include "common/parcel/query_parcelable.hh"
#include "common/parcel/result_parcelable.hh"

#include "client/pkginfo_client.hh"

#include <parcel.hh>

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

#ifdef EXPORT_API
#undef EXPORT_API
#endif
#define EXPORT_API __attribute__((visibility("default")))

extern "C" EXPORT_API int _pkginfo_get_packages(uid_t uid,
	    pkgmgrinfo_filter_x *filter, int flag, GHashTable *packages) { 
	std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcelable(
			new pkgmgr_common::parcel::FilterParcelable(uid,
					static_cast<pkgmgrinfo_filter_x*>(filter), flag));

	pkgmgr_client::PkgInfoClient client(parcelable, uid, 
			pkgmgr_common::ReqType::GET_PKG_INFO);
	if (!client.SendRequest())
      return PMINFO_R_ERROR;

	std::shared_ptr<pkgmgr_common::parcel::PkgInfoParcelable> return_parcel(
			std::static_pointer_cast<pkgmgr_common::parcel::PkgInfoParcelable>(
					client.GetResultParcel()));

	tizen_base::Parcel parcel;
	parcel.ReadParcelable(return_parcel.get());

	auto result_list = return_parcel->GetPkgInfo();
	// TODO: check noentry error has returned if size of result_list is 0
	for (auto& pkginfo : result_list) {
		g_hash_table_insert(packages, (gpointer)pkginfo->package, (gpointer)pkginfo);
		// TODO: remove element from list. is this work?
		pkginfo = nullptr;	
	}

	return PMINFO_R_OK;
}

// TODO: Need to add target db uid to identify which database to be searched
extern "C" EXPORT_API int _appinfo_get_applications(uid_t db_uid, uid_t uid,
		pkgmgrinfo_filter_x *filter, int flag, GHashTable *packages) {
	std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcelable(
			new pkgmgr_common::parcel::FilterParcelable(uid,
					static_cast<pkgmgrinfo_filter_x*>(filter), flag));

	pkgmgr_client::PkgInfoClient client(parcelable, uid, pkgmgr_common::ReqType::GET_APP_INFO);
	if (!client.SendRequest())
      return PMINFO_R_ERROR;

	std::shared_ptr<pkgmgr_common::parcel::AppInfoParcelable> return_parcel(
			std::static_pointer_cast<pkgmgr_common::parcel::AppInfoParcelable>(
					client.GetResultParcel()));

	tizen_base::Parcel parcel;
	parcel.ReadParcelable(return_parcel.get());
	auto result_list = return_parcel->GetAppInfo();
	for (auto& appinfo : result_list) {
		g_hash_table_insert(packages, (gpointer)appinfo->appid, (gpointer)appinfo);
		// TODO: remove element from list. is this work?
		appinfo = nullptr;	
	}

	return PMINFO_R_OK;
}

extern "C" EXPORT_API char *_appinfo_get_localed_label(
		const char *appid, const char *locale, uid_t uid) {
	char *query = nullptr;
    query = sqlite3_mprintf(
			"SELECT COALESCE((SELECT app_label FROM package_app_localized_info "
			"WHERE app_id=%Q AND app_locale=%Q),"
			"(SELECT app_label FROM package_app_localized_info WHERE "
			"app_id=%Q AND app_locale='No Locale'))", appid, locale, appid);
	if (query == nullptr) {
		LOG(ERROR) << "Out of memory";
		return nullptr;
	}

	std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcelable(
			new pkgmgr_common::parcel::QueryParcelable(uid, std::string(query)));

	pkgmgr_client::PkgInfoClient client(parcelable, uid, 
			pkgmgr_common::ReqType::QUERY);
	if (!client.SendRequest())
		return nullptr;
	sqlite3_free(query);
	std::shared_ptr<pkgmgr_common::parcel::ResultParcelable> return_parcel(
				std::static_pointer_cast<pkgmgr_common::parcel::ResultParcelable>(
						client.GetResultParcel()));
	tizen_base::Parcel parcel;
	parcel.ReadParcelable(return_parcel.get());
	
	// result_list is vector of string vector
	char *label;
	auto result_list = return_parcel->GetResult();
	for (auto result : result_list) {
		// result is string vector
		// it only has one string or not.
		if (result.front().empty() || result.front().length() == 0)
			return nullptr;
		label = strdup(result.front().c_str());
		if (label == nullptr) {
			LOG(ERROR) << "Out of memory";
			return nullptr;
		}
	}

	return label;
}

extern "C" EXPORT_API int _appinfo_get_datacontrol_info(
		const char *providerid, const char *type, uid_t uid, 
		char **appid, char **access) {
	char *query = nullptr;
	query = sqlite3_mprintf("SELECT app_id, access FROM "
			"package_app_data_control WHERE "
			"providerid=%Q AND type=%Q", providerid, type);
	if (query == nullptr) {
		LOG(ERROR) << "Out of memory";
		return PMINFO_R_ERROR;
	}

	std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcelable(
			new pkgmgr_common::parcel::QueryParcelable(uid, std::string(query)));

	pkgmgr_client::PkgInfoClient client(parcelable, uid,
			pkgmgr_common::ReqType::QUERY);
	if (!client.SendRequest())
		return PMINFO_R_ERROR;
	// TODO: deliver rawdata to reqhandler directly if server is not working

	std::shared_ptr<pkgmgr_common::parcel::ResultParcelable> return_parcel(
			std::static_pointer_cast<pkgmgr_common::parcel::ResultParcelable>(
					client.GetResultParcel()));
	tizen_base::Parcel parcel;
	parcel.ReadParcelable(return_parcel.get());
	sqlite3_free(query);
	// result_list is vector of string vector
	auto result_list = return_parcel->GetResult();
	if (result_list.size() == 0)
		return PMINFO_R_ENOENT;
	for (auto result : result_list) {
		if (result.size() != 2)
			return PMINFO_R_ERROR;
		if (result.front().empty() || result.front().size() == 0 ||
				result.back().empty() || result.back().size() == 0)
			return PMINFO_R_ERROR;
		*appid = strdup(result.front().c_str());
		*access = strdup(result.back().c_str());
		if (*appid == nullptr || *access == nullptr) {
			LOG(ERROR) << "Out of memory";
			return PMINFO_R_ERROR;
		}
	}

	return PMINFO_R_OK;
}

extern "C" EXPORT_API int _appinfo_get_datacontrol_appid(
		const char *providerid, uid_t uid, char **appid) {
	char *query = nullptr;

	query = sqlite3_mprintf("SELECT app_id FROM package_app_data_control "
		"WHERE providerid=%Q", providerid);
	if (query == NULL) {
		LOGE("Out of memory");
		return PMINFO_R_ERROR;
	}
	std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcelable(
			new pkgmgr_common::parcel::QueryParcelable(uid, std::string(query)));

	pkgmgr_client::PkgInfoClient client(parcelable, uid,
			pkgmgr_common::ReqType::QUERY);
	if (!client.SendRequest())
		return PMINFO_R_ERROR;
	// TODO: deliver rawdata to reqhandler directly if server is not working

	std::shared_ptr<pkgmgr_common::parcel::ResultParcelable> return_parcel(
			std::static_pointer_cast<pkgmgr_common::parcel::ResultParcelable>(
					client.GetResultParcel()));
	tizen_base::Parcel parcel;
	parcel.ReadParcelable(return_parcel.get());
	sqlite3_free(query);

	// result_list is vector of string vector
	auto result_list = return_parcel->GetResult();
	if (result_list.size() == 0)
		return PMINFO_R_ENOENT;
	for (auto result : result_list) {
		if (result.size() != 1)
			return PMINFO_R_ERROR;
		if (result.front().empty() || result.front().size() == 0)
			return PMINFO_R_ERROR;
		*appid = strdup(result.front().c_str());
		if (*appid == nullptr) {
			LOG(ERROR) << "Out of memory";
			return PMINFO_R_ERROR;
		}
	}

	return PMINFO_R_OK;
}

extern "C" EXPORT_API int _appinfo_get_datacontrol_trusted_info(
		const char *providerid, const char *type, uid_t uid, 
		char **appid, char **trusted) {
	char *query = nullptr;
	query = sqlite3_mprintf(
			"SELECT app_id, trusted FROM package_app_data_control "
			"WHERE providerid=%Q AND type=%Q", providerid, type);
	if (query == NULL) {
		LOGE("Out of memory");
		return PMINFO_R_ERROR;
	}

	std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcelable(
			new pkgmgr_common::parcel::QueryParcelable(uid, std::string(query)));

	pkgmgr_client::PkgInfoClient client(parcelable, uid,
			pkgmgr_common::ReqType::QUERY);
	if (!client.SendRequest())
		return PMINFO_R_ERROR;
	// TODO: deliver rawdata to reqhandler directly if server is not working

	std::shared_ptr<pkgmgr_common::parcel::ResultParcelable> return_parcel(
			std::static_pointer_cast<pkgmgr_common::parcel::ResultParcelable>(
					client.GetResultParcel()));
	tizen_base::Parcel parcel;
	parcel.ReadParcelable(return_parcel.get());
	sqlite3_free(query);
	// result_list is vector of string vector
	auto result_list = return_parcel->GetResult();
	if (result_list.size() == 0)
		return PMINFO_R_ENOENT;
	for (auto result : result_list) {
		if (result.size() != 2)
			return PMINFO_R_ERROR;
		if (result.front().empty() || result.front().size() == 0 ||
				result.back().empty() || result.back().size() == 0)
			return PMINFO_R_ERROR;
		*appid = strdup(result.front().c_str());
		*trusted = strdup(result.back().c_str());
		if (*appid == nullptr || *trusted == nullptr) {
			LOG(ERROR) << "Out of memory";
			return PMINFO_R_ERROR;
		}
	}

	return PMINFO_R_OK;
}

extern "C" EXPORT_API int _appinfo_get_datacontrol_privileges(
		const char *providerid, const char *type, uid_t uid, 
		GList **privileges) {
	char *query = nullptr;
	query = sqlite3_mprintf(
			"SELECT privilege FROM package_app_data_control_privilege "
			"WHERE providerid=%Q AND type=%Q", providerid, type);
	if (query == NULL) {
		LOGE("Out of memory");
		return PMINFO_R_ERROR;
	}	

	std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcelable(
			new pkgmgr_common::parcel::QueryParcelable(uid, std::string(query)));

	pkgmgr_client::PkgInfoClient client(parcelable, uid,
			pkgmgr_common::ReqType::QUERY);
	if (!client.SendRequest())
		return PMINFO_R_ERROR;
	// TODO: deliver rawdata to reqhandler directly if server is not working

	std::shared_ptr<pkgmgr_common::parcel::ResultParcelable> return_parcel(
			std::static_pointer_cast<pkgmgr_common::parcel::ResultParcelable>(
					client.GetResultParcel()));
	tizen_base::Parcel parcel;
	parcel.ReadParcelable(return_parcel.get());
	sqlite3_free(query);
	// result_list is vector of string vector
	auto result_list = return_parcel->GetResult();
	if (result_list.size() == 0)
		return PMINFO_R_ENOENT;
	
	for (auto result : result_list) {
		if (result.size() != 1)
			return PMINFO_R_ERROR;
		if (result.front().empty() || result.front().size() == 0)
			return PMINFO_R_ERROR;
		char *privilege = strdup(result.front().c_str());
		if (privilege == nullptr) {
			LOG(ERROR) << "Out of memory";
			return PMINFO_R_ERROR;
		}
		*privileges = g_list_append(*privileges, privilege);
	}

	return PMINFO_R_OK;
}

extern "C" EXPORT_API int _appinfo_get_appcontrol_privileges(
		const char *appid, const char *operation, uid_t uid, GList **privileges) {
	char *query = nullptr;
	query = sqlite3_mprintf(
		"SELECT app_control, privilege FROM package_app_app_control_privilege "
		"WHERE app_id=%Q", appid);
	if (query == NULL) {
		LOG(ERROR) << "Out of memory";
		return PMINFO_R_ERROR;
	}	

	std::shared_ptr<pkgmgr_common::parcel::AbstractParcelable> parcelable(
			new pkgmgr_common::parcel::QueryParcelable(uid, std::string(query)));

	pkgmgr_client::PkgInfoClient client(parcelable, uid,
			pkgmgr_common::ReqType::QUERY);
	if (!client.SendRequest())
		return PMINFO_R_ERROR;
	// TODO: deliver rawdata to reqhandler directly if server is not working

	std::shared_ptr<pkgmgr_common::parcel::ResultParcelable> return_parcel(
			std::static_pointer_cast<pkgmgr_common::parcel::ResultParcelable>(
					client.GetResultParcel()));
	tizen_base::Parcel parcel;
	parcel.ReadParcelable(return_parcel.get());
	sqlite3_free(query);
	// result_list is vector of string vector
	auto result_list = return_parcel->GetResult();
	if (result_list.size() == 0)
		return PMINFO_R_ENOENT;
	
	for (auto result : result_list) {
		if (result.size() != 2)
			return PMINFO_R_ERROR;
		if (result.front().empty() || result.front().size() == 0 ||
				result.back().empty() || result.back().size() == 0)
			return PMINFO_R_ERROR;
		std::string app_control = result.front();
		std::stringstream ss(app_control);
		std::string token;
		while (std::getline(ss, token, '|')) {
			if (token.compare(std::string(operation))) {
				char *privilege = strdup(result.back().c_str());
				if (privilege == nullptr) {
					LOG(ERROR) << "Out of memory";
					return PMINFO_R_ERROR;
				}
				*privileges = g_list_append(*privileges, privilege);
			}
		}
	}
	return PMINFO_R_OK;
}