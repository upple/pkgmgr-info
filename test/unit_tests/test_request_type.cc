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

#include <request_type.hh>

#include <cstdio>
#include <iostream>
#include <tuple>

namespace pc = pkgmgr_common;

class RequestTypeTest : public ::testing::Test {
 public:
  virtual void SetUp() {}

  virtual void TearDown() {}
};

TEST_F(RequestTypeTest, GetAppInfoTypeTest) {
  pc::ReqType type = pc::ReqType::GET_APP_INFO;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "GET_APP_INFO"), 0);
}

TEST_F(RequestTypeTest, GetPkgInfoTypeTest) {
  pc::ReqType type = pc::ReqType::GET_PKG_INFO;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "GET_PKG_INFO"), 0);
}

TEST_F(RequestTypeTest, SetPkgInfoTypeTest) {
  pc::ReqType type = pc::ReqType::SET_PKG_INFO;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "SET_PKG_INFO"), 0);
}

TEST_F(RequestTypeTest, SetCertInfoTypeTest) {
  pc::ReqType type = pc::ReqType::SET_CERT_INFO;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "SET_CERT_INFO"), 0);
}

TEST_F(RequestTypeTest, GetCertInfoTypeTest) {
  pc::ReqType type = pc::ReqType::GET_CERT_INFO;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "GET_CERT_INFO"), 0);
}

TEST_F(RequestTypeTest, GetPkgDepInfoTypeTest) {
  pc::ReqType type = pc::ReqType::GET_PKG_DEP_INFO;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "GET_PKG_DEP_INFO"), 0);
}

TEST_F(RequestTypeTest, GetQueryTypeTest) {
  pc::ReqType type = pc::ReqType::READ_QUERY;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "READ_QUERY"), 0);
}

TEST_F(RequestTypeTest, SetQueryTypeTest) {
  pc::ReqType type = pc::ReqType::WRITE_QUERY;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "WRITE_QUERY"), 0);
}

TEST_F(RequestTypeTest, CommandTypeTest) {
  pc::ReqType type = pc::ReqType::COMMAND;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "COMMAND"), 0);
}

TEST_F(RequestTypeTest, NoneTypeTest) {
  pc::ReqType type = pc::ReqType::REQ_TYPE_NONE;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "ERROR_REQ_TYPE"), 0);
}

TEST_F(RequestTypeTest, MaxTypeTest) {
  pc::ReqType type = pc::ReqType::MAX;
  EXPECT_EQ(strcmp(ReqTypeToString(type), "ERROR_REQ_TYPE"), 0);
}
