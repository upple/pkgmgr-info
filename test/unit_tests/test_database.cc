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

#include <pkgmgrinfo_type.h>

#include <cstdio>

#include "common/database/abstract_db_handler.hh"
#include "common/database/appinfo_db_handler.hh"
#include "common/database/cache_db_handler.hh"
#include "common/database/cert_get_db_handler.hh"
#include "common/database/cert_set_db_handler.hh"
#include "common/database/pkg_get_db_handler.hh"
#include "common/database/pkg_set_db_handler.hh"
#include "common/database/query_handler.hh"

namespace pd = pkgmgr_common::database;

class DatabaseTest : public ::testing::Test {
 public:
  virtual void SetUp() {
  }

  virtual void TearDown() {
  }
};

TEST_F(DatabaseTest, AppInfoDBHandler) {
  pd::AppInfoDBHandler db_handler(0, 0);
  EXPECT_NE(db_handler.Execute(), PMINFO_R_OK);
}
