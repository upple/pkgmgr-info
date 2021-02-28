// copyright

#ifndef __PKGMGRINFO_INTERNAL_H__
#define __PKGMGRINFO_INTERNAL_H__

#include <errno.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>

#include "pkgmgrinfo_type.h"
#include "pkgmgr-info.h"
#ifdef __cplusplus
extern "C" {
#endif

// TODO: should we get sqlite handle as parameter??
int pkginfo_internal_filter_get_list(sqlite3 *db, pkgmgrinfo_pkginfo_filter_h filter, uid_t uid, const char *locale, GHashTable **list);
int appinfo_internal_filter_get_list(sqlite3 *db, pkgmgrinfo_appinfo_filter_h filter, uid_t uid, const char *locale, GHashTable **list);
int certinfo_internal_get(sqlite3 *db, const char *pkgid, uid_t uid, pkgmgrinfo_certinfo_h certinfo);
int certinfo_internal_set(sqlite3 *db, const char *pkgid, pkgmgrinfo_instcertinfo_h handle, uid_t uid);
int certinfo_internal_delete(sqlite3 *db, const char *pkgid);
int get_query_result(sqlite3 *db, const char *query, GList **list, int *row, int *col);
int execute_write_queries(sqlite3 *db, const char **queries, int len);
/** @} */
#ifdef __cplusplus
}
#endif
#endif				/* __PKGMGRINFO_INTERNAL_H__ */
/**
 * @}
 * @}
 */

