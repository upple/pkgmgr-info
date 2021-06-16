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

#include <parcel.hh>

#include <cstdio>
#include <iostream>
#include <tuple>

#include "common/database/abstract_db_handler.hh"
#include "common/parcel/abstract_parcelable.hh"
#include "common/parcel/appinfo_parcelable.hh"
#include "common/parcel/certinfo_parcelable.hh"
#include "common/parcel/command_parcelable.hh"
#include "common/parcel/depinfo_parcelable.hh"
#include "common/parcel/filter_parcelable.hh"
#include "common/parcel/parcelable_factory.hh"
#include "common/parcel/pkginfo_parcelable.hh"
#include "common/parcel/query_parcelable.hh"
#include "common/parcel/result_parcelable.hh"

#include "pkgmgrinfo_basic.h"

#include "parcel_utils.hh"

namespace pp = pkgmgr_common::parcel;
namespace pcb = pkgmgr_common::database;

class AbstractParcelableTest : public pp::AbstractParcelable {
 public:
  AbstractParcelableTest(char *a, char *b, char *c)
      : AbstractParcelable(), a_(nullptr), b_(nullptr), c_(nullptr) {
    if (a) a_ = strdup(a);
    if (b) b_ = strdup(b);
    if (c) c_ = strdup(c);
  }

  AbstractParcelableTest()
      : AbstractParcelable(), a_(nullptr), b_(nullptr), c_(nullptr) {}

  ~AbstractParcelableTest() {
    if (a_) free(a_);
    if (b_) free(b_);
    if (c_) free(c_);
  }

  const char *GetA() const { return a_; }

  const char *GetB() const { return b_; }

  const char *GetC() const { return c_; }

  virtual void WriteToParcel(tizen_base::Parcel *parcel) const {
    WriteString(parcel, a_);
    WriteString(parcel, b_);
    WriteString(parcel, c_);
  }

  virtual void ReadFromParcel(tizen_base::Parcel *parcel) {
    ReadString(parcel, &a_);
    ReadString(parcel, &b_);
    ReadString(parcel, &c_);
  }

 private:
  char *a_;
  char *b_;
  char *c_;
};

class ParcelTest : public ::testing::Test {
 public:
  virtual void SetUp() {}

  virtual void TearDown() {}
};

TEST_F(ParcelTest, AbstractParcelableTest) {
  tizen_base::Parcel parcel;
  char *a = nullptr;
  char *b = const_cast<char *>("");
  char *c = const_cast<char *>("test_str");
  AbstractParcelableTest parcelableA(a, b, c);
  AbstractParcelableTest parcelableB;
  parcel.WriteParcelable(parcelableA);
  parcel.ReadParcelable(&parcelableB);

  EXPECT_EQ(parcelableB.GetA(), nullptr);
  EXPECT_STREQ(parcelableA.GetB(), parcelableB.GetB());
  EXPECT_STREQ(parcelableA.GetC(), parcelableB.GetC());
}

TEST_F(ParcelTest, AppInfoParcelable) {
  tizen_base::Parcel parcel;
  std::vector<application_x *> origin_applications;

  origin_applications.emplace_back(GetTestApplication("test_appid1"));
  origin_applications.emplace_back(GetTestApplication("test_appid2"));
  pp::AppInfoParcelable origin_parcelable(0, std::move(origin_applications));
  pp::AppInfoParcelable new_parcelable;
  parcel.WriteParcelable(origin_parcelable);
  parcel.ReadParcelable(&new_parcelable);

  EXPECT_TRUE(IsEqualApplications(origin_parcelable.GetAppInfo(),
                                  new_parcelable.GetAppInfo()));
}

TEST_F(ParcelTest, PkgInfoParcelable) {
  tizen_base::Parcel parcel;
  std::vector<package_x *> origin_packages;

  origin_packages.emplace_back(GetTestPackage("test_pkgid1"));
  origin_packages.emplace_back(GetTestPackage("test_pkgid2"));
  pp::PkgInfoParcelable origin_parcelable(0, std::move(origin_packages));
  pp::PkgInfoParcelable new_parcelable;
  parcel.WriteParcelable(origin_parcelable);
  parcel.ReadParcelable(&new_parcelable);

  EXPECT_TRUE(IsEqualPackages(origin_parcelable.GetPkgInfo(),
                              new_parcelable.GetPkgInfo()));
}

