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

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>

#include "appinfo_db_handler.hh"
#include "create_db_handler.hh"
#include "db_type.hh"
#include "depinfo_db_handler.hh"
#include "mock/system_info_mock.h"
#include "mock/test_fixture.h"
#include "parcel_utils.hh"
#include "pkg_get_db_handler.hh"
#include "pkg_set_db_handler.hh"
#include "pkgmgr-info.h"
#include "pkgmgr_query_index.h"
#include "pkgmgrinfo_basic.h"
#include "server/pkgmgrinfo_internal.h"

#define TEST_PARSER_DB "test.pkgmgr_parser.db"
#define DB_VERSION_FILE "./pkg_db_version.txt"

namespace psd = pkgmgr_server::database;
namespace pc = pkgmgr_common;

class CreateParserDBHandlerMock : public psd::CreateDBHandler {
 public:
  CreateParserDBHandlerMock(uid_t uid, int pid)
      : psd::CreateDBHandler(uid, pid) {}

  MOCK_METHOD0(Connect, bool());
  MOCK_METHOD0(GetConnection,
               const std::vector<std::pair<tizen_base::Database, uid_t>>&());
};

class PkgSetDBHandlerMock : public psd::PkgSetDBHandler {
 public:
  PkgSetDBHandlerMock(uid_t uid, int pid) : psd::PkgSetDBHandler(uid, pid) {}

  MOCK_METHOD0(Connect, bool());
  MOCK_METHOD0(GetConnection,
               const std::vector<std::pair<tizen_base::Database, uid_t>>&());
};

class PkgGetDBHandlerMock : public psd::PkgGetDBHandler {
 public:
  PkgGetDBHandlerMock(uid_t uid, int pid) : psd::PkgGetDBHandler(uid, pid) {}

  MOCK_METHOD0(Connect, bool());
  MOCK_METHOD0(GetConnection,
               const std::vector<std::pair<tizen_base::Database, uid_t>>&());
};

class AppInfoDBHandlerMock : public psd::AppInfoDBHandler {
 public:
  AppInfoDBHandlerMock(uid_t uid, int pid) : psd::AppInfoDBHandler(uid, pid) {}

  MOCK_METHOD0(Connect, bool());
  MOCK_METHOD0(GetConnection,
               const std::vector<std::pair<tizen_base::Database, uid_t>>&());
};

class DepInfoGetDBHandlerMock : public psd::DepInfoGetDBHandler {
 public:
  DepInfoGetDBHandlerMock(uid_t uid, int pid)
      : psd::DepInfoGetDBHandler(uid, pid) {}

  MOCK_METHOD0(Connect, bool());
  MOCK_METHOD0(GetConnection,
               const std::vector<std::pair<tizen_base::Database, uid_t>>&());
};

class Mocks : public ::testing::NiceMock<SystemInfoMock> {};

class ParserDBHandlerTest : public TestFixture {
 public:
  ParserDBHandlerTest() : TestFixture(std::make_unique<Mocks>()) {}
  virtual ~ParserDBHandlerTest() {}

  virtual void SetUp() {
    tizen_base::Database db(TEST_PARSER_DB,
                            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE);
    db_handles_.emplace_back(std::move(db), 0);
    CreateParserDBHandlerMock create_db_handler(0, 0);

    EXPECT_CALL(create_db_handler, Connect())
        .Times(2)
        .WillRepeatedly(testing::Return(true));
    EXPECT_CALL(create_db_handler, GetConnection())
        .Times(2)
        .WillRepeatedly(testing::ReturnRef(db_handles_));
    EXPECT_CALL(GetMock<SystemInfoMock>(),
                system_info_get_platform_int(testing::_, testing::_))
        .WillRepeatedly(
            testing::DoAll(testing::SetArgPointee<1>(120), testing::Return(0)));
    MakeVersionFile();
    pkgmgr_server::internal::SetEnableUnitTest(true);
    ASSERT_EQ(create_db_handler.Execute(), 0);
    pkgmgr_server::internal::SetEnableUnitTest(false);
  }

  virtual void TearDown() {
    db_handles_.clear();
    ASSERT_EQ(remove(TEST_PARSER_DB), 0);
    std::string journal_path(TEST_PARSER_DB);
    journal_path += "-journal";
    ASSERT_EQ(remove(journal_path.c_str()), 0);
    ASSERT_EQ(remove(DB_VERSION_FILE), 0);
  }

 private:
  void MakeVersionFile() {
    std::ofstream ofs(DB_VERSION_FILE);
    ofs << "30005";
  }

 protected:
  std::vector<std::pair<tizen_base::Database, uid_t>> db_handles_;
};

