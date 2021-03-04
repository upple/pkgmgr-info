/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the License);
 * you may not use this file except in compliance with the License.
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
#include "depinfo_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

DepInfoParcelable::DepInfoParcelable()
    : AbstractParcelable(0, ParcelableType::DepInfo),
        pkgid_("") {}

DepInfoParcelable::DepInfoParcelable(
    std::vector<dependency_x *>&& dependency_list)
    : AbstractParcelable(0, ParcelableType::DepInfo),
        pkgid_(""),
        dependency_list_(std::move(dependency_list)) {}

DepInfoParcelable::DepInfoParcelable(const std::string& pkgid)
    : AbstractParcelable(0, ParcelableType::DepInfo),
        pkgid_(pkgid) {}


const std::vector<dependency_x *>& DepInfoParcelable::GetDependencyInfo() {
  return dependency_list_;
}

const std::string& DepInfoParcelable::GetPkgID() {
  return pkgid_;
}

void DepInfoParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);
  WriteString(parcel, pkgid_.c_str());
  WriteInt(parcel, dependency_list_.size());

  for (auto dependency : dependency_list_) {
    WriteDependency(parcel, dependency);
  }
}

void DepInfoParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  int len = 0;
  char *pkgid;
  AbstractParcelable::ReadFromParcel(parcel);
  ReadString(parcel, &pkgid);
  pkgid_ = std::string(pkgid);
  ReadInt(parcel, &len);

  for (int i = 0; i < len ; ++i) {
    dependency_list_.emplace_back(ReadDependency(parcel));
  }
}

void DepInfoParcelable::WriteDependency(tizen_base::Parcel* parcel,
    dependency_x *dependency) const {
  WriteString(parcel, dependency->pkgid);
  WriteString(parcel, dependency->depends_on);
  WriteString(parcel, dependency->type);
  WriteString(parcel, dependency->required_version);
}

dependency_x *DepInfoParcelable::ReadDependency(tizen_base::Parcel* parcel) {
  dependency_x* dep =
        reinterpret_cast<dependency_x*>(calloc(1, sizeof(dependency_x)));
  ReadString(parcel, &dep->pkgid);
  ReadString(parcel, &dep->depends_on);
  ReadString(parcel, &dep->type);
  ReadString(parcel, &dep->required_version);

  return dep;
}

std::unique_ptr<AbstractParcelable> DepInfoParcelable::Factory::CreateParcel() {
  return nullptr;
}

}  // namespace parcel
}  // namespace pkgmgr_common
