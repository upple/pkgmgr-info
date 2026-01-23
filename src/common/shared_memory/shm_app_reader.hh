#ifndef COMMON_SHM_APP_READER_HH_
#define COMMON_SHM_APP_READER_HH_

#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "app_filter_checker_base.hh"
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

class EXPORT_API ShmAppReader {
 public:
  ShmAppReader(uid_t uid);

  int GetHandles(pkgmgrinfo_filter_x* filter,
                 AppInfoHandleContainer& container);

 private:
  class EXPORT_API FilterChecker {
   public:
    FilterChecker(uid_t uid);
    bool Init(pkgmgrinfo_filter_x* filter);
    bool Check(const AppInfoHandleView& handle);
    bool CheckPrivilege(const PkgInfoHandleView& p_handle);
    const char* AppIdFilterValue();
    bool HasPrivilegeFilter();

   private:
    uid_t uid_;
    const char* appid_filter_ = nullptr;
    std::unordered_map<std::string_view, std::string_view> metadata_map_;
    std::unordered_set<std::string_view> privilege_filters_;
    std::vector<std::pair<IAppFilterChecker*, const char*>> filter_checker_;
  };

  class EXPORT_API ShmAppReaderProvider {
   public:
    ShmAppReaderProvider() = delete;

    static ShmReader<AppInfoHandleView>* GetReader(uid_t uid);

   private:
    static inline std::unordered_map<uid_t, ShmReader<AppInfoHandleView>*>
        readers_map_;
  };

 private:
  std::vector<ShmReader<AppInfoHandleView>*> readers_;
  uid_t uid_;
};

}  // namespace shared_memory
}  // namespace pkgmgr_common

#endif  // COMMON_SHM_APP_READER_HH_
