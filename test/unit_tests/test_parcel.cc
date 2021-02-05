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

#include <gtest/gtest.h>

#include <cstdio>

#include "common/parcel/abstract_parcel.hh"
#include "common/parcel/appctrlprivinfo_parcel.hh"
#include "common/parcel/appinfo_parcel.hh"
#include "common/parcel/certinfo_parcel.hh"
#include "common/parcel/datactrlinfo_parcel.hh"
#include "common/parcel/filter_parcel.hh"
#include "common/parcel/pkginfo_parcel.hh"
#include "common/parcel/string_parcel.hh"

namespace pp = pkgmgr_common::parcel;

class ParcelTest : public ::testing::Test {
 public:
  virtual void SetUp() {
  }

  virtual void TearDown() {
  }
};

TEST_F(ParcelTest, PkgInfoParcel) {
  pp::PkgInfoParcel parcel;
  parcel.SetUid(10);
  EXPECT_EQ(parcel.GetUid(), 10);
}
