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

#include "pkgmgr_info_handle_container.hh"

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include "utils/logging.hh"

namespace pkgmgr_common {

constexpr size_t kDefaultMemoryPoolSize = 4096;

template<typename HandleViewType>
HandleContainer<HandleViewType>::HandleContainer()
    : memory_pool_(nullptr, free), pool_size_(0), used_size_(0) {}

template <typename HandleViewType>
bool HandleContainer<HandleViewType>::AddHandle(const HandleViewType& handle) {
  size_t handle_data_size = handle.GetDataSize();
  if (handle_data_size == 0) {
    LOG(ERROR) << "Invalid handle data size";
    return false;
  }

  if (!EnsureSpace(handle_data_size)) {
    LOG(ERROR) << "Failed to ensure space for handle data";
    return false;
  }

  uint8_t* dest_ptr = memory_pool_.get() + used_size_;
  const uint8_t* src_ptr = handle.GetData();

  std::memcpy(dest_ptr, src_ptr, handle_data_size);

  handles_.emplace_back(dest_ptr, handle_data_size);

  used_size_ += handle_data_size;

  return true;
}

template<typename HandleViewType>
bool HandleContainer<HandleViewType>::ResizePool(size_t new_size) {
  if (new_size <= pool_size_) return true;

  uint8_t* raw_memory = static_cast<uint8_t*>(malloc(new_size));
  if (!raw_memory) {
    LOG(ERROR) << "Failed to allocate new memory pool of size: " << new_size;
    return false;
  }
  auto new_pool = std::unique_ptr<uint8_t, decltype(&free)>(raw_memory, free);

  if (memory_pool_ && used_size_ > 0)
    std::memcpy(new_pool.get(), memory_pool_.get(), used_size_);

  if (memory_pool_) {
    for (auto& handle : handles_) {
      ptrdiff_t offset = reinterpret_cast<const uint8_t*>(handle.GetData()) -
                         memory_pool_.get();

      handle = HandleViewType(new_pool.get() + offset, handle.GetDataSize());
    }
  }

  memory_pool_ = std::move(new_pool);
  pool_size_ = new_size;

  return true;
}

template <typename HandleViewType>
bool HandleContainer<HandleViewType>::EnsureSpace(size_t required_size) {
  if (!memory_pool_) {
    size_t initial_size = std::max(kDefaultMemoryPoolSize, required_size);
    return ResizePool(initial_size);
  }

  size_t available_space = pool_size_ - used_size_;

  if (required_size <= available_space) return true;

  size_t new_pool_size =
      std::max(pool_size_ * 2, (used_size_ + required_size) * 3 / 2);

  return ResizePool(new_pool_size);
}

template<typename HandleViewType>
void HandleContainer<HandleViewType>::Sort() {
  std::sort(handles_.begin(), handles_.end());
}

template<typename HandleViewType>
void HandleContainer<HandleViewType>::Clear() {
  memory_pool_.reset();
  handles_.clear();
  pool_size_ = 0;
  used_size_ = 0;
}

template<typename HandleViewType>
const std::vector<HandleViewType>& HandleContainer<HandleViewType>::GetHandles()
    const {
  return handles_;
}

template<typename HandleViewType>
const uint8_t* HandleContainer<HandleViewType>::GetData() const {
  return memory_pool_.get();
}

template<typename HandleViewType>
uint32_t HandleContainer<HandleViewType>::GetDataSize() const {
  return used_size_;
}
template <typename HandleViewType>
uint8_t* HandleContainer<HandleViewType>::Detach(size_t* pool_size,
                                                 size_t* used_size) {
  *pool_size = pool_size_;
  *used_size = used_size_;

  pool_size_ = 0;
  used_size_ = 0;

  return memory_pool_.release();
}

template <typename HandleViewType>
bool HandleContainer<HandleViewType>::FromRaw(uint8_t* data, size_t data_size) {
  if (data == nullptr) return false;

  pool_size_ = data_size;
  used_size_ = data_size;
  handles_.clear();
  memory_pool_.reset(data);
  handles_.emplace_back(data, data_size);

  return true;
}

template class HandleContainer<PkgInfoHandleView>;
template class HandleContainer<AppInfoHandleView>;

}  // namespace pkgmgr_common
