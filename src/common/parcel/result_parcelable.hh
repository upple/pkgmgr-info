#ifndef RESULT_PARCELABLE_HH_
#define RESULT_PARCELABLE_HH_

#include "abstract_parcelable.hh"

#include <vector>
#include <tuple>

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

template <typename... Args>
class EXPORT_API ResultParcelable : public AbstractParcelable {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcelable> CreateParcel();
  };

  ResultParcelable() = default;
  ResultParcelable(std::vector<std::tuple<Args...>>&& args);
  ~ResultParcelable();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

  template<typename T, typename... SubArgs>
  void WriteArgs(tizen_base::Parcel* parcel, const T& t, const SubArgs&... arg) const;
  void WriteArgs(tizen_base::Parcel* parcel) const;

  template<typename T, typename... SubArgs>
  void ReadArgs(tizen_base::Parcel* parcel, T* t, SubArgs*... args);
  void ReadArgs(tizen_base::Parcel* parcel);

  const std::vector<std::tuple<Args...>>& GetResult();

 private:
  void WriteArg(tizen_base::Parcel* parcel, const char *str) const;
  void WriteArg(tizen_base::Parcel* parcel, int n) const;
  void ReadArg(tizen_base::Parcel* parcel, char **str);
  void ReadArg(tizen_base::Parcel* parcel, int* n);

  std::vector<std::tuple<Args...>> args_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // RESULT_PARCELABLE_HH_
