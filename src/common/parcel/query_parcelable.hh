#ifndef QUERY_PARCELABLE_HH_
#define QUERY_PARCELABLE_HH_

#include <optional>
#include <vector>

#include "abstract_parcelable.hh"
#include "db_type.hh"
#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

#ifndef EXPORT_API
#define EXPORT_API __attribute__((visibility("default")))
#endif

using StrArgs = std::vector<std::optional<std::string>>;
using QueryArgs = std::pair<int, StrArgs>;

class EXPORT_API QueryParcelable : public AbstractParcelable {
 public:
  QueryParcelable();
  QueryParcelable(uid_t uid,
                  const std::pair<int, std::vector<const char*>>& query_args,
                  DBType db_type, DBOperationType op_type);
  QueryParcelable(
      uid_t uid,
      const std::vector<std::pair<int, std::vector<const char*>>>& query_args,
      DBType db_type, DBOperationType op_type);
  std::vector<QueryArgs> ExtractQueryArgs();
  DBType GetDBType();
  DBOperationType GetOpType();

  void WriteToParcel(tizen_base::Parcel* parcel) const override;
  void ReadFromParcel(tizen_base::Parcel* parcel) override;

 private:
  QueryArgs CreateQueryArgs(
      const std::pair<int, std::vector<const char*>>& args);

  std::vector<QueryArgs> query_args_;
  DBType db_type_;
  DBOperationType op_type_;
};

}  // namespace parcel
}  // namespace pkgmgr_common

#endif  // QUERY_PARCELABLE_HH_
