### Description
# Communication modules for pkg-mgr client lib and server process
# By Youmin Ha <youmin.ha@samsung.com>

cmake_minimum_required(VERSION 2.8.12)
set(CMAKE_ALLOW_LOOSE_LOOP_CONSTRUCTS true)

### Define tizen version for db version
if(DEFINED TIZEN_MAJOR_VER)
	ADD_DEFINITIONS("-DTIZEN_MAJOR_VER=\"${TIZEN_MAJOR_VER}\"")
else()
	message("TIZEN_MAJOR_VER is not defined. set it to 0")
	ADD_DEFINITIONS("-DTIZEN_MAJOR_VER=\"0\"")
endif()

if(DEFINED TIZEN_MINOR_VER)
	ADD_DEFINITIONS("-DTIZEN_MINOR_VER=\"${TIZEN_MINOR_VER}\"")
else()
	message("TIZEN_MINOR_VER is not defined. set it to 0")
	ADD_DEFINITIONS("-DTIZEN_MINOR_VER=\"0\"")
endif()

if(DEFINED TIZEN_PATCH_VER)
	ADD_DEFINITIONS("-DTIZEN_PATCH_VER=\"${TIZEN_PATCH_VER}\"")
else()
	message("TIZEN_PATCH_VER is not defined. set it to 0")
	ADD_DEFINITIONS("-DTIZEN_PATCH_VER=\"${TIZEN_PATCH_VER}\"")
endif()

### Set current binary dir to be included (for generated *.h files)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

### Build modules

# This library is for installer backend
AUX_SOURCE_DIRECTORY(src PARSER_SRCS)
ADD_LIBRARY(${TARGET_LIB_PKGMGR_PARSER} SHARED ${PARSER_SRCS})

APPLY_PKG_CONFIG(${TARGET_LIB_PKGMGR_PARSER} PUBLIC
  BUNDLE_DEPS
  CAPI_SYSTEM_INFO_DEPS
  DLOG_DEPS
  GIO_DEPS
  GLIB_DEPS
  LIBSMACK_DEPS
  LIBXML_DEPS
  PARCEL_DEPS
  VCONF_DEPS
)

set_target_properties(${TARGET_LIB_PKGMGR_PARSER} PROPERTIES SOVERSION ${MAJORVER})
set_target_properties(${TARGET_LIB_PKGMGR_PARSER} PROPERTIES VERSION ${FULLVER})
set_target_properties(${TARGET_LIB_PKGMGR_PARSER} PROPERTIES
    COMPILE_FLAGS "-fpic -Wno-deprecated-declarations")

### Create pc file
configure_file(pkgmgr-parser.pc.in ${CMAKE_CURRENT_BINARY_DIR}/pkgmgr-parser.pc @ONLY)
configure_file(manifest.xsd.in manifest.xsd @ONLY)
configure_file(xml.xsd.in xml.xsd @ONLY)

## Install
INSTALL(TARGETS pkgmgr_parser DESTINATION ${LIB_INSTALL_DIR} COMPONENT RuntimeLibraries)
INSTALL(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/ DESTINATION include/pkgmgr)
INSTALL(FILES ${CMAKE_CURRENT_BINARY_DIR}/pkgmgr-parser.pc DESTINATION ${LIB_INSTALL_DIR}/pkgconfig)
INSTALL(FILES ${CMAKE_CURRENT_BINARY_DIR}/manifest.xsd DESTINATION ${SYSCONFDIR}/package-manager/preload/)
INSTALL(FILES ${CMAKE_CURRENT_BINARY_DIR}/xml.xsd DESTINATION ${SYSCONFDIR}/package-manager/preload/)
