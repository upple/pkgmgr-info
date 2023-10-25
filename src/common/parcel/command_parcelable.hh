#ifndef COMMAND_PARCELABLE_HH_
#define COMMAND_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <string>
#include <vector>

enum CommandType {
  Unknown = -1,
  RemoveCache,
  UpdatePendingCache
};

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CommandParcelable : public AbstractParcelable {
 public:
  CommandParcelable();
  CommandParcelable(uid_t uid, CommandType cmd, std::vector<std::string> args);
  CommandType GetCmd();
  const std::vector<std::string>& GetArgs();
  void SetCmd(CommandType cmd);
  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  uid_t uid_;
  CommandType cmd_;
  std::vector<std::string> args_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // COMMAND_PARCELABLE_HH_