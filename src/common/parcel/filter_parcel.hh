#ifndef FILTER_PARCEL_HH_
#define FILTER_PARCEL_HH_

#include "abstract_parcel.hh"

#include <vector>

#include "../../src/pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API FilterParcel : AbstractParcel {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcel> CreateParcel();
  };
  std::unique_ptr<pkgmgrinfo_filter_x> GetFilter();
  bool SetFilter(std::unique_ptr<pkgmgrinfo_filter_x> filter);
  std::unique_ptr<AbstractParcel> Deserialize(std::vector<unsigned char> data);
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // FILTER_PARCEL_HH_
