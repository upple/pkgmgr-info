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
#include "pkgmgrinfo_debug.h"

#include "abstract_parcelable.hh"
#include "appctrlprivinfo_parcelable.hh"
#include "appinfo_parcelable.hh"
#include "certinfo_parcelable.hh"
#include "datactrlinfo_parcelable.hh"
#include "filter_parcelable.hh"
#include "pkginfo_parcelable.hh"
#include "string_parcelable.hh"

namespace pkgmgr_common {
namespace parcel {

ParcelableFactory::ParcelableFactory() {}
ParcelableFactory::~ParcelableFactory() {}

ParcelableFactory& ParcelableFactory::GetInst() {
  static ParcelableFactory instance;
  return instance;
}

std::unique_ptr<AbstractParcelable> ParcelableFactory::CreateParcel(unsigned char* data,
    int size) {
  return nullptr;
}

}  // namespace parcel
}  // namespace pkgmgr_common
