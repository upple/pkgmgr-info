#ifndef ABSTRACT_PARCELABLE_HH_
#define ABSTRACT_PARCELABLE_HH_

#include <memory>
#include <optional>
#include <parcel.hh>
#include <vector>

#include "request_type.hh"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

enum ParcelableType {
  Unknown = -1,
  AppInfo,
  CertInfo,
  Filter,
  PkgInfo,
  DepInfo,
  Query,
  Result,
  Command,
  CreateDB,
  ROPkgInfo,
  ROAppInfo
};

class EXPORT_API AbstractParcelable : public tizen_base::Parcelable {
 public:
  AbstractParcelable();
  AbstractParcelable(uid_t uid, ParcelableType type, int ret = 0);

  virtual ~AbstractParcelable();
  uid_t GetUid() const;
  void SetUid(uid_t uid);
  ParcelableType GetType() const;
  int GetRequestResult() const;

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 protected:
  bool ReadString(tizen_base::Parcel* parcel, char** val);
  std::optional<std::string> ReadString(tizen_base::Parcel* parcel);
  bool ReadInt(tizen_base::Parcel* parcel, int* val);
  bool ReadBuffer(tizen_base::Parcel* parcel, void** buf, uint32_t* size);
  void WriteString(tizen_base::Parcel* parcel, const char* str) const;
  void WriteString(tizen_base::Parcel* parcel,
                   const std::optional<std::string>& str) const;
  void WriteInt(tizen_base::Parcel* parcel, int i) const;
  void WriteBuffer(tizen_base::Parcel* parcel, const void* buf,
                   uint32_t size) const;

 private:
  uid_t uid_;
  ParcelableType type_;
  int ret_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // ABSTRACT_PARCELABLE_HH_
