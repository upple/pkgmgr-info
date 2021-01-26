#ifndef PARCEL_FACTORY_HH_
#define PARCEL_FACTORY_HH_

#include "abstract_parcel.hh"

#include <memory>

#include "../../src/pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

class ParcelFactory {
 public:
  std::unique_ptr<AbstractParcel> CreateParcel();
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // PARCEL_FACTORY_HH_