TEST_F(ParserDBHandlerTest, PkgSetDBHandlerTest_Install) {
  PkgSetDBHandlerMock pkg_set_db_handler(0, 0);
  pkg_set_db_handler.SetWriteType(pkgmgr_common::PkgWriteType::Insert);
  std::unique_ptr<package_x, decltype(pkgmgrinfo_basic_free_package)*> ptr(
      GetTestPackage("pkgA"), pkgmgrinfo_basic_free_package);
  pkg_set_db_handler.SetPkgInfo(ptr.get());

  EXPECT_CALL(pkg_set_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(pkg_set_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  ASSERT_EQ(pkg_set_db_handler.Execute(), 0);
}

TEST_F(ParserDBHandlerTest, PkgSetDBHandlerTest_Update) {
  PkgSetDBHandlerMock pkg_set_db_handler(0, 0);
  pkg_set_db_handler.SetWriteType(pkgmgr_common::PkgWriteType::Update);
  std::unique_ptr<package_x, decltype(pkgmgrinfo_basic_free_package)*> ptr(
      GetUpdatedTestPackage("pkgA"), pkgmgrinfo_basic_free_package);
  pkg_set_db_handler.SetPkgInfo(ptr.get());

  EXPECT_CALL(pkg_set_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(pkg_set_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  ASSERT_EQ(pkg_set_db_handler.Execute(), 0);
}

TEST_F(ParserDBHandlerTest, PkgSetDBHandlerTest_Delete) {
  std::string pkgid = "pkgA";
  PkgSetDBHandlerMock pkg_set_db_handler(0, 0);

  pkg_set_db_handler.SetWriteType(pkgmgr_common::PkgWriteType::Delete);
  std::unique_ptr<package_x, decltype(pkgmgrinfo_basic_free_package)*> ptr(
      GetTestPackage(pkgid), pkgmgrinfo_basic_free_package);
  pkg_set_db_handler.SetPkgInfo(ptr.get());

  EXPECT_CALL(pkg_set_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(pkg_set_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  ASSERT_EQ(pkg_set_db_handler.Execute(), 0);

  pkgmgrinfo_pkginfo_filter_h filter;

  ASSERT_EQ(pkgmgrinfo_pkginfo_filter_create(&filter), PMINFO_R_OK);
  std::unique_ptr<pkgmgrinfo_filter_x,
                  decltype(pkgmgrinfo_pkginfo_filter_destroy)*>
      filter_ptr(reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
                 pkgmgrinfo_pkginfo_filter_destroy);
  ASSERT_EQ(pkgmgrinfo_pkginfo_filter_add_string(
                filter, PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid.c_str()),
            PMINFO_R_OK);
  ASSERT_EQ(pkgmgrinfo_pkginfo_filter_add_bool(
                filter, PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false),
            PMINFO_R_OK);

  PkgGetDBHandlerMock pkg_get_db_handler(0, 0);
  pkg_get_db_handler.SetFilter(filter_ptr.get());
  pkg_get_db_handler.SetLocale("test_lang");

  EXPECT_CALL(pkg_get_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(pkg_get_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  ASSERT_EQ(pkg_get_db_handler.Execute(), PMINFO_R_ENOENT);
}

TEST_F(ParserDBHandlerTest, PkgGetDBHandlerTest) {
  std::string pkgid = "pkgA";
  PkgSetDBHandlerMock pkg_set_db_handler(0, 0);
  pkg_set_db_handler.SetWriteType(pkgmgr_common::PkgWriteType::Insert);
  std::unique_ptr<package_x, decltype(pkgmgrinfo_basic_free_package)*> ptr(
      GetTestPackage(pkgid), pkgmgrinfo_basic_free_package);
  pkg_set_db_handler.SetPkgInfo(ptr.get());

  EXPECT_CALL(pkg_set_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(pkg_set_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  ASSERT_EQ(pkg_set_db_handler.Execute(), 0);

  pkgmgrinfo_pkginfo_filter_h filter;

  ASSERT_EQ(pkgmgrinfo_pkginfo_filter_create(&filter), PMINFO_R_OK);
  std::unique_ptr<pkgmgrinfo_filter_x,
                  decltype(pkgmgrinfo_pkginfo_filter_destroy)*>
      filter_ptr(reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
                 pkgmgrinfo_pkginfo_filter_destroy);
  ASSERT_EQ(pkgmgrinfo_pkginfo_filter_add_string(
                filter, PMINFO_PKGINFO_PROP_PACKAGE_ID, pkgid.c_str()),
            PMINFO_R_OK);
  ASSERT_EQ(pkgmgrinfo_pkginfo_filter_add_bool(
                filter, PMINFO_PKGINFO_PROP_PACKAGE_DISABLE, false),
            PMINFO_R_OK);

  PkgGetDBHandlerMock pkg_get_db_handler(0, 0);
  pkg_get_db_handler.SetFilter(filter_ptr.get());
  pkg_get_db_handler.SetLocale("test_lang");

  EXPECT_CALL(pkg_get_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(pkg_get_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  ASSERT_EQ(pkg_get_db_handler.Execute(), 0);

  auto lpkginfo_list = pkg_get_db_handler.GetPkgHandle();
  ASSERT_EQ(lpkginfo_list.size(), 1);

  auto test_pkginfo = GetTestPackage(pkgid);
  std::vector<std::shared_ptr<package_x>> rpkginfo_list;
  rpkginfo_list.emplace_back(test_pkginfo, pkgmgrinfo_basic_free_package);

  ASSERT_EQ(IsEqualPackagesInfo(lpkginfo_list, rpkginfo_list), true);
}

TEST_F(ParserDBHandlerTest, AppInfoDBHandlerTest) {
  PkgSetDBHandlerMock pkg_set_db_handler(0, 0);
  pkg_set_db_handler.SetWriteType(pkgmgr_common::PkgWriteType::Insert);
  std::unique_ptr<package_x, decltype(pkgmgrinfo_basic_free_package)*> ptr(
      GetTestPackage("test_package"), pkgmgrinfo_basic_free_package);
  pkg_set_db_handler.SetPkgInfo(ptr.get());

  EXPECT_CALL(pkg_set_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(pkg_set_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  ASSERT_EQ(pkg_set_db_handler.Execute(), 0);

  pkgmgrinfo_appinfo_filter_h filter;
  std::string appid = "test_app1";

  ASSERT_EQ(pkgmgrinfo_appinfo_filter_create(&filter), PMINFO_R_OK);
  std::unique_ptr<pkgmgrinfo_filter_x,
                  decltype(pkgmgrinfo_appinfo_filter_destroy)*>
      filter_ptr(reinterpret_cast<pkgmgrinfo_filter_x*>(filter),
                 pkgmgrinfo_appinfo_filter_destroy);
  ASSERT_EQ(pkgmgrinfo_appinfo_filter_add_string(
                filter, PMINFO_APPINFO_PROP_APP_ID, appid.c_str()),
            PMINFO_R_OK);
  ASSERT_EQ(pkgmgrinfo_appinfo_filter_add_bool(
                filter, PMINFO_APPINFO_PROP_APP_DISABLE, false),
            PMINFO_R_OK);

  AppInfoDBHandlerMock appinfo_db_handler(0, 0);
  appinfo_db_handler.SetFilter(filter_ptr.get());

  EXPECT_CALL(appinfo_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(appinfo_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  appinfo_db_handler.SetLocale("test_lang");
  ASSERT_EQ(appinfo_db_handler.Execute(), 0);

  auto lappinfo_list = appinfo_db_handler.DetachAppHandle();
  ASSERT_EQ(lappinfo_list.size(), 1);

  auto test_appinfo = GetTestApplication(appid);
  std::vector<std::shared_ptr<application_x>> rappinfo_list;
  rappinfo_list.emplace_back(test_appinfo, pkgmgrinfo_basic_free_application);

  ASSERT_EQ(IsEqualApplicationsInfo(lappinfo_list, rappinfo_list), true);
}

TEST_F(ParserDBHandlerTest, DepInfoDBHandlerTest) {
  PkgSetDBHandlerMock pkg_set_db_handler(0, 0);
  pkg_set_db_handler.SetWriteType(pkgmgr_common::PkgWriteType::Insert);
  std::unique_ptr<package_x, decltype(pkgmgrinfo_basic_free_package)*> ptr(
      GetTestPackage("test_package"), pkgmgrinfo_basic_free_package);
  pkg_set_db_handler.SetPkgInfo(ptr.get());

  EXPECT_CALL(pkg_set_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(pkg_set_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  ASSERT_EQ(pkg_set_db_handler.Execute(), 0);

  DepInfoGetDBHandlerMock depinfo_get_db_handler(0, 0);
  depinfo_get_db_handler.SetPkgID("depends_on_pkgid");
  EXPECT_CALL(depinfo_get_db_handler, Connect())
      .WillOnce(testing::Return(true));
  EXPECT_CALL(depinfo_get_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  ASSERT_EQ(depinfo_get_db_handler.Execute(), 0);

  auto depinfo_from_db = depinfo_get_db_handler.GetDependencyList();
  ASSERT_EQ(depinfo_from_db.size(), 1);

  std::vector<dependency_x*> depinfo_list;
  depinfo_list.emplace_back(GetTestDepInfo("test_package"));

  EXPECT_TRUE(IsEqualDepInfo(depinfo_list, depinfo_from_db));
}
