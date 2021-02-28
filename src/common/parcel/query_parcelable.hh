#ifndef QUERY_PARCELABLE_HH_
#define QUERY_PARCELABLE_HH_

#include "abstract_parcelable.hh"
#include "abstract_db_handler.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

using namespace pkgmgr_common::database;

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

class EXPORT_API QueryParcelable : public AbstractParcelable {
 public:
  class EXPORT_API Factory : IFactory {
   public:
    std::unique_ptr<AbstractParcelable> CreateParcel();
  };

  QueryParcelable();
  QueryParcelable(uid_t uid, std::string query, AbstractDBHandler::DBType db_type, AbstractDBHandler::OperationType op_type);
  QueryParcelable(uid_t uid, std::vector<std::string> query, AbstractDBHandler::DBType db_type, AbstractDBHandler::OperationType op_type);
  const std::vector<std::string>& GetQueries();
  AbstractDBHandler::DBType GetDBType();
  AbstractDBHandler::OperationType GetOpType();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  std::vector<std::string> queries_;
  AbstractDBHandler::DBType db_type_;
  AbstractDBHandler::OperationType op_type_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // QUERY_PARCELABLE_HH_
