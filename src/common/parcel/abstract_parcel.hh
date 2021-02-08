#ifndef ABSTRACT_PARCEL_HH_
#define ABSTRACT_PARCEL_HH_

#include<memory>
#include<vector>

#include "request_type.hh"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API AbstractParcel {
 public:
  class EXPORT_API IFactory {
   public:
    virtual std::unique_ptr<AbstractParcel> CreateParcel() = 0;
  };
  const std::vector<unsigned char>& Serialize();
  virtual std::unique_ptr<AbstractParcel> Deserialize(std::vector<unsigned char> data);
  uid_t GetUid();
  void SetUid(uid_t uid);
  ReqType GetReqType();

 protected:
  bool ReadString();
  bool ReadInt();
  bool WriteString(const char* str);
  bool WriteInt(int i);

  std::vector<unsigned char> data_;

 private:
  unsigned int reader_ = 0;
  uid_t uid_;
  ReqType req_type_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // ABSTRACT_PARCEL_HH_
