#ifndef QUERY_PARCELABLE_HH_
#define QUERY_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API QueryParcelable : public AbstractParcelable {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcelable> CreateParcel();
  };

  QueryParcelable() = default;
  QueryParcelable(uid_t uid, std::string query);
  const std::string& GetQuery();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  std::string query_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // QUERY_PARCELABLE_HH_
