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

#include "glib.h"

#include "pkgmgrinfo_private.h"

#include "logging.hh"
#include "common/parcel/filter_parcelable.hh"
#include "common/parcel/pkginfo_parcelable.hh"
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

	pkgmgr_client::PkgInfoClient client(parcelable, uid);
	if (!client.SendRequest())
		return PMINFO_R_ERROR;

	std::shared_ptr<pkgmgr_common::parcel::PkgInfoParcelable> return_parcel(
			std::static_pointer_cast<pkgmgr_common::parcel::PkgInfoParcelable>(
					client.GetResultParcel()));

	tizen_base::Parcel parcel;
	parcel.ReadParcelable(return_parcel.get());

	auto result_list = return_parcel->GetPkgInfo();
  if (result_list.size() == 0)
    return PMINFO_R_ENOENT;
	for (auto& pkginfo : result_list) {
    g_hash_table_insert(packages, (gpointer)pkginfo->package, (gpointer)pkginfo);
    // TODO: remove element from list. is this work?
    pkginfo = nullptr;
	}

	return PMINFO_R_OK;
}