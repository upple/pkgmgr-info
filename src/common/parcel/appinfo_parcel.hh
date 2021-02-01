#ifndef APPINFO_PARCEL_HH_
#define APPINFO_PARCEL_HH_

#include "abstract_parcel.hh"

#include <vector>

#include "../../src/pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AppInfoParcel : AbstractParcel {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcel> CreateParcel();
  };
  std::vector<std::unique_ptr<pkgmgr_appinfo_x>> GetAppInfoList();
  bool SetAppInfoList(
      std::vector<std::unique_ptr<pkgmgr_appinfo_x>> applications);
  std::unique_ptr<AbstractParcel> Deserialize(std::vector<unsigned char> data);
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // APPINFO_PARCEL_HH_
