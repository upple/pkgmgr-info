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

#ifndef TEST_UNIT_TESTS_MOCK_SYSTEM_INFO_MOCK_H_
#define TEST_UNIT_TESTS_MOCK_SYSTEM_INFO_MOCK_H_

#include <system_info.h>
#include <gmock/gmock.h>

#include "module_mock.h"

class SystemInfoMock : public virtual ModuleMock {
 public:
  virtual ~SystemInfoMock() {}

  MOCK_METHOD2(system_info_get_platform_int,
      int(const char*, int*));
};

#endif  // TEST_UNIT_TESTS_MOCK_SYSTEM_INFO_MOCK_H_
