/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the License);
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "daemonizer.hh"

#include <fcntl.h>
#include <grp.h>
#include <linux/limits.h>
#include <linux/securebits.h>
#include <pwd.h>
#include <sys/capability.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <tzplatform_config.h>
#include <unistd.h>
#include <limits.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "pkgmgrinfo_debug.h"

namespace {

constexpr const char kNameAppFw[] = "app_fw";

}  // namespace

uid_t GetUid(const char* name) {
  static long sz = sysconf(_SC_GETPW_R_SIZE_MAX);
  size_t size = sz > 0 ? static_cast<size_t>(sz) : 10*LINE_MAX;

  while (true) {
    std::vector<char> buf(size);
    struct passwd pwd;
    struct passwd* result = nullptr;

    int ret = getpwnam_r(name, &pwd, buf.data(), size, &result);
    if (ret || !result) {
      if (ret == ERANGE && size < SIZE_MAX/2) {
        size *= 2;
        continue;
      }
      _LOGE("getpwnam_r() is failed. name=%s, errno=%d", name, ret);
      return 0;
    }
    return pwd.pw_uid;
  }
}

gid_t GetGid(const char* name) {
  static long sz = sysconf(_SC_GETGR_R_SIZE_MAX);
  size_t size = sz > 0 ? static_cast<size_t>(sz) : 10*LINE_MAX;

  while (true) {
    std::vector<char> buf(size);
    struct group grp;
    struct group* result = nullptr;

    int ret = getgrnam_r(name, &grp, buf.data(), size, &result);
    if (ret || !result) {
      if (ret == ERANGE && size < SIZE_MAX/2) {
        size *= 2;
        continue;
      }
      _LOGE("getgrnam_r() is failed. name=%s, errno=%d", name, ret);
      return 0;
    }
    return grp.gr_gid;
  }
}

std::vector<cap_value_t> GetCapabilities(const char* executable_file) {
  cap_t caps = cap_get_file(executable_file);
  if (caps == nullptr) {
    _LOGE("cap_get_file() is failed. file=%s, errno=%d", executable_file,
          errno);
    return {};
  }

  auto caps_auto =
      std::unique_ptr<std::remove_pointer<cap_t>::type, decltype(cap_free)*>(
          caps, cap_free);

  std::vector<cap_value_t> capabilities;
  cap_flag_value_t effective_state;
  for (cap_value_t cap = 0; cap < CAP_LAST_CAP; ++cap) {
    if (cap_get_flag(caps, cap, CAP_EFFECTIVE, &effective_state) != 0) {
      _LOGE("cap_get_flag() is failed. cap=%d, errno=%d", cap, errno);
      continue;
    }

    if (effective_state == CAP_SET) {
      char* name = cap_to_name(cap);
      _LOGI("Capability %s is needed", name);
      cap_free(name);
      capabilities.push_back(cap);
    }
  }

  return capabilities;
}

namespace pkgmgr_server {

Daemonizer::Daemonizer() {}

Daemonizer::~Daemonizer() {}

void Daemonizer::Daemonize() {
  SetOomScoreAdj(-100);
  prctl(PR_SET_SECUREBITS, SECBIT_KEEP_CAPS);
  SetUserGroup();
  AdjustProcessCapabilities();
}

void Daemonizer::SetOomScoreAdj(int score) {
  std::string path =
      std::string("/proc/") + std::to_string(getpid()) + "/oom_score_adj";
  int fd = open(path.c_str(), O_WRONLY);
  if (fd < 0) {
    _LOGE("open() is failed. errno=%d", errno);
    return;
  }

  char buf[12];
  snprintf(buf, sizeof(buf), "%d", score);
  if (write(fd, buf, sizeof(buf)) < 0)
    _LOGE("write() is failed. fd=%d, errno=%d", fd, errno);

  close(fd);
}

void Daemonizer::SetUserGroup() {
  uid_t gid = GetGid(kNameAppFw);
  if (initgroups(kNameAppFw, gid) != 0)
    _LOGE("initgroups() is failed. errno=%d", errno);

  if (setregid(gid, gid) != 0) _LOGE("setregid() is failed. errno=%d", errno);

  uid_t uid = GetUid(kNameAppFw);
  if (setreuid(uid, uid) != 0) _LOGE("setreuid() is failed. errno=%d", errno);
}

void Daemonizer::AdjustProcessCapabilities() {
  struct __user_cap_data_struct datap[_LINUX_CAPABILITY_U32S_2]{};

  std::vector<cap_value_t> capabilities = GetCapabilities("/proc/self/exe");
  for (auto& cap : capabilities) {
    datap[CAP_TO_INDEX(cap)].effective |= CAP_TO_MASK(cap);
    datap[CAP_TO_INDEX(cap)].permitted |= CAP_TO_MASK(cap);
    datap[CAP_TO_INDEX(cap)].inheritable |= CAP_TO_MASK(cap);
  }

  struct __user_cap_header_struct hdrp = {
      .version = _LINUX_CAPABILITY_VERSION_3, .pid = getpid()};
  if (capset(&hdrp, datap) != 0) _LOGE("capset() is failed. errno=%d", errno);

  prctl(PR_SET_SECUREBITS, (SECBIT_KEEP_CAPS_LOCKED | SECBIT_NO_SETUID_FIXUP |
                            SECBIT_NO_SETUID_FIXUP_LOCKED));
}

}  // namespace pkgmgr_server
