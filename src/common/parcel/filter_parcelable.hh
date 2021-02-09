#ifndef FILTER_PARCELABLE_HH_
#define FILTER_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API FilterParcelable : public AbstractParcelable {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcelable> CreateParcel();
  };
  std::unique_ptr<pkgmgrinfo_filter_x> GetFilter();
  bool SetFilter(std::unique_ptr<pkgmgrinfo_filter_x> filter);
  std::unique_ptr<AbstractParcelable> Deserialize(std::vector<unsigned char> data);

  virtual void WriteToParcel(tizen_base::Parcel* parcel) const {
    parcel->WriteString("test");
    parcel->WriteUInt32(32);
  }

  virtual void ReadFromParcel(tizen_base::Parcel* parcel) {
    std::string a = parcel->ReadString();
    unsigned int b;
    parcel->ReadUInt32(&b);
  }
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // FILTER_PARCELABLE_HH_
