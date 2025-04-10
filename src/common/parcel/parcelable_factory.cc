/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "parcelable_factory.hh"

#include <parcel.hh>

#include "abstract_parcelable.hh"
#include "appinfo_parcelable.hh"
#include "certinfo_parcelable.hh"
#include "depinfo_parcelable.hh"
#include "filter_parcelable.hh"
#include "create_db_parcelable.hh"
#include "pkginfo_parcelable.hh"
#include "query_parcelable.hh"
#include "result_parcelable.hh"
#include "ro_appinfo_parcelable.hh"
#include "ro_pkginfo_parcelable.hh"
#include "command_parcelable.hh"

namespace pkgmgr_common {
namespace parcel {

ParcelableFactory::ParcelableFactory() {}
ParcelableFactory::~ParcelableFactory() {}

ParcelableFactory& ParcelableFactory::GetInst() {
  static ParcelableFactory instance;
  return instance;
}

std::unique_ptr<AbstractParcelable> ParcelableFactory::CreateParcel(
    unsigned char* data, size_t size, bool copy) {
  int tmp;
  std::unique_ptr<AbstractParcelable> res = nullptr;

  tizen_base::Parcel parcel(data, size, copy);
  parcel.ReadInt32(&tmp);
  parcel.ResetReader();
  ParcelableType type = static_cast<ParcelableType>(tmp);

  switch (type) {
    case ParcelableType::AppInfo:
      res = std::make_unique<AppInfoParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::CertInfo:
      res = std::make_unique<CertInfoParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::Filter:
      res = std::make_unique<FilterParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::PkgInfo:
      res = std::make_unique<PkgInfoParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::DepInfo:
      res = std::make_unique<DepInfoParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::Query:
      res = std::make_unique<QueryParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::Result:
      res = std::make_unique<ResultParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::Command:
      res = std::make_unique<CommandParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::CreateDB:
      res = std::make_unique<CreateDBParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::ROPkgInfo:
      res = std::make_unique<ROPkgInfoParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::ROAppInfo:
      res = std::make_unique<ROAppInfoParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    case ParcelableType::Unknown:
      res = std::make_unique<AbstractParcelable>();
      parcel.ReadParcelable(res.get());
      break;
    default:
      break;
  }
  return res;
}

}  // namespace parcel
}  // namespace pkgmgr_common