TEST_F(ParcelTest, FilterParcelable) {
  tizen_base::Parcel parcel;
  pkgmgrinfo_filter_x *filter = GetTestFilter();
  int flag = 0b101010;

  pp::FilterParcelable origin_parcelable(0, filter, flag);
  pp::FilterParcelable new_parcelable;
  parcel.WriteParcelable(origin_parcelable);
  parcel.ReadParcelable(&new_parcelable);

  EXPECT_TRUE(
      IsEqualFilter(origin_parcelable.GetFilter(), new_parcelable.GetFilter()));
  EXPECT_EQ(origin_parcelable.GetFlag(), new_parcelable.GetFlag());
}

TEST_F(ParcelTest, CertInfoParcelable) {
  tizen_base::Parcel parcel;
  pkgmgr_certinfo_x *certinfo = GetTestCertInfo();
  std::string test_str = "test_str";

  pp::CertInfoParcelable origin_parcelable(0, certinfo, test_str);
  pp::CertInfoParcelable new_parcelable;
  parcel.WriteParcelable(origin_parcelable);
  parcel.ReadParcelable(&new_parcelable);

  EXPECT_TRUE(IsEqualCertInfo(origin_parcelable.GetCertInfo(),
                              new_parcelable.GetCertInfo()));
  EXPECT_EQ(origin_parcelable.GetPkgId(), new_parcelable.GetPkgId());
}

TEST_F(ParcelTest, ResultParcelable) {
  tizen_base::Parcel parcel;
  std::vector<std::vector<const char*>> raw_result{
    {"a1", "a2"},
    {"b1", "b2"},
    {"c1", nullptr}
  };
  EXPECT_NE(raw_result.size(), 0);

  std::vector<pp::StrArgs> vt(raw_result.size());
  for (unsigned int i = 0; i < raw_result.size(); i++) {
    vt[i].resize(raw_result[i].size());
    for (unsigned int j = 0; j < raw_result[i].size(); j++) {
      if (raw_result[i][j])
        vt[i][j] = raw_result[i][j];
      else
        vt[i][j] = std::nullopt;
    }
  }

  pp::ResultParcelable origin_parcelable(0, std::move(vt));
  pp::ResultParcelable new_parcelable;
  parcel.WriteParcelable(origin_parcelable);
  parcel.ReadParcelable(&new_parcelable);

  EXPECT_EQ(origin_parcelable.GetRow(), new_parcelable.GetRow());
  EXPECT_EQ(origin_parcelable.GetCol(), new_parcelable.GetCol());
  EXPECT_EQ(origin_parcelable.GetResult(), new_parcelable.GetResult());
}

TEST_F(ParcelTest, QueryParcelable) {
  tizen_base::Parcel parcel;
  std::vector<std::pair<int, std::vector<const char*>>> query_args = {
    { 0, { "arg1", "arg2" } },
    { 1, { "arg1" } },
    { 2, { nullptr, "arg2" } }
  };

  pp::QueryParcelable origin_parcelable(0, std::move(query_args),
      pcb::AbstractDBHandler::DBType::DB_TYPE_FILE_PKGDB,
      pcb::AbstractDBHandler::OperationType::OPERATION_TYPE_READ);
  pp::QueryParcelable new_parcelable;
  parcel.WriteParcelable(origin_parcelable);
  parcel.ReadParcelable(&new_parcelable);

  auto origin_args = origin_parcelable.ExtractQueryArgs();
  auto new_args = new_parcelable.ExtractQueryArgs();

  EXPECT_EQ(origin_args, new_args);
  EXPECT_EQ(origin_parcelable.GetDBType(), new_parcelable.GetDBType());
  EXPECT_EQ(origin_parcelable.GetOpType(), new_parcelable.GetOpType());
}

TEST_F(ParcelTest, CommandParcelable) {
  tizen_base::Parcel parcel;

  pp::CommandParcelable origin_parcelable(0, RemoveCache);
  pp::CommandParcelable new_parcelable;
  parcel.WriteParcelable(origin_parcelable);
  parcel.ReadParcelable(&new_parcelable);

  EXPECT_EQ(origin_parcelable.GetCmd(), new_parcelable.GetCmd());
}

