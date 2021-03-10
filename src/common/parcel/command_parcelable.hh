#ifndef COMMAND_PARCELABLE_HH_
#define COMMAND_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <string>
#include <vector>

enum CommandType {
  Unknown = -1,
  RemoveCache,
};

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CommandParcelable : public AbstractParcelable {
 public:
  CommandParcelable();
  CommandParcelable(uid_t uid, CommandType cmd);
  CommandType GetCmd();
  void SetCmd(CommandType cmd);
  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  uid_t uid_;
  CommandType cmd_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // COMMAND_PARCELABLE_HH_