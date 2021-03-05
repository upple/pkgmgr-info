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
#include "result_parcelable.hh"

#include <vector>

namespace pkgmgr_common {
namespace parcel {

ResultParcelable::ResultParcelable()
    : AbstractParcelable(0, ParcelableType::Result), row_(0), col_(0) {}

ResultParcelable::ResultParcelable(int ret,
    std::vector<std::vector<std::string>>&& results)
        : AbstractParcelable(0, ParcelableType::Result, ret),
            results_(std::move(results)) {
  row_ = results_.size();
  if (row_ == 0) {
    col_ = 0;
    return;
  }

  col_ = results_[0].size();
  for (const auto& cols : results_) {
    if (col_ != cols.size()) {
      row_ = 0;
      col_ = 0;
      results_.clear();
      return;
    }
  }
}

void ResultParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);
  parcel->WriteUInt32(row_);
  parcel->WriteUInt32(col_);

  for (const auto& cols : results_) {
    for (const auto& str : cols)
      parcel->WriteString(str);
  }
}

void ResultParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  AbstractParcelable::ReadFromParcel(parcel);
  parcel->ReadUInt32(&row_);
  parcel->ReadUInt32(&col_);

  for (unsigned int i = 0; i < row_; ++i) {
    std::vector<std::string> vt;
    for (unsigned int j = 0; j < col_; ++j)
      vt.emplace_back(parcel->ReadString());

    results_.emplace_back(std::move(vt));
  }
}

const std::vector<std::vector<std::string>>& ResultParcelable::GetResult() {
  return results_;
}

unsigned int ResultParcelable::GetRaw() {
  return row_;
}

unsigned int ResultParcelable::GetCol() {
  return col_;
}

}  // namespace parcel
}  // namespace pkgmgr_common
