#ifndef CREATE_DB_PARCELABLE_HH_
#define CREATE_DB_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <string>
#include <vector>

#include "db_type.hh"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CreateDBParcelable : public AbstractParcelable {
 public:
  CreateDBParcelable(uid_t uid = 0);
  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // CREATE_DB_PARCELABLE_HH_
