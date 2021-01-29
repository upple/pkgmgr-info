#ifndef PARCEL_FACTORY_HH_
#define PARCEL_FACTORY_HH_

#include "abstract_parcel.hh"

#include <memory>

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API ParcelFactory {
 public:
  std::unique_ptr<AbstractParcel> CreateParcel();
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // PARCEL_FACTORY_HH_
