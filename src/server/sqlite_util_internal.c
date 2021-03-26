// copyright

#define _GNU_SOURCE

#include <sqlite3.h>

#include "pkgmgrinfo_internal.h"

void _save_column_int(sqlite3_stmt *stmt, int idx, int *i)
{
	*i = sqlite3_column_int(stmt, idx);
}

inline void _save_column_str(sqlite3_stmt *stmt, int idx, char **str)
{
	const char *val;

	val = (const char *)sqlite3_column_text(stmt, idx);
	if (val)
		*str = strdup(val);
}
