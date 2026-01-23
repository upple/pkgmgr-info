#ifndef RO_PKGINFO_PARCELABLE_HH_
#define RO_PKGINFO_PARCELABLE_HH_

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

class EXPORT_API ROPkgInfoParcelable : public AbstractParcelable {
 public:
  ROPkgInfoParcelable();
  ROPkgInfoParcelable(int ret, PkgInfoHandleContainer pkg_container);
  const std::vector<PkgInfoHandleView>& GetPkgInfo() const;
  PkgInfoHandleContainer ExtractPkgContainer();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  PkgInfoHandleContainer pkg_container_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // RO_PKGINFO_PARCELABLE_HH_