TEST_F(ParcelTest, DepInfoParcelable) {
  tizen_base::Parcel parcel;
  std::vector<dependency_x *> dependencies;
  dependencies.emplace_back(GetTestDepInfo("pkg1"));
  dependencies.emplace_back(GetTestDepInfo("pkg2"));
  dependencies.emplace_back(GetTestDepInfo("pkg3"));

  pp::DepInfoParcelable origin_parcelable(0, std::move(dependencies));
  pp::DepInfoParcelable new_parcelable;
  parcel.WriteParcelable(origin_parcelable);
  parcel.ReadParcelable(&new_parcelable);

  EXPECT_TRUE(IsEqualDepInfo(origin_parcelable.GetDependencyInfo(), new_parcelable.GetDependencyInfo()));
}

TEST_F(ParcelTest, ParcelableFactory) {
  tizen_base::Parcel parcel;
  std::unique_ptr<pp::AbstractParcelable> ptr;
  pp::AppInfoParcelable appinfo_parcelable;
  pp::CertInfoParcelable certinfo_parcelable;
  pp::FilterParcelable filter_parcelable;
  pp::PkgInfoParcelable pkginfo_parcelable;
  pp::QueryParcelable query_parcelable;
  pp::ResultParcelable result_parcelable;
  pp::CommandParcelable command_parcelable;
  pp::DepInfoParcelable depinfo_parcelable;

  parcel.WriteParcelable(appinfo_parcelable);
  ptr = pp::ParcelableFactory::GetInst().CreateParcel(&parcel.GetRaw()[0],
                                                      parcel.GetRaw().size());
  EXPECT_NE(ptr, nullptr);
  EXPECT_EQ(ptr->GetType(), pp::ParcelableType::AppInfo);
  parcel.Clear();

  parcel.WriteParcelable(certinfo_parcelable);
  ptr = pp::ParcelableFactory::GetInst().CreateParcel(&parcel.GetRaw()[0],
                                                      parcel.GetRaw().size());
  EXPECT_NE(ptr, nullptr);
  EXPECT_EQ(ptr->GetType(), pp::ParcelableType::CertInfo);
  parcel.Clear();

  parcel.WriteParcelable(filter_parcelable);
  ptr = pp::ParcelableFactory::GetInst().CreateParcel(&parcel.GetRaw()[0],
                                                      parcel.GetRaw().size());
  EXPECT_NE(ptr, nullptr);
  EXPECT_EQ(ptr->GetType(), pp::ParcelableType::Filter);
  parcel.Clear();

  parcel.WriteParcelable(pkginfo_parcelable);
  ptr = pp::ParcelableFactory::GetInst().CreateParcel(&parcel.GetRaw()[0],
                                                      parcel.GetRaw().size());
  EXPECT_NE(ptr, nullptr);
  EXPECT_EQ(ptr->GetType(), pp::ParcelableType::PkgInfo);
  parcel.Clear();

  parcel.WriteParcelable(query_parcelable);
  ptr = pp::ParcelableFactory::GetInst().CreateParcel(&parcel.GetRaw()[0],
                                                      parcel.GetRaw().size());
  EXPECT_NE(ptr, nullptr);
  EXPECT_EQ(ptr->GetType(), pp::ParcelableType::Query);
  parcel.Clear();

  parcel.WriteParcelable(result_parcelable);
  ptr = pp::ParcelableFactory::GetInst().CreateParcel(&parcel.GetRaw()[0],
                                                      parcel.GetRaw().size());
  EXPECT_NE(ptr, nullptr);
  EXPECT_EQ(ptr->GetType(), pp::ParcelableType::Result);
  parcel.Clear();

  parcel.WriteParcelable(command_parcelable);
  ptr = pp::ParcelableFactory::GetInst().CreateParcel(&parcel.GetRaw()[0],
                                                      parcel.GetRaw().size());
  EXPECT_NE(ptr, nullptr);
  EXPECT_EQ(ptr->GetType(), pp::ParcelableType::Command);
  parcel.Clear();

  parcel.WriteParcelable(depinfo_parcelable);
  ptr = pp::ParcelableFactory::GetInst().CreateParcel(&parcel.GetRaw()[0],
                                                      parcel.GetRaw().size());
  EXPECT_NE(ptr, nullptr);
  EXPECT_EQ(ptr->GetType(), pp::ParcelableType::DepInfo);
  parcel.Clear();
}
