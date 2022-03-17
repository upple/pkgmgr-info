// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#ifndef COMMON_SYSTEM_LOCALE_HH_
#define COMMON_SYSTEM_LOCALE_HH_

#include <vconf.h>

#include <string>

namespace pkgmgr_common {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API SystemLocale {
 public:
  class IEvent {
   public:
    virtual ~IEvent() = default;
    virtual void OnChanged(const std::string& locale) = 0;
  };

  static SystemLocale& GetInst(bool is_online = true);
  const std::string& Get() const;
  void RegisterEvent(IEvent* listener);
  void UnRegisterEvent();

 private:
  std::string lang_;
  std::string locale_;
  bool is_online_;
  IEvent* listener_ = nullptr;

  SystemLocale(bool is_online);
  ~SystemLocale();
  void SetLocale();
  static void LanChangedCb(keynode_t* node, void* user_data);
};

}  // namespace pkgmgr_common

#endif  // COMMON_SYSTEM_LOCALE_HH_