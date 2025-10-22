// Copyright (c) 2023 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "remove_all_cache_request_handler.hh"

#include <sys/resource.h>

#include <string>

#include "remove_all_cache_db_handler.hh"
#include "utils/logging.hh"

namespace psd = pkgmgr_server::database;

namespace pkgmgr_server {
namespace request_handler {

bool RemoveAllCacheRequestHandler::HandleRequest(unsigned char* data,
                                                 size_t size,
                                                 const std::string& locale) {
  psd::RemoveAllCacheDBHandler db(GetUID(), GetPID());
  db.SetLocale(locale);

  success_ = (db.Execute() == PMINFO_R_OK);
  return success_;
}

tizen_base::Parcel RemoveAllCacheRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;
  parcel.WriteBool(success_);
  return parcel;
}

}  // namespace request_handler
}  // namespace pkgmgr_server
