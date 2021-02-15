#ifndef ABSTRACT_PARCELABLE_HH_
#define ABSTRACT_PARCELABLE_HH_

#include<memory>
#include<vector>

#include<parcel.hh>

#include "request_type.hh"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

enum ParcelableType {
  Unknown = -1,
  AppCtrlPrivInfo,
  AppInfo,
  CertInfo,
  DataCtrlInfo,
  Filter,
  PkgInfo,
  String,
};

class EXPORT_API AbstractParcelable : public tizen_base::Parcelable {
 public:
  class EXPORT_API IFactory {
   public:
    virtual std::unique_ptr<AbstractParcelable> CreateParcel(std::vector<unsigned char> data) = 0;
  };

  AbstractParcelable() : uid_(0), type_(ParcelableType::Unknown) {}
  AbstractParcelable(uid_t uid, ParcelableType type) : uid_(uid), type_(type) {}

  virtual ~AbstractParcelable();
  uid_t GetUid();
  void SetUid(uid_t uid);
  ParcelableType GetType();

 protected:
  bool ReadString(tizen_base::Parcel* parcel, char **val);
  bool ReadInt(tizen_base::Parcel* parcel, int *val);
  void WriteString(tizen_base::Parcel* parcel, const char* str) const;
  void WriteInt(tizen_base::Parcel* parcel, int i) const;

 private:
  uid_t uid_;
  ParcelableType type_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // ABSTRACT_PARCELABLE_HH_
