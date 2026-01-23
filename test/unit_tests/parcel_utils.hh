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

#include <memory>
#include <string>
#include <vector>

#include "pkgmgr_info_handle.hh"
#include "pkgmgrinfo_basic.h"
#include "pkgmgrinfo_private.h"

application_x* GetTestApplication(std::string appid);

bool IsEqualApplicationsStructure(
    const std::vector<std::shared_ptr<application_x>>& applicationsA,
    const std::vector<std::shared_ptr<application_x>>& applicationsB);

bool IsEqualApplicationsInfo(
    const std::vector<pkgmgr_common::AppInfoHandleView>& applicationsA,
    const std::vector<std::shared_ptr<application_x>>& applicationsB);

package_x* GetTestPackage(std::string pkgid);

package_x* GetUpdatedTestPackage(std::string pkgid);

bool IsEqualPackagesStructure(
    const std::vector<std::shared_ptr<package_x>>& packagesA,
    const std::vector<std::shared_ptr<package_x>>& packagesB);

bool IsEqualPackagesInfo(
    const std::vector<pkgmgr_common::PkgInfoHandleView>& packagesA,
    const std::vector<std::shared_ptr<package_x>>& packagesB);

pkgmgrinfo_filter_x* GetTestFilter();

bool IsEqualFilter(const pkgmgrinfo_filter_x* filterA,
                   const pkgmgrinfo_filter_x* filterB);

pkgmgr_certinfo_x* GetTestCertInfo();

bool IsEqualCertInfo(const pkgmgr_certinfo_x* certA,
                     const pkgmgr_certinfo_x* certB);

bool IsEqualCertInfoStructure(const pkgmgr_certinfo_x* certA,
                              const pkgmgr_certinfo_x* certB);

dependency_x* GetTestDepInfo(std::string pkgid);

bool IsEqualDepInfo(const std::vector<dependency_x*>& depA,
                    const std::vector<dependency_x*>& depB);

pkgmgr_certinfo_x* GetTestCertificate();
