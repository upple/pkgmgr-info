#ifndef RO_APPINFO_PARCELABLE_HH_
#define RO_APPINFO_PARCELABLE_HH_

#include <vector>

#include "abstract_parcelable.hh"
#include "pkg_write_type.hh"
#include "pkgmgr_info_handle.hh"
#include "pkgmgr_info_handle_container.hh"
#include "pkgmgrinfo_basic.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API ROAppInfoParcelable : public AbstractParcelable {
 public:
  ROAppInfoParcelable();
  ROAppInfoParcelable(int ret, AppInfoHandleContainer app_container);
  const std::vector<AppInfoHandleView>& GetAppInfo() const;
  AppInfoHandleContainer ExtractAppContainer();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  AppInfoHandleContainer app_container_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // RO_APPINFO_PARCELABLE_HH_
