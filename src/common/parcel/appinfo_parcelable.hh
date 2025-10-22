#ifndef APPINFO_PARCELABLE_HH_
#define APPINFO_PARCELABLE_HH_

#include <vector>

#include "abstract_parcelable.hh"
#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AppInfoParcelable : public AbstractParcelable {
 public:
  AppInfoParcelable();
  AppInfoParcelable(int ret,
                    std::vector<std::shared_ptr<application_x>>&& app_list,
                    bool auto_release = true);
  ~AppInfoParcelable();
  const std::vector<std::shared_ptr<application_x>>& GetAppInfo();
  std::vector<std::shared_ptr<application_x>> ExtractAppInfo();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  void WriteLabel(tizen_base::Parcel* parcel, GList* label) const;
  void WriteIcon(tizen_base::Parcel* parcel, GList* icon) const;
  void WriteImage(tizen_base::Parcel* parcel, GList* image) const;
  void WriteCategory(tizen_base::Parcel* parcel, GList* category) const;
  void WriteMetadata(tizen_base::Parcel* parcel, GList* metadata) const;
  void WritePermission(tizen_base::Parcel* parcel, GList* permission) const;
  void WriteLaunchConditions(tizen_base::Parcel* parcel,
                             GList* launchconditions) const;
  void WriteNotification(tizen_base::Parcel* parcel, GList* notification) const;
  void WriteDatashare(tizen_base::Parcel* parcel, GList* datashare) const;
  void WriteDatacontrol(tizen_base::Parcel* parcel, GList* datacontrol) const;
  void WriteBackgroundCategory(tizen_base::Parcel* parcel,
                               GList* backgroundcategory) const;
  void WriteAppcontrol(tizen_base::Parcel* parcel, GList* appcontrol) const;
  void WriteSplashscreens(tizen_base::Parcel* parcel,
                          GList* splashscreens) const;
  void WriteResControl(tizen_base::Parcel* parcel, GList* splashscreens) const;
  bool WriteApplication(tizen_base::Parcel* parcel,
                        application_x* application) const;
  void ReadLabel(tizen_base::Parcel* parcel, GList** list);
  void ReadIcon(tizen_base::Parcel* parcel, GList** list);
  void ReadImage(tizen_base::Parcel* parcel, GList** list);
  void ReadCategory(tizen_base::Parcel* parcel, GList** list);
  void ReadMetadata(tizen_base::Parcel* parcel, GList** list);
  void ReadPermission(tizen_base::Parcel* parcel, GList** list);
  void ReadLaunchConditions(tizen_base::Parcel* parcel, GList** list);
  void ReadNotification(tizen_base::Parcel* parcel, GList** list);
  void ReadDatashare(tizen_base::Parcel* parcel, GList** list);
  void ReadDatacontrol(tizen_base::Parcel* parcel, GList** list);
  void ReadBackgroundCategory(tizen_base::Parcel* parcel, GList** list);
  void ReadAppcontrol(tizen_base::Parcel* parcel, GList** list);
  void ReadSplashscreens(tizen_base::Parcel* parcel, GList** list);
  void ReadResControl(tizen_base::Parcel* parcel, GList** list);
  application_x* ReadApplication(tizen_base::Parcel* parcel);

  std::vector<std::shared_ptr<application_x>> app_list_;
  bool auto_release_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // APPINFO_PARCELABLE_HH_
