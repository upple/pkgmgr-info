#ifndef PKGINFO_PARCEL_HH_
#define PKGINFO_PARCEL_HH_

#include "abstract_parcel.hh"

#include <vector>

#include "pkgmgrinfo_basic.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API PkgInfoParcel : public AbstractParcel {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcel> CreateParcel();
  };

  PkgInfoParcel() = default;
  PkgInfoParcel(const unsigned char* buf, unsigned int size);
  PkgInfoParcel(std::vector<package_x *>&& pkg_list);
  const std::vector<package_x *> GetPkgInfo();
  const std::vector<unsigned char>& Serialize() override;
  static std::unique_ptr<PkgInfoParcel> Create(
      const unsigned char* buf, unsigned int size);

 private:
  void WriteIcon(GList* icon);
  void WriteLabel(GList* label);
  void WriteAuthor(GList* author);
  void WriteDescription(GList* description);
  void WriteLicense(GList* license);
  void WritePrivileges(GList* privileges);
  void WriteAppdefinedPrivileges(GList* appdefined_privileges);
  void WriteProvidesAppdefinedPrivileges(GList* provides_appdefined_privileges);
  void WriteApplication(GList* application);
  void WriteCompatibility(GList* compatibility);
  void WriteDeviceprofile(GList* deviceprofile);
  void WriteDependencies(GList* dependencies);
  void WritePlugin(GList* plugin);
  void WritePackage(package_x *package);
  void ReadIcon(GList** list);
  void ReadLabel(GList** list);
  void ReadAuthor(GList** list);
  void ReadDescription(GList** list);
  void ReadLicense(GList** list);
  void ReadPrivileges(GList** list);
  void ReadAppdefinedPrivileges(GList** list);
  void ReadProvidesAppdefinedPrivileges(GList** list);
  void ReadApplication(GList** list);
  void ReadCompatibility(GList** list);
  void ReadDeviceprofile(GList** list);
  void ReadDependencies(GList** list);
  void ReadPlugin(GList** list);
  package_x *ReadPackage();

  std::vector<package_x *> pkg_list_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // PKGINFO_PARCEL_HH_
