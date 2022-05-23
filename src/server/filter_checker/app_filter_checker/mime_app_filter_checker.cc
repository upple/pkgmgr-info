/*
 * Copyright (c) 2022 Samsung Electronics Co., Ltd All Rights Reserved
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

#include "mime_app_filter_checker.hh"

#include <glib.h>

namespace pkgmgr_server {
namespace database {

bool MimeAppFilterChecker::CheckFilter(pkgmgrinfo_node_x* node,
                                            application_x* info) {
  if (node->value == nullptr)
    return false;
  for (auto* it = info->appcontrol; it != nullptr; it = g_list_next(it)) {
    char* value = reinterpret_cast<appcontrol_x*>(it->data)->mime;
    if (value != nullptr && strcmp(value, node->value) == 0)
      return true;
  }

  return false;
}

}  // namespace database
}  // namespace pkgmgr_server
