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

#include "pkgmgrinfo_basic.h"

#include "parcel_utils.hh"

namespace pp = pkgmgr_common::parcel;

class ParcelTest : public ::testing::Test {
 public:
  virtual void SetUp() {
  }

  virtual void TearDown() {
  }
};

TEST_F(ParcelTest, AppInfoParcel) {
  std::vector<application_x *> origin_applications;

  origin_applications.emplace_back(GetTestApplication("test_appid1"));
  origin_applications.emplace_back(GetTestApplication("test_appid2"));
  std::unique_ptr<pp::AppInfoParcel> origin_parcel =
      std::make_unique<pp::AppInfoParcel>(std::move(origin_applications));
  EXPECT_NE(origin_parcel, nullptr);

  const std::vector<unsigned char> serialized = origin_parcel->Serialize();
  EXPECT_NE(serialized.size(), 0);

  auto new_parcel =
      pp::AppInfoParcel::Create(&serialized[0], serialized.size());
  EXPECT_NE(new_parcel, nullptr);

  std::vector<application_x *> new_applications = new_parcel->GetAppInfo();
  EXPECT_EQ(new_applications.size(), 2);
  origin_applications = origin_parcel->GetAppInfo();

  EXPECT_EQ(origin_applications.size(), new_applications.size());

  EXPECT_TRUE(IsEqualApplications(origin_applications, new_applications));
}

TEST_F(ParcelTest, PkgInfoParcel) {
  std::vector<package_x *> origin_packages;

  origin_packages.emplace_back(GetTestPackage("test_pkgid1"));
  origin_packages.emplace_back(GetTestPackage("test_pkgid2"));
  std::unique_ptr<pp::PkgInfoParcel> origin_parcel =
      std::make_unique<pp::PkgInfoParcel>(std::move(origin_packages));
  EXPECT_NE(origin_parcel, nullptr);

  const std::vector<unsigned char> serialized = origin_parcel->Serialize();
  EXPECT_NE(serialized.size(), 0);

  auto new_parcel =
      pp::PkgInfoParcel::Create(&serialized[0], serialized.size());
  EXPECT_NE(new_parcel, nullptr);

  std::vector<package_x *> new_packages = new_parcel->GetPkgInfo();
  EXPECT_EQ(new_packages.size(), 2);
  origin_packages = origin_parcel->GetPkgInfo();

  EXPECT_EQ(origin_packages.size(), new_packages.size());

  EXPECT_TRUE(IsEqualPackages(origin_packages, new_packages));
}
