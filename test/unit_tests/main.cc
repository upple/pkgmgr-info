// Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
// Use of this source code is governed by a apache 2.0 license that can be
// found in the LICENSE file.

#include <gtest/gtest.h>
#include <gmock/gmock.h>

int main(int argc, char** argv) {
  int ret = -1;
  try {
    testing::InitGoogleTest(&argc, argv);
  } catch(...) {
    std::cout << "Exception occurred" << std::endl;
  }

  try {
    ret = RUN_ALL_TESTS();
  } catch (const ::testing::internal::GoogleTestFailureException& e) {
    ret = -1;
    std::cout << "GoogleTestFailureException was thrown:" << e.what()
              << std::endl;
  }

  return ret;
}
