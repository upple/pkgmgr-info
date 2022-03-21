// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "system_locale.hh"

namespace {

constexpr const char DEFAULT_LOCALE[] = "No Locale";

}  // namespace

namespace pkgmgr_common {

SystemLocale& SystemLocale::GetInst(bool is_online) {
  static SystemLocale inst(is_online);

  return inst;
}

SystemLocale::SystemLocale(bool is_online) : is_online_(is_online) {
  if (is_online_)
    vconf_notify_key_changed(VCONFKEY_LANGSET, LanChangedCb, this);

  char* lang = vconf_get_str(VCONFKEY_LANGSET);
  lang_ = lang ? std::string(lang) : "";
  free(lang);
  SetLocale();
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

void SystemLocale::SetLocale() {
  std::string code = lang_.substr(0, lang_.find_first_of(".@"));
  if (code.empty()) {
    locale_ = DEFAULT_LOCALE;
    return;
  }

  size_t it = code.find('_');
  if (it == std::string::npos) {
    locale_ = std::move(code);
  } else {
    code[it] = '-';
    locale_ = std::move(code);

    for (size_t i = it + 1; i < locale_.size(); ++i)
      locale_[i] = tolower(locale_[i]);
  }

  if (listener_)
    listener_->OnChanged(locale_);
}

void SystemLocale::LanChangedCb(keynode_t* node, void* user_data) {
  char* val = vconf_keynode_get_str(node);

  if (val == nullptr)
    return;

  SystemLocale* sl = reinterpret_cast<SystemLocale*>(user_data);
  sl->lang_ = val;
  sl->SetLocale();
}

}  // namespace pkgmgr_common
