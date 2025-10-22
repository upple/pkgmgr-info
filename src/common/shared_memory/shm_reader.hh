#ifndef COMMON_SHM_READER_HH_
#define COMMON_SHM_READER_HH_

#include <map>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <vector>

#include "pkgmgr_info_handle.hh"
#include "pkgmgrinfo_private.h"
#include "shm_config.hh"

namespace pkgmgr_common {
namespace shared_memory {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

template <typename T>
class EXPORT_API ShmReader {
 public:
  class HandleCollection {
   public:
    HandleCollection(std::vector<T> handles) : handles_(std::move(handles)) {}

    const std::vector<T>& GetHandles() { return handles_; }

   private:
    std::vector<T> handles_;
  };

  ShmReader(std::string base_name)
      : base_name_(std::move(base_name)),
        config_handler_(base_name_ + "_config"),
        handle_mapper_(base_name_ + "_handle"),
        index_mapper_(base_name_ + "_indexs"),
        key_mapper_(base_name_ + "_keys"),
        has_mapping_(false) {}
  std::optional<HandleCollection> GetHandles(ShmError* result);
  std::optional<HandleCollection> GetHandlesWithoutLock(ShmError* result);
  std::optional<typename T::OwnType> GetHandle(const char* key,
                                               ShmError* result);
  std::optional<T> GetHandleWithoutLock(const char* key, ShmError* result);
  std::optional<T> GetHandleWithoutLock(uint32_t index, uint32_t len,
                                        ShmError* result);
  std::optional<ShmLockGuard> GetLock();

 private:
  std::optional<ShmLockGuard> Load(ShmError* result,
                                   std::shared_lock<std::shared_mutex>& s);
  std::optional<ShmLockGuard> LoadWithoutHandleMapping(
      ShmError* result, std::shared_lock<std::shared_mutex>& s);
  std::optional<HandleCollection> ReadHandles(ShmError* result);
  std::optional<T> ReadHandle(uint32_t index, uint32_t len);
  HandleMappingData* FindIndex(const char* key, ShmError* result);

 protected:
  std::string base_name_;
  ShmConfigHandler config_handler_;
  ShmReadMapper handle_mapper_;
  ShmReadMapper index_mapper_;
  ShmReadMapper key_mapper_;
  std::shared_mutex lock_;
  bool has_mapping_;
};

template class ShmReader<PkgInfoHandleView>;
template class ShmReader<AppInfoHandleView>;

}  // namespace shared_memory
}  // namespace pkgmgr_common

#endif  // COMMON_SHM_READER_HH_
