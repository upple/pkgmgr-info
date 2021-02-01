#ifndef PKGINFO_PARCEL_HH_
#define PKGINFO_PARCEL_HH_

#include "abstract_parcel.hh"

#include <vector>

#include "../../src/pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API PkgInfoParcel : AbstractParcel {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcel> CreateParcel();
  };
  std::vector<std::unique_ptr<pkgmgr_pkginfo_x>> GetPkgInfoList();
  bool SetPkgInfoList(std::vector<std::unique_ptr<pkgmgr_pkginfo_x>> packages);
  std::unique_ptr<AbstractParcel> Deserialize(std::vector<unsigned char> data);
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // PKGINFO_PARCEL_HH_
