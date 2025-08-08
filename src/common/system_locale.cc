// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "system_locale.hh"

#include <cstring>
#include <memory>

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
  if (is_online_)
    vconf_notify_key_changed(VCONFKEY_LANGSET, LanChangedCb, this);

  SetLocale(SystemLocale::GetLocale());
}

SystemLocale::~SystemLocale() {
  if (is_online_)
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
