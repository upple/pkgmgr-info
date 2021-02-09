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
    virtual std::unique_ptr<AbstractParcel> CreateParcel(std::vector<unsigned char> data) = 0;
  };

  AbstractParcel() : uid_(0), req_type_(ReqType::GET_APP_INFO) {}
  AbstractParcel(const unsigned char* buf, unsigned int size);

  virtual ~AbstractParcel();
  virtual const std::vector<unsigned char>& Serialize() = 0;
  uid_t GetUid();
  void SetUid(uid_t uid);
  ReqType GetReqType();

 protected:
  char* ReadString();
  int ReadInt();
  bool ReadParcelRaw(const unsigned char **buf, unsigned int *size);
  void Write(const unsigned char* buf, unsigned int size);
  void WriteString(const char* str);
  void WriteInt(int i);
  void WriteParcel(std::unique_ptr<AbstractParcel> parcel);

  std::vector<unsigned char> data_;

 private:
  unsigned int reader_ = 0;
  uid_t uid_;
  ReqType req_type_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // ABSTRACT_PARCEL_HH_
