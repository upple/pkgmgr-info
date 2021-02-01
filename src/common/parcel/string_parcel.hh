#ifndef STRING_PARCEL_HH_
#define STRING_PARCEL_HH_

#include "abstract_parcel.hh"

#include <vector>

#include "../../src/pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API StringParcel : AbstractParcel {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcel> CreateParcel();
  };
  bool SetQuery(std::string query);
  bool SetString(std::string result);
  bool SetInt(int result);
  std::string GetString();
  int GetInt();
  std::unique_ptr<AbstractParcel> Deserialize(std::vector<unsigned char> data);
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // STRING_PARCEL_HH_
