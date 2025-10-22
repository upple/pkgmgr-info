#ifndef DEPINFO_PARCELABLE_HH_
#define DEPINFO_PARCELABLE_HH_

#include <vector>

#include "abstract_parcelable.hh"
#include "pkgmgrinfo_basic.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API DepInfoParcelable : public AbstractParcelable {
 public:
  DepInfoParcelable();
  DepInfoParcelable(int ret, std::vector<dependency_x*>&& dependency_list,
                    bool auto_release = true);
  DepInfoParcelable(const std::string& pkgid);
  ~DepInfoParcelable();
  const std::vector<dependency_x*>& GetDependencyInfo();
  std::vector<dependency_x*> ExtractDependencyInfo();
  const std::string& GetPkgID();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  void WriteDependency(tizen_base::Parcel* parcel,
                       dependency_x* dependency) const;
  dependency_x* ReadDependency(tizen_base::Parcel* parcel);

  std::string pkgid_;
  std::vector<dependency_x*> dependency_list_;
  bool auto_release_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // DEPINFO_PARCELABLE_HH_
