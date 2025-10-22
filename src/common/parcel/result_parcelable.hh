#ifndef RESULT_PARCELABLE_HH_
#define RESULT_PARCELABLE_HH_

#include <string>
#include <vector>

#include "abstract_parcelable.hh"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

using StrArgs = std::vector<std::optional<std::string>>;

class EXPORT_API ResultParcelable : public AbstractParcelable {
 public:
  ResultParcelable();
  ResultParcelable(int ret, std::vector<StrArgs> results);

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

  const std::vector<StrArgs>& GetResult();
  unsigned int GetRow();
  unsigned int GetCol();

 private:
  unsigned int row_;
  unsigned int col_;
  std::vector<StrArgs> results_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // RESULT_PARCELABLE_HH_
