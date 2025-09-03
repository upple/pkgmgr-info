// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "system_locale.hh"

#include <unistd.h>

#include <cstring>
#include <memory>
#include <system_error>

#include "pkgmgrinfo_debug.h"

namespace {

constexpr const char DEFAULT_LOCALE[] = "No Locale";

}  // namespace

namespace pkgmgr_common {

SystemLocale& SystemLocale::GetInst(bool is_online) {
  static SystemLocale inst(is_online);

  return inst;
}

std::string SystemLocale::GetLocale() {
  char* lang = vconf_get_str(VCONFKEY_LANGSET);
  if (!lang)
    return DEFAULT_LOCALE;

  std::unique_ptr<char, decltype(&free)> auto_ptr(lang, free);

  return NormalizeLocale(lang);
}

SystemLocale::SystemLocale(bool is_online) : is_online_(is_online) {
  std::string locale = SystemLocale::GetLocale();
  SetLocale(locale);

  if (!is_online_)
    return;

  sub_thread_ = std::make_unique<std::thread>([this, locale]() -> void {
    std::string origin_locale = locale;
    int try_count = 0;
    while (vconf_notify_key_changed(VCONFKEY_LANGSET,
        LanChangedCb, this) != 0) {
      if (this->stop_)
        return;

      LOGW("vconf_notify_key_changed(%s) fail, try_count(%d)",
          VCONFKEY_LANGSET, ++try_count);
      usleep(1000 * 500);

      std::string new_locale = SystemLocale::GetLocale();
      if (origin_locale == new_locale)
        continue;

      origin_locale = std::move(new_locale);
      if (listener_)
        listener_->OnChanged(origin_locale);
    }

    LOGI("vconf_notify_key_changed(%s) success", VCONFKEY_LANGSET);
  });
}

SystemLocale::~SystemLocale() {
  if (!is_online_)
    return;

  if (sub_thread_) {
    stop_ = true;

    try {
      sub_thread_->join();
    } catch (const std::system_error& e) {
      LOGE("Cannot join sub thread. error(%s)", e.what());
    }
  }
  vconf_ignore_key_changed(VCONFKEY_LANGSET, LanChangedCb);
}

void SystemLocale::RegisterEvent(IEvent* listener) {
  listener_ = listener;
}

void SystemLocale::UnRegisterEvent() {
  listener_ = nullptr;
}

const std::string& SystemLocale::Get() const {
  return locale_;
}

void SystemLocale::SetLocale(std::string locale) {
  locale_ = std::move(locale);

  if (listener_)
    listener_->OnChanged(locale_);
}

void SystemLocale::LanChangedCb(keynode_t* node, void* user_data) {
  char* val = vconf_keynode_get_str(node);

  if (val == nullptr)
    return;

  SystemLocale* sl = reinterpret_cast<SystemLocale*>(user_data);
  sl->SetLocale(NormalizeLocale(val));
}

std::string SystemLocale::NormalizeLocale(std::string_view locale) {
  std::string result(locale.substr(0, locale.find_first_of(".@")));
  if (size_t it = result.find('_'); it != std::string::npos) {
    result[it] = '-';

    for (size_t i = it + 1; i < result.size(); ++i)
      result[i] = tolower(result[i]);
  }

  return result;
}

}  // namespace pkgmgr_common
