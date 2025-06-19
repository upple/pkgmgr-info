/*
 * pkgmgrinfo_debug
 *
 * Copyright (c) 2000 - 2011 Samsung Electronics Co., Ltd. All rights reserved.
 *
  * Contact: junsuk. oh <junsuk77.oh@samsung.com>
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

#ifndef __PKGMGR_PARSER_DEBUG_H__
#define __PKGMGR_PARSER_DEBUG_H__

#include <dlog.h>

#define _LOGE(fmt, arg...) LOGE(fmt, ##arg)
#define _LOGI(fmt, arg...) LOGI(fmt, ##arg)
#define _LOGD(fmt, arg...) LOGD(fmt, ##arg)

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_PARSER"

#define ret_if(expr) do { \
	if (expr) { \
		_LOGE("(%s) ", #expr); \
		return; \
	} \
} while (0)

#define retm_if(expr, fmt, arg...) do { \
	if (expr) { \
		_LOGE("(%s) "fmt, #expr, ##arg); \
		return; \
	} \
} while (0)

#define retv_if(expr, val) do { \
	if (expr) { \
		_LOGE("(%s) ", #expr); \
		return (val); \
	} \
} while (0)

#define retvm_if(expr, val, fmt, arg...) do { \
	if (expr) { \
		_LOGE("(%s) "fmt, #expr, ##arg); \
		return (val); \
	} \
} while (0)

#define trym_if(expr, fmt, arg...) do { \
	if (expr) { \
		_LOGE("(%s) "fmt, #expr, ##arg); \
		goto catch; \
	} \
} while (0)

#define tryvm_if(expr, val, fmt, arg...) do { \
	if (expr) { \
		_LOGE("(%s) "fmt, #expr, ##arg); \
		val; \
		goto catch; \
	} \
} while (0)

#endif  /* __PKGMGR_PARSER_DEBUG_H__ */
