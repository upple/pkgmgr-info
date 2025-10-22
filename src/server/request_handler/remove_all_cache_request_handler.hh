// Copyright (c) 2023 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef REMOVE_ALL_CACHE_REQUEST_HANDLER_HH_
#define REMOVE_ALL_CACHE_REQUEST_HANDLER_HH_

#include <string>

#include "abstract_request_handler.hh"
#include "result_parcelable.hh"

namespace pkgmgr_server {
namespace request_handler {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API RemoveAllCacheRequestHandler : public AbstractRequestHandler {
 public:
  bool HandleRequest(unsigned char* data, size_t size,
                     const std::string& locale) override;
  tizen_base::Parcel ExtractResult() override;

 private:
  bool success_ = false;
};

}  // namespace request_handler
}  // namespace pkgmgr_server

#endif  // REMOVE_ALL_CACHE_REQUEST_HANDLER_HH_
