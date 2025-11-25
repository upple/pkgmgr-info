/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd.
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

#ifndef TEST_UNIT_TESTS_MOCK_DB_HANDLER_MOCKS_H_
#define TEST_UNIT_TESTS_MOCK_DB_HANDLER_MOCKS_H_

#include "appinfo_db_handler.hh"
#include "cert_get_db_handler.hh"
#include "cert_set_db_handler.hh"
#include "create_db_handler.hh"
#include "depinfo_db_handler.hh"
#include "pkg_get_db_handler.hh"
#include "pkg_set_db_handler.hh"
#include "query_handler.hh"

namespace psd = pkgmgr_server::database;

class AppInfoDBHandlerMock : public psd::AppInfoDBHandler {
 public:
  AppInfoDBHandlerMock(uid_t uid, int pid) : psd::AppInfoDBHandler(uid, pid) {}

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

class CertSetDBHandlerMock : public psd::CertSetDBHandler {
 public:
  CertSetDBHandlerMock(uid_t uid, int pid) : psd::CertSetDBHandler(uid, pid) {}

  MOCK_METHOD0(Connect, bool());
  MOCK_METHOD0(GetConnection,
               const std::vector<std::pair<tizen_base::Database, uid_t>>&());
};

class CreateDBHandlerMock : public psd::CreateDBHandler {
 public:
  CreateDBHandlerMock(uid_t uid, int pid) : psd::CreateDBHandler(uid, pid) {}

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

class PkgGetDBHandlerMock : public psd::PkgGetDBHandler {
 public:
  PkgGetDBHandlerMock(uid_t uid, int pid) : psd::PkgGetDBHandler(uid, pid) {}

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

class QueryHandlerMock : public psd::QueryHandler {
 public:
  QueryHandlerMock(uid_t uid, int pid) : psd::QueryHandler(uid, pid) {}

  MOCK_METHOD0(Connect, bool());
  MOCK_METHOD0(GetConnection,
               const std::vector<std::pair<tizen_base::Database, uid_t>>&());
};

#endif  // TEST_UNIT_TESTS_MOCK_DB_HANDLER_MOCKS_H_
