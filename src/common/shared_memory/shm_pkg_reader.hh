#ifndef COMMON_SHM_PKG_READER_HH_
#define COMMON_SHM_PKG_READER_HH_

#include <optional>
#include <vector>

#include "pkg_filter_checker_base.hh"
#include "pkgmgr_info_handle.hh"
#include "pkgmgr_info_handle_container.hh"
#include "pkgmgrinfo_private.h"
#include "shm_config.hh"
#include "shm_reader.hh"

namespace pkgmgr_common {
namespace shared_memory {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API ShmPkgReader {
 public:
  class EXPORT_API ShmPkgReaderProvider {
   public:
    ShmPkgReaderProvider() = delete;

    static ShmReader<PkgInfoHandleView>* GetReader(uid_t uid);

   private:
    static inline std::unordered_map<uid_t, ShmReader<PkgInfoHandleView>*>
        readers_map_;
  };

  ShmPkgReader(uid_t uid);

  int GetHandles(pkgmgrinfo_filter_x* filter,
                 PkgInfoHandleContainer& container);

 private:
  class EXPORT_API FilterChecker {
   public:
    bool Init(pkgmgrinfo_filter_x* filter);
    bool Check(const PkgInfoHandleView& handle);
    const char* PkgIdFilterValue();

   private:
    const char* pkgid_filter_ = nullptr;
    std::unordered_map<std::string_view, std::string_view> metadata_map_;
    std::vector<std::pair<IPkgFilterChecker*, const char*>> filter_checker_;
  };

 private:
  std::vector<ShmReader<PkgInfoHandleView>*> readers_;
};

}  // namespace shared_memory
}  // namespace pkgmgr_common

#endif  // COMMON_SHM_PKG_READER_HH_
