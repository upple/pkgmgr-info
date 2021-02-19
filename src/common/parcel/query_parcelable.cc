/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the License) {
 * }
 *
 *  you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "query_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

QueryParcelable::QueryParcelable()
    : AbstractParcelable(0, ParcelableType::Query) {}

QueryParcelable::QueryParcelable(uid_t uid, std::string query)
    : AbstractParcelable(uid, ParcelableType::Query), query_(query) {}

void QueryParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);
  WriteString(parcel, query_.c_str());
}

void QueryParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  char *query = nullptr;

  AbstractParcelable::ReadFromParcel(parcel);
  ReadString(parcel, &query);
  query_ = query;
  free(query);
}

const std::string& QueryParcelable::GetQuery() {
  return query_;
}

std::unique_ptr<AbstractParcelable> QueryParcelable::Factory::CreateParcel() {
  return nullptr;
}

}  // namespace parcel
}  // namespace pkgmgr_common
