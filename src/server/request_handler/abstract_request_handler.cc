// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "abstract_request_handler.hh"

#include <string>

#include "pkgmgrinfo_debug.h"

namespace pkgmgr_server {
namespace request_handler {

void AbstractRequestHandler::SetPID(pid_t pid) { pid_ = pid; }

pid_t AbstractRequestHandler::GetPID() { return pid_; }

void AbstractRequestHandler::PreExec() {}

void AbstractRequestHandler::PostExec() {}

void AbstractRequestHandler::SetUID(uid_t uid) { uid_ = uid; }

uid_t AbstractRequestHandler::GetUID() { return uid_; }

tizen_base::Parcel AbstractRequestHandler::ExtractResult() {
  tizen_base::Parcel parcel;
  parcel.WriteParcelable(*result_);
  result_.reset();
  return parcel;
}

pkgmgr_common::parcel::AbstractParcelable*
AbstractRequestHandler::ExtractRawReault() {
  return result_.release();
}

}  // namespace request_handler
}  // namespace pkgmgr_server
