#ifndef __PKGMGRINFO_EXTENSION_H__
#define __PKGMGRINFO_EXTENSION_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <parcel.h>

#include "pkgmgrinfo_type.h"

int pkgmgrinfo_pkginfo_to_parcel(pkgmgrinfo_pkginfo_h handle, parcel_h* parcel);
int pkgmgrinfo_appinfo_to_parcel(pkgmgrinfo_appinfo_h handle, parcel_h* parcel);
int pkgmgrinfo_pkginfo_from_parcel(parcel_h parcel, pkgmgrinfo_pkginfo_h* handle);
int pkgmgrinfo_appinfo_from_parcel(parcel_h parcel, pkgmgrinfo_appinfo_h* handle);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif