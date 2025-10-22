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

#ifndef SERVER_REQUEST_HANDLER_REQUEST_HANDLER_DIRECT_ACCESS_H_
#define SERVER_REQUEST_HANDLER_REQUEST_HANDLER_DIRECT_ACCESS_H_

#ifdef __cplusplus
extern "C" {
#endif

void *_request_handler_direct_access(int req_type, unsigned char *data,
                                     int size, const char *locale);

#ifdef __cplusplus
}
#endif
#endif /* SERVER_REQUEST_HANDLER_REQUEST_HANDLER_DIRECT_ACCESS_H_ */
