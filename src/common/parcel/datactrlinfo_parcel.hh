#ifndef DATACTRLINFO_PARCEL_HH_
#define DATACTRLINFO_PARCEL_HH_

#include "abstract_parcel.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API DataCtrlInfoParcel : public AbstractParcel {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcel> CreateParcel();
  };
  bool SetDataCtrlInfoQuery(std::string providerid, std::string type);
  std::string GetQueryProviderID();
  std::string GetQueryType();
  std::vector<std::string> GetResultDataCtrlInfo();
  std::unique_ptr<AbstractParcel> Deserialize(std::vector<unsigned char> data);
  const std::vector<unsigned char>& Serialize() override;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // DATACTRLINFO_PARCEL_HH_
