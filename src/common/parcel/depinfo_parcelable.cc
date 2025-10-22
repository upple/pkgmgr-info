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

#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

DepInfoParcelable::DepInfoParcelable()
    : AbstractParcelable(0, ParcelableType::DepInfo),
      pkgid_(""),
      auto_release_(true) {}

DepInfoParcelable::DepInfoParcelable(
    int ret, std::vector<dependency_x*>&& dependency_list, bool auto_release)
    : AbstractParcelable(0, ParcelableType::DepInfo, ret),
      pkgid_(""),
      dependency_list_(std::move(dependency_list)),
      auto_release_(auto_release) {}

DepInfoParcelable::DepInfoParcelable(const std::string& pkgid)
    : AbstractParcelable(0, ParcelableType::DepInfo),
      pkgid_(pkgid),
      auto_release_(true) {}

DepInfoParcelable::~DepInfoParcelable() {
  if (!auto_release_) return;

  for (auto dep : dependency_list_) pkgmgrinfo_basic_free_dependency(dep);
}

const std::vector<dependency_x*>& DepInfoParcelable::GetDependencyInfo() {
  return dependency_list_;
}

std::vector<dependency_x*> DepInfoParcelable::ExtractDependencyInfo() {
  return std::move(dependency_list_);
}

const std::string& DepInfoParcelable::GetPkgID() { return pkgid_; }

void DepInfoParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);
  parcel->WriteString(pkgid_);
  WriteInt(parcel, dependency_list_.size());

  for (auto dependency : dependency_list_) WriteDependency(parcel, dependency);
}

void DepInfoParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  int len = 0;

  AbstractParcelable::ReadFromParcel(parcel);
  pkgid_ = parcel->ReadString();
  ReadInt(parcel, &len);

  for (int i = 0; i < len; ++i)
    dependency_list_.emplace_back(ReadDependency(parcel));
}

void DepInfoParcelable::WriteDependency(tizen_base::Parcel* parcel,
                                        dependency_x* dependency) const {
  WriteString(parcel, dependency->pkgid);
  WriteString(parcel, dependency->depends_on);
  WriteString(parcel, dependency->type);
  WriteString(parcel, dependency->required_version);
}

dependency_x* DepInfoParcelable::ReadDependency(tizen_base::Parcel* parcel) {
  dependency_x* dep =
      reinterpret_cast<dependency_x*>(calloc(1, sizeof(dependency_x)));
  if (!dep) {
    _LOGE("Out of memory");
    return nullptr;
  }
  ReadString(parcel, &dep->pkgid);
  ReadString(parcel, &dep->depends_on);
  ReadString(parcel, &dep->type);
  ReadString(parcel, &dep->required_version);

  return dep;
}

}  // namespace parcel
}  // namespace pkgmgr_common
