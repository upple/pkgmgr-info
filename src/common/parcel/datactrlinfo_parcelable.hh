#ifndef DATACTRLINFO_PARCELABLE_HH_
#define DATACTRLINFO_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API DataCtrlInfoParcelable : public AbstractParcelable {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcelable> CreateParcel();
  };
  bool SetDataCtrlInfoQuery(std::string providerid, std::string type);
  std::string GetQueryProviderID();
  std::string GetQueryType();
  std::vector<std::string> GetResultDataCtrlInfo();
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

#endif  // DATACTRLINFO_PARCELABLE_HH_
