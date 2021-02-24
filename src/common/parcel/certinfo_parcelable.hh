#ifndef CERTINFO_PARCELABLE_HH_
#define CERTINFO_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <string>
#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CertInfoParcelable : public AbstractParcelable {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcelable> CreateParcel();
  };

  CertInfoParcelable();
  CertInfoParcelable(uid_t uid, std::string pkgid);
  CertInfoParcelable(uid_t uid, pkgmgr_certinfo_x *cert_info);
  CertInfoParcelable(uid_t uid,
      pkgmgr_certinfo_x *cert_info, std::string pkgid);
  ~CertInfoParcelable();
  const pkgmgr_certinfo_x *GetCertInfo();
  const std::string& GetPkgId();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  bool WriteCertInfo(tizen_base::Parcel* parcel) const;
  bool WritePkgId(tizen_base::Parcel* parcel) const;
  void ReadCertInfo(tizen_base::Parcel* parcel);
  void ReadPkgId(tizen_base::Parcel* parcel);

  pkgmgr_certinfo_x *cert_info_;
  std::string pkgid_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // CERTINFO_PARCELABLE_HH_
