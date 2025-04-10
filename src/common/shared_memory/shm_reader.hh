#ifndef COMMON_SHM_READER_HH_
#define COMMON_SHM_READER_HH_

#include <optional>
#include <vector>

#include "pkgmgr_info_handle.hh"
#include "pkgmgrinfo_private.h"
#include "shm_config.hh"

namespace pkgmgr_common {
namespace shared_memory {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

template<typename T>
class EXPORT_API ShmReader {
 public:
  ShmReader(const char* config_shm_name,
      const char* handle_shm_name, const char* index_shm_name,
      const char* key_shm_name) :
          config_handler_(config_shm_name),
          handle_mapper_(handle_shm_name),
          index_mapper_(index_shm_name),
          key_mapper_(key_shm_name) {}
  bool Init();
  std::optional<std::vector<T>> GetHandles(int* result);
  std::optional<T> GetHandle(const char* key, int* result);

 private:
  std::optional<std::vector<HandleMappingData>> ReadIndexs();
  std::optional<std::vector<T>> ReadHandles(int* result);
  std::optional<T> ReadHandle(uint32_t index, uint32_t len);
  int FindIndex(const char* key, int* result);
  size_t GetMemSize() const;
  size_t GetIndexMemSize() const;
  size_t GetKeyMemSize() const;

 protected:
  std::vector<HandleMappingData> mapping_data_;
  ShmConfigHandler config_handler_;
  ShmReadMapper handle_mapper_;
  ShmReadMapper index_mapper_;
  ShmReadMapper key_mapper_;
};

template class ShmReader<PkgInfoHandle>;
template class ShmReader<AppInfoHandle>;

}  // namespace shared_memory
}  // namespace pkgmgr_common

#endif  // COMMON_SHM_READER_HH_
