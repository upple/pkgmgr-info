#ifndef RO_APPINFO_PARCELABLE_HH_
#define RO_APPINFO_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_basic.h"

#include "pkg_write_type.hh"
#include "pkgmgr_info_handle.hh"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API ROAppInfoParcelable : public AbstractParcelable {
 public:
  ROAppInfoParcelable();
  ROAppInfoParcelable(int ret,
      std::vector<AppInfoHandle> app_list);
  const std::vector<AppInfoHandle>& GetAppInfo();
  std::vector<AppInfoHandle> ExtractAppInfo();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  std::vector<AppInfoHandle> app_list_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // RO_APPINFO_PARCELABLE_HH_
