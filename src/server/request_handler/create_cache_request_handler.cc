// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "create_cache_request_handler.hh"

#include <string>

#include "cache_db_handler.hh"

namespace psd = pkgmgr_server::database;

namespace pkgmgr_server {
namespace request_handler {

bool CreateCacheRequestHandler::HandleRequest(unsigned char* data, int size,
                                            const std::string& locale) {
  // TODO(ilho159.kim) need to get logined user id
  psd::CacheDBHandler db(5001, GetPID());
  db.SetLocale(locale);

  int ret = db.Execute();

  return ret == PMINFO_R_OK;
}

std::vector<uint8_t> CreateCacheRequestHandler::ExtractResult() {
  return {};
}

}  // namespace request_handler
}  // namespace pkgmgr_server
