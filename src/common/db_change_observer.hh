/*
 * Copyright (c) 2023 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gio/gio.h>
#include <glib.h>
#include <sys/inotify.h>

#include <mutex>
#include <shared_mutex>
#include <string>

#ifndef COMMON_DB_CHANGE_OBSERVER_HH_
#define COMMON_DB_CHANGE_OBSERVER_HH_

namespace pkgmgr_common {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API DbChangeObserver {
 public:
  class IEvent {
   public:
    virtual ~IEvent() = default;
    virtual void OnDbChanged() = 0;
  };
  static DbChangeObserver& GetInst();
  bool Listen();
  void StopListening();
  bool IsChanged();
  void SetChanged(bool changed);
  void RegisterEvent(IEvent* listener);
  void UnRegisterEvent();
  bool GetDisposed();

 private:
  DbChangeObserver();
  ~DbChangeObserver();

  int fd_ = 0;
  int wd_ = 0;
  GIOChannel* channel_ = nullptr;
  int tag_ = 0;
  bool changed_ = false;
  bool disposed_ = true;
  std::shared_mutex lock_;
  std::string global_parser_db_path_;
  IEvent* listener_ = nullptr;

  void Dispose();
  bool SetGlobalParserDbPath();
  static gboolean OnReceiveEvent(GIOChannel* channel, GIOCondition cond,
                                 gpointer user_data);
};

}  // namespace pkgmgr_common

#endif  // COMMON_DB_CHANGE_OBSERVER_HH_
