/*
 * Copyright (c) 2018 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact: Junghyun Yeon <jungh.yeon@samsung.com>,
 * Sangyoon Jang <s89.jang@samsung.com>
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
 *
 */

#define _GNU_SOURCE

#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>

#include <tzplatform_config.h>

#include "pkgmgr-info.h"
#include "pkgmgr_parser_db.h"

#ifndef OWNER_ROOT
#define OWNER_ROOT 0
#endif
#ifndef GLOBAL_USER
#define GLOBAL_USER tzplatform_getuid(TZ_SYS_GLOBALAPP_USER)
#endif

static int _remove_file(const char *path)
{
	if (!path)
		return 0;

	if (access(path, F_OK) != 0)
		return 0;

	return remove(path);
}

static int _remove_db(uid_t uid)
{
	char *cert_db;
	char *parser_db;
	char journal_path[PATH_MAX];

	parser_db = getUserPkgParserDBPathUID(uid);
	if (!parser_db) {
		printf("Failed to get parser db path\n");
		return -1;
	}

	if (_remove_file(parser_db) != 0) {
		printf("Failed to remove parser db[%s]\n", parser_db);
		free(parser_db);
		return -1;
	}

	snprintf(journal_path, sizeof(journal_path), "%s-journal", parser_db);
	free(parser_db);
	if (_remove_file(journal_path) != 0) {
		printf("Failed to remove journal[%s]\n", journal_path);
		return -1;
	}

	if (uid != OWNER_ROOT && uid != GLOBAL_USER)
		return 0;

	cert_db = getUserPkgCertDBPath();
	if (!cert_db) {
		printf("Failed to get cet db path\n");
		return -1;
	}

	if (_remove_file(cert_db) != 0) {
		printf("Failed to remove parser db[%s]\n", cert_db);
		free(cert_db);
		return -1;
	}

	snprintf(journal_path, sizeof(journal_path), "%s-journal", cert_db);
	free(cert_db);
	if (_remove_file(journal_path) != 0) {
		printf("Failed to remove journal[%s]\n", journal_path);
		return -1;
	}

	return 0;
}

int main(int argc, char *argv[])
{
	int uid;
	int ret = 0;

	if ((int)getuid() > OWNER_ROOT) {
		printf("This cmd is not allowed for regular user\n");
		return -1;
	}

	if (argc == 1) {
		printf("argument should be provided\n");
		return -1;
	}

	uid = atoi(argv[1]);
	ret = _remove_db((uid_t)uid);
	if (ret != 0)
		printf("failed to remove database for uid[%d]\n", uid);

	ret = pkgmgr_parser_initialize_parser_db((uid_t)uid);
	if (ret != 0) {
		printf("failed to create parser db for uid [%d], err[%d]\n", uid, ret);
		return -1;

	}

	if (uid == 0) {
		ret = pkgmgr_parser_initialize_cert_db();
		if (ret != 0) {
			printf("failed to create cert db for uid [%d], err[%d]\n", uid, ret);
			return -1;
		}
	}

	return 0;
}
