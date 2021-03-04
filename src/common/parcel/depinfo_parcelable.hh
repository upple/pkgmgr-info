#ifndef DEPINFO_PARCELABLE_HH_
#define DEPINFO_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_basic.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API DepInfoParcelable : public AbstractParcelable {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcelable> CreateParcel();
  };

  DepInfoParcelable();
  DepInfoParcelable(std::vector<dependency_x *>&& dependency_list);
  DepInfoParcelable(const std::string& pkgid);
  const std::vector<dependency_x *>& GetDependencyInfo();
  const std::string& GetPkgID();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  void WriteDependency(tizen_base::Parcel* parcel,
      dependency_x *dependency) const;
  dependency_x *ReadDependency(tizen_base::Parcel* parcel);

  std::string pkgid_;
  std::vector<dependency_x *> dependency_list_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // DEPINFO_PARCELABLE_HH_
