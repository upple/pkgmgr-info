/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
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

#ifndef SHM_MANAGER_HH_
#define SHM_MANAGER_HH_

#include <database.hpp>
#include <memory>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "pkg_write_type.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"
#include "shm_writer.hh"

namespace pkgmgr_server {
namespace shared_memory {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API ShmManager {
 public:
  ~ShmManager() = default;
  static ShmManager& GetInst(uid_t uid);
  static std::unordered_set<pid_t> CrashedWriteRequestPIDs();
  static bool IsWriter(pid_t pid);

  int CreateSharedMemory(const tizen_base::Database& db, uid_t uid,
                         const std::string& locale);
  void RegisterPendingPackageInfo(const tizen_base::Database& db,
                                  package_x* info, pid_t pid, uid_t uid,
                                  const std::string& locale,
                                  pkgmgr_common::PkgWriteType write_type);
  void TrimCache();
  bool UpdateCrashedWriterPackageInfo(const tizen_base::Database& db, uid_t uid,
                                      const std::string& locale,
                                      const std::unordered_set<pid_t>& pids);
  bool UpdatePendingPackageInfo(const tizen_base::Database& db, uid_t uid,
                                const std::string& locale,
                                const std::vector<std::string>& pkgids);
  bool UpdatePkg(const tizen_base::Database& db, uid_t uid,
                 const std::string& pkgid, const std::string& locale);
  bool UpdateApp(const tizen_base::Database& db, uid_t uid,
                 const std::string& appid, const std::string& locale);
  bool UpdateAppByPkgid(const tizen_base::Database& db, uid_t uid,
                        const std::string& pkgid, const std::string& locale);

 private:
  explicit ShmManager(uid_t uid);
  void ReleaseCache();
  void InsertWriterPID(pid_t pid);
  bool EraseWriterPID(pid_t pid);
  bool ErasePkg(const std::string& pkgid);
  bool EraseApp(const std::string& appid);
  bool AddPkg(const pkgmgr_common::PkgInfoHandleView& handle);
  bool AddApp(const pkgmgr_common::AppInfoHandleView& handle);

  static std::unordered_map<uid_t, std::unique_ptr<ShmManager>>
      shm_manager_map_;
  static std::unordered_set<pid_t> writer_pid_list_;
  static std::shared_mutex pid_list_lock_;

  uid_t uid_;
  ShmWriter<pc::PkgInfoHandleView> pkg_writer_;
  ShmWriter<pc::AppInfoHandleView> app_writer_;
  bool released_ = true;

  std::unordered_map<std::string, std::unordered_set<std::string>> pkg_app_map_;
  std::unordered_map<std::string, pid_t> pending_pkg_;
  std::map<std::string, ps::HandleMappingData> pkg_mappings_;
};

}  // namespace shared_memory
}  // namespace pkgmgr_server

#endif  // SHM_MANAGER_HH_
