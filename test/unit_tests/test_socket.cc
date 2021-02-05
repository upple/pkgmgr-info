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

#include "common/socket/abstract_socket.hh"
#include "common/socket/client_socket.hh"
#include "common/socket/data_socket.hh"
#include "common/socket/server_socket.hh"

namespace ps = pkgmgr_common::socket;

class SocketTest : public ::testing::Test {
 public:
  virtual void SetUp() {
  }

  virtual void TearDown() {
  }
};

TEST_F(SocketTest, ClientSocket) {
  ps::ClientSocket socket("test_path");
  EXPECT_EQ(socket.GetPath(), "test_path");
}
