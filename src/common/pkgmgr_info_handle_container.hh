/*
 * Copyright (c) 2026 Samsung Electronics Co., Ltd. All rights reserved.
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
 *
 */

#ifndef COMMON_PKGMGR_INFO_HANDLE_CONTAINER_HH_
#define COMMON_PKGMGR_INFO_HANDLE_CONTAINER_HH_

#include <memory>
#include <vector>

#include "pkgmgr_info_handle.hh"

namespace pkgmgr_common {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

template <typename HandleViewType>
class EXPORT_API HandleContainer {
 public:
  explicit HandleContainer();
  ~HandleContainer() = default;
  HandleContainer(const HandleContainer&) = delete;
  HandleContainer& operator=(const HandleContainer&) = delete;
  HandleContainer(HandleContainer&&) = default;
  HandleContainer& operator=(HandleContainer&&) = default;

  bool AddHandle(const HandleViewType& handle);
  bool ResizePool(size_t new_size);
  size_t PoolSize() { return pool_size_; }
  void Sort();
  void Clear();
  const std::vector<HandleViewType>& GetHandles() const;
  const uint8_t* GetData() const;
  uint32_t GetDataSize() const;
  uint8_t* Detach(size_t* pool_size, size_t* used_size);
  bool FromRaw(uint8_t* data, size_t data_size);

 private:
  bool EnsureSpace(size_t required_size);

  std::unique_ptr<uint8_t, decltype(&free)> memory_pool_;
  size_t pool_size_;
  size_t used_size_;

  std::vector<HandleViewType> handles_;
};

using PkgInfoHandleContainer = HandleContainer<PkgInfoHandleView>;
using AppInfoHandleContainer = HandleContainer<AppInfoHandleView>;

}  // namespace pkgmgr_common

#endif  // COMMON_PKGMGR_INFO_HANDLE_CONTAINER_HH_
