#ifndef FILTER_PARCELABLE_HH_
#define FILTER_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API FilterParcelable : public AbstractParcelable {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcelable> CreateParcel();
  };

  FilterParcelable() : uid_(0), filter_(nullptr), flag_(0) {}
  FilterParcelable(uid_t uid, pkgmgrinfo_filter_x *filter, int flag);
  ~FilterParcelable();
  const pkgmgrinfo_filter_x* GetFilter();
  int GetFlag();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  bool WriteFilter(tizen_base::Parcel* parcel, pkgmgrinfo_filter_x *filter) const;
  bool WritePkgmgrInfoNode(tizen_base::Parcel* parcel, pkgmgrinfo_node_x *node) const;
  bool WritePkgmgrInfoMetadataNode(tizen_base::Parcel* parcel, pkgmgrinfo_metadata_node_x *node) const;
  void ReadFilter(tizen_base::Parcel* parcel);
  pkgmgrinfo_node_x *ReadPkgmgrInfoNode(tizen_base::Parcel *parcel);
  pkgmgrinfo_metadata_node_x *ReadPkgmgrInfoMetadataNode(tizen_base::Parcel* parcel);

  uid_t uid_;
  pkgmgrinfo_filter_x *filter_;
  int flag_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // FILTER_PARCELABLE_HH_
