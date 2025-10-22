#ifndef CERTINFO_PARCELABLE_HH_
#define CERTINFO_PARCELABLE_HH_

#include <string>
#include <vector>

#include "abstract_parcelable.hh"
#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API CertInfoParcelable : public AbstractParcelable {
 public:
  CertInfoParcelable();
  CertInfoParcelable(uid_t uid, std::string pkgid);
  CertInfoParcelable(uid_t uid, pkgmgr_certinfo_x* cert_info,
                     bool auto_release = true);
  CertInfoParcelable(int ret, pkgmgr_certinfo_x* cert_info,
                     bool auto_release = true);
  CertInfoParcelable(uid_t uid, pkgmgr_certinfo_x* cert_info, std::string pkgid,
                     bool auto_release = true);
  ~CertInfoParcelable();
  const pkgmgr_certinfo_x* GetCertInfo();
  pkgmgr_certinfo_x* ExtractCertInfo();
  const std::string& GetPkgId();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  bool WriteCertInfo(tizen_base::Parcel* parcel) const;
  bool WritePkgId(tizen_base::Parcel* parcel) const;
  void ReadCertInfo(tizen_base::Parcel* parcel);
  void ReadPkgId(tizen_base::Parcel* parcel);

  pkgmgr_certinfo_x* cert_info_;
  std::string pkgid_;
  bool auto_release_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // CERTINFO_PARCELABLE_HH_
