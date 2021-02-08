#ifndef APPCTRLPRIVINFO_PARCEL_HH_
#define APPCTRLPRIVINFO_PARCEL_HH_

#include "abstract_parcel.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AppCtrlPrivInfoParcel : public AbstractParcel {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcel> CreateParcel();
  };
  bool SetAppCtrlPrivQuery(std::string app_id);
  std::string GetQueryAppID();
  bool SetResult(std::string app_control, std::string privilege);
  std::vector<std::string> GetResultAppControl();
  std::unique_ptr<AbstractParcel> Deserialize(std::vector<unsigned char> data);
  virtual const std::vector<unsigned char>& Serialize() override;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // APPCTRLPRIVINFO_PARCEL_HH_
