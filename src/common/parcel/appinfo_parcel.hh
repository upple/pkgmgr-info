#ifndef APPINFO_PARCEL_HH_
#define APPINFO_PARCEL_HH_

#include "abstract_parcel.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AppInfoParcel : public AbstractParcel {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcel> CreateParcel();
  };

  AppInfoParcel() = default;
  AppInfoParcel(const unsigned char* buf, unsigned int size);
  AppInfoParcel(std::vector<application_x *>&& app_list);
  const std::vector<application_x *> GetAppInfo();
  const std::vector<unsigned char>& Serialize() override;
  static std::unique_ptr<AppInfoParcel> Create(
      const unsigned char* buf, unsigned int size);

 private:
  void WriteLabel(GList* label);
  void WriteIcon(GList* icon);
  void WriteImage(GList* image);
  void WriteCategory(GList* category);
  void WriteMetadata(GList* metadata);
  void WritePermission(GList* permission);
  void WriteLaunchConditions(GList* launchconditions);
  void WriteNotification(GList* notification);
  void WriteDatashare(GList* datashare);
  void WriteDatacontrol(GList* datacontrol);
  void WriteBackgroundCategory(GList* backgroundcategory);
  void WriteAppcontrol(GList* appcontrol);
  void WriteSplashscreens(GList* splashscreens);
  bool WriteApplication(application_x *application);
  void ReadLabel(GList** list);
  void ReadIcon(GList** list);
  void ReadImage(GList** list);
  void ReadCategory(GList** list);
  void ReadMetadata(GList** list);
  void ReadPermission(GList** list);
  void ReadLaunchConditions(GList** list);
  void ReadNotification(GList** list);
  void ReadDatashare(GList** list);
  void ReadDatacontrol(GList** list);
  void ReadBackgroundCategory(GList** list);
  void ReadAppcontrol(GList** list);
  void ReadSplashscreens(GList** list);
  application_x *ReadApplication();

  std::vector<application_x *> app_list_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // APPINFO_PARCEL_HH_
