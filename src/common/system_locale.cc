// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by an apache-2.0 license that can be
// found in the LICENSE file.

#include "system_locale.hh"

namespace {

constexpr const char DEFAULT_LOCALE[] = "No Locale";

}  // namespace

namespace pkgmgr_common {

SystemLocale& SystemLocale::GetInst() {
  static SystemLocale inst;

  return inst;
}

SystemLocale::SystemLocale() {
  vconf_notify_key_changed(VCONFKEY_LANGSET, LanChangedCb, this);
  char* lang = vconf_get_str(VCONFKEY_LANGSET);
  lang_ = lang ? std::string(lang) : "";
  free(lang);
  SetLocale();
}

SystemLocale::~SystemLocale() {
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
  if (lang_.empty() || lang_.length() < 5) {
    locale_ = DEFAULT_LOCALE;
    return;
  }

  char local_buf[6] = {0, };
  snprintf(local_buf, sizeof(local_buf), "%c%c-%c%c",
      lang_[0], lang_[1], tolower(lang_[3]), tolower(lang_[4]));
  locale_ = local_buf;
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
