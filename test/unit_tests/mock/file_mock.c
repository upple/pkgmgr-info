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

#include "file_mock.h"

#include <stdio.h>
#include <stdbool.h>

extern FILE *__real_fopen(const char *filename, const char *modes);
extern FILE *__real_fopen64(const char *filename, const char *modes);
extern char *__real_fgets(char *s, int n, FILE * stream);
extern int __real_fclose(FILE *stream);

static bool flag_ = false;

void fopen_mock_setup(bool flag) {
  flag_ = flag;
}

FILE* __wrap_fopen(const char *filename, const char *modes) {
  if (!flag_)
    return __real_fopen(filename, modes);

  return (FILE *)1;
}

FILE* __wrap_fopen64(const char *filename, const char *modes) {
  if (!flag_)
    return __real_fopen64(filename, modes);

  return (FILE *)1;
}

char * __wrap_fgets(char *s, int n, FILE *stream) {
  if (!flag_)
    return __real_fgets(s, n, stream);

  char buf[1024] = "30005";
  printf("wrap_fopen called\n");
  snprintf(s, n, "%s", buf);

  return s;
}

int __wrap_fclose(FILE *stream) {
  if (!flag_)
    return __real_fclose(stream);

  return 0;
}
