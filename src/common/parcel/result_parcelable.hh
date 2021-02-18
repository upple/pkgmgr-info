#ifndef RESULT_PARCELABLE_HH_
#define RESULT_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <string>
#include <vector>

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API ResultParcelable : public AbstractParcelable {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcelable> CreateParcel();
  };

  ResultParcelable();
  ResultParcelable(std::vector<std::vector<std::string>>&& results);

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

  const std::vector<std::vector<std::string>>& GetResult();
  unsigned int GetRaw();
  unsigned int GetCol();

 private:
  unsigned int row_;
  unsigned int col_;
  std::vector<std::vector<std::string>> results_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // RESULT_PARCELABLE_HH_
