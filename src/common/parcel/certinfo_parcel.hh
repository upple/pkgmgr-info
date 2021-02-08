#ifndef CERTINFO_PARCEL_HH_
#define CERTINFO_PARCEL_HH_

#include "abstract_parcel.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CertInfoParcel : public AbstractParcel {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcel> CreateParcel();
  };
  std::unique_ptr<pkgmgr_certinfo_x> GetCertInfo();
  bool SetCertInfo(std::unique_ptr<pkgmgr_certinfo_x> certinfo);
  std::unique_ptr<AbstractParcel> Deserialize(std::vector<unsigned char> data);
  const std::vector<unsigned char>& Serialize() override;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // CERTINFO_PARCEL_HH_
