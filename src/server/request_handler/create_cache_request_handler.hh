// Copyright (c) 2021 - 2022 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef CREATE_CACHE_REQUEST_HANDLER_HH_
#define CREATE_CACHE_REQUEST_HANDLER_HH_

#include "abstract_request_handler.hh"
#include "result_parcelable.hh"

#include <string>

namespace pkgmgr_server {
namespace request_handler {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CreateCacheRequestHandler : public AbstractRequestHandler {
 public:
  CreateCacheRequestHandler();
  bool HandleRequest(const unsigned char* data, int size,
      const std::string& locale) override;
  std::vector<uint8_t> ExtractResult() override;

  void PreExec() override;
  void PostExec() override;

 private:
  class Scheduler {
   public:
    explicit Scheduler(pid_t tid);

    void ChangePriority();
    void ResetPriority();

   private:
    int Get(int* priority);
    int Set(int priority);

   private:
    pid_t tid_;
    int priority_;
  };

 private:
  bool success_ = false;
  std::shared_ptr<pkgmgr_common::parcel::ResultParcelable> result_;
  Scheduler scheduler_;
};

}  // namespace request_handler
}  // namespace pkgmgr_server

#endif  // CREATE_CACHE_REQUEST_HANDLER_HH_
