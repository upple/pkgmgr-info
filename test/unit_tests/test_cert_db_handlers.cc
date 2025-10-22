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

#include "cert_get_db_handler.hh"
#include "cert_set_db_handler.hh"
#include "create_db_handler.hh"
#include "db_type.hh"
#include "parcel_utils.hh"
#include "pkgmgr-info.h"
#include "pkgmgrinfo_basic.h"
#include "server/pkgmgrinfo_internal.h"

#define TEST_CERT_DB "test.pkgmgr_cert.db"
#define DB_VERSION_FILE "./pkg_db_version.txt"

namespace psd = pkgmgr_server::database;

class CreateCertDBHandlerMock : public psd::CreateDBHandler {
 public:
  CreateCertDBHandlerMock(uid_t uid, int pid)
      : psd::CreateDBHandler(uid, pid) {}

  MOCK_METHOD0(Connect, bool());
  MOCK_METHOD0(GetConnection,
               const std::vector<std::pair<tizen_base::Database, uid_t>>&());
};

class CertSetDBHandlerMock : public psd::CertSetDBHandler {
 public:
  CertSetDBHandlerMock(uid_t uid, int pid) : psd::CertSetDBHandler(uid, pid) {}

  MOCK_METHOD0(Connect, bool());
  MOCK_METHOD0(GetConnection,
               const std::vector<std::pair<tizen_base::Database, uid_t>>&());
};

class CertGetDBHandlerMock : public psd::CertGetDBHandler {
 public:
  CertGetDBHandlerMock(uid_t uid, int pid) : psd::CertGetDBHandler(uid, pid) {}

  MOCK_METHOD0(Connect, bool());
  MOCK_METHOD0(GetConnection,
               const std::vector<std::pair<tizen_base::Database, uid_t>>&());
};

class CertDBHandlerTest : public ::testing::Test {
 public:
  virtual void SetUp() {
    tizen_base::Database db(TEST_CERT_DB,
                            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE);
    db_handles_.emplace_back(std::move(db), 0);
    CreateCertDBHandlerMock create_db_handler(0, 0);

    EXPECT_CALL(create_db_handler, Connect())
        .Times(2)
        .WillRepeatedly(testing::Return(true));
    EXPECT_CALL(create_db_handler, GetConnection())
        .Times(2)
        .WillRepeatedly(testing::ReturnRef(db_handles_));

    MakeVersionFile();
    pkgmgr_server::internal::SetEnableUnitTest(true);
    ASSERT_EQ(create_db_handler.Execute(), 0);
    pkgmgr_server::internal::SetEnableUnitTest(false);
  }

  virtual void TearDown() {
    db_handles_.clear();
    ASSERT_EQ(remove(TEST_CERT_DB), 0);
    std::string journal_path(TEST_CERT_DB);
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

TEST_F(CertDBHandlerTest, CertDBHandlerTest) {
  CertSetDBHandlerMock cert_set_db_handler(0, 0);
  std::unique_ptr<pkgmgr_certinfo_x,
                  decltype(pkgmgrinfo_destroy_certinfo_set_handle)*>
      ptr(GetTestCertificate(), pkgmgrinfo_destroy_certinfo_set_handle);
  cert_set_db_handler.SetCertHandle(ptr.get());

  EXPECT_CALL(cert_set_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(cert_set_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  ASSERT_EQ(cert_set_db_handler.Execute(), 0);

  CertGetDBHandlerMock cert_get_db_handler(0, 0);
  EXPECT_CALL(cert_get_db_handler, Connect()).WillOnce(testing::Return(true));
  EXPECT_CALL(cert_get_db_handler, GetConnection())
      .WillOnce(testing::ReturnRef(db_handles_));
  cert_get_db_handler.SetPkgID("test_pkgid");
  ASSERT_EQ(cert_get_db_handler.Execute(), PMINFO_R_OK);

  auto certinfo_from_db = cert_get_db_handler.GetCertHandle();
  ASSERT_EQ(IsEqualCertInfo(ptr.get(), certinfo_from_db), true);
}
