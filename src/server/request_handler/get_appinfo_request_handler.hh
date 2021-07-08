// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef SERVER_GET_APPINFO_REQUEST_HANDLER_HH_
#define SERVER_GET_APPINFO_REQUEST_HANDLER_HH_

#include "abstract_request_handler.hh"
#include "appinfo_parcelable.hh"

#include <string>

namespace pkgmgr_server {
namespace request_handler {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API GetAppinfoRequestHandler : public AbstractRequestHandler {
 public:
  explicit GetAppinfoRequestHandler(bool cache = false);
  bool HandleRequest(unsigned char *data, int size,
      const std::string &locale) override;

  std::vector<uint8_t> ExtractResult() override;

 private:
  std::shared_ptr<pkgmgr_common::parcel::AppInfoParcelable> result_;
  bool cache_;
};

}  // namespace request_handler
}  // namespace pkgmgr_server

#endif  // SERVER_GET_APPINFO_REQUEST_HANDLER_HH_
