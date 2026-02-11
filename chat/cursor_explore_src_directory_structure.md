# Explore src directory structure
_Exported on 2026. 2. 11. at 18시 57분 42초 GMT+9 from Cursor (2.4.31)_

---

**Cursor**


Exploring the directory structure and analyzing key source files.



Exploring subdirectories and reading key files to understand the structure:



Reading key files to understand the structure:



Reading more files to understand the structure:



Exploring filter checker structure and reading a few more key files:



Reading a few more files to complete the picture:



Compiling the directory structure and descriptions:



## Directory Structure Analysis

### **Root: `/src/`**

---

### **1. `/client/`** - Client-side library
**Purpose**: Client library for communicating with the pkgmgr-info server

- **`pkginfo_client.hh`** - Client class header. Handles socket communication, sends requests, receives responses. Supports CPU inheritance for performance.
- **`pkginfo_client.cc`** - Client implementation. Manages socket connections, request/response handling, and direct access mode.

---

### **2. `/common/`** - Shared code
**Purpose**: Shared utilities, data structures, and abstractions used by client and server

#### **Core Files:**
- **`request_type.hh/cc`** - Defines request types (GET_PKG_INFO, SET_PKG_INFO, GET_APP_INFO, etc.) and helper functions.
- **`db_type.hh`** - Database type enums (FILE_PKGDB, FILE_CERTDB, MEMORY_PKGDB) and operation types.
- **`exception.hh/cc`** - Exception handling classes.
- **`db_change_observer.hh/cc`** - Monitors database file changes using inotify, notifies listeners.
- **`system_locale.hh/cc`** - System locale management, monitors locale changes via vconf.
- **`ready_checker.hh/cc`** - Checks if server is ready via ready file.
- **`pkg_write_type.hh`** - Package write operation type definitions.

#### **`/common/pkgmgr_info_handle*`** - Package/App info handles
- **`pkgmgr_info_handle.hh/cc`** - Core handle classes for package and app info. Provides serialized data access with type-safe getters.
- **`pkgmgr_info_handle_container.hh/cc`** - Container for multiple handles, manages collections.
- **`pkgmgr_info_handle_writer.hh/cc`** - Writer for creating/serializing handle data.

#### **`/common/pkgmgrinfo_*.cc`** - Public API implementations
- **`pkgmgrinfo_basic.cc`** - Basic package info operations, memory management utilities.
- **`pkgmgrinfo_pkginfo.cc`** - Package information retrieval and manipulation APIs.
- **`pkgmgrinfo_appinfo.cc`** - Application information APIs (app listing, labels, datacontrol info).
- **`pkgmgrinfo_certinfo.cc`** - Certificate information APIs.
- **`pkgmgrinfo_updateinfo.cc`** - Update information APIs.
- **`pkgmgrinfo_archiveinfo.cc`** - Archive information APIs.
- **`pkgmgrinfo_plugininfo.cc`** - Plugin information APIs.
- **`pkgmgrinfo_storage_status.cc`** - Storage status APIs.
- **`pkgmgrinfo_getuid.cc`** - UID-related utilities.
- **`pkgmgrinfo_db.cc`** - Database initialization and management.
- **`pkgmgrinfo_private.cc`** - Private/internal APIs.

#### **`/common/parcel/`** - IPC serialization
**Purpose**: Parcelable classes for IPC communication between client and server

- **`abstract_parcelable.hh/cc`** - Base class for all parcelable objects, defines serialization interface.
- **`pkginfo_parcelable.hh/cc`** - Package info serialization.
- **`ro_pkginfo_parcelable.hh/cc`** - Read-only package info serialization.
- **`appinfo_parcelable.hh/cc`** - Application info serialization.
- **`ro_appinfo_parcelable.hh/cc`** - Read-only app info serialization.
- **`certinfo_parcelable.hh/cc`** - Certificate info serialization.
- **`depinfo_parcelable.hh/cc`** - Dependency info serialization.
- **`query_parcelable.hh/cc`** - SQL query serialization.
- **`filter_parcelable.hh/cc`** - Filter criteria serialization.
- **`command_parcelable.hh/cc`** - Command request serialization.
- **`create_db_parcelable.hh/cc`** - Database creation request serialization.
- **`result_parcelable.hh/cc`** - Result/response serialization.
- **`parcelable_factory.hh/cc`** - Factory for creating parcelable objects from types.

#### **`/common/filter_checker/`** - Filtering system
**Purpose**: Filter checkers for packages and applications

- **`filter_checker_provider.hh/cc`** - Factory/provider for filter checkers, manages checker instances.
- **`filter_checker_list.hh`** - List of filter checker IDs/types.
- **`pkg_filter_checker_base.hh`** - Base interface for package filter checkers.
- **`app_filter_checker_base.hh`** - Base interface for application filter checkers.

**`/common/filter_checker/pkg_filter_checker/`** - Package filters (36 files)
- Filters: `default`, `pkgid`, `pkgtype`, `version`, `system`, `disable`, `read_only`, `privilege`, `author_name`, `author_email`, `author_href`, `pkg_size`, `install_location`, `installed_storage`, `removable`, `preload`, `update`, `support_disable`, `support_light_user`, `check_storage`, `app_setting`, `nodisplay`, `restype`.

**`/common/filter_checker/app_filter_checker/`** - Application filters (30 files)
- Filters: `default`, `appid`, `pkgid`, `type`, `category`, `mime`, `uri`, `icon`, `exec`, `component`, `storage`, `check_storage`, `support_mode`, `support_disable`, `support_light_user`, `task_manage`, `ui_gadget`, `nodisplay`, `onboot`, `auto_restart`, `hw_acceleration`, `launch_condition`, `screen_reader`, `operation`, `app_disable`, `pkg_disable`, `res_control_res_type`, `multiple`.

#### **`/common/socket/`** - Socket communication
**Purpose**: Socket abstraction for client-server communication

- **`abstract_socket.hh/cc`** - Base socket class with common functionality.
- **`server_socket.hh/cc`** - Server-side socket (bind, listen, accept).
- **`client_socket.hh/cc`** - Client-side socket (connect, send, receive).
- **`data_socket.hh/cc`** - Data socket wrapper for existing file descriptors.
- **`socket_activator.hh/cc`** - Socket activation utilities (systemd-style).

#### **`/common/shared_memory/`** - Shared memory
**Purpose**: Shared memory for efficient data sharing

- **`shm_config.hh/cc`** - Shared memory configuration, status enums, error handling.
- **`shm_reader.hh/cc`** - Base shared memory reader class.
- **`shm_pkg_reader.hh/cc`** - Package info shared memory reader.
- **`shm_app_reader.hh/cc`** - Application info shared memory reader.

---

### **3. `/server/`** - Server daemon
**Purpose**: Main server process handling client requests

#### **Core Server Files:**
- **`main.cc`** - Server entry point, initializes daemon, sets up event loop.
- **`runner.hh/cc`** - Main server runner, manages worker threads, handles locale/DB change events, queues requests.
- **`daemonizer.hh/cc`** - Daemonization (fork, setsid, OOM score adjustment, capabilities).
- **`worker_thread.hh/cc`** - Worker thread pool, processes queued requests, privilege checking.
- **`pkg_request.hh/cc`** - Request wrapper, receives data from socket, extracts request info.
- **`request_handler_factory.hh/cc`** - Factory creating request handlers by request type.
- **`shared_object.hh`** - Shared object utilities.

#### **`/server/request_handler/`** - Request handlers
**Purpose**: Handlers for different request types

- **`abstract_request_handler.hh/cc`** - Base handler interface.
- **`get_pkginfo_request_handler.hh/cc`** - GET_PKG_INFO handler.
- **`get_appinfo_request_handler.hh/cc`** - GET_APP_INFO handler.
- **`get_cert_request_handler.hh/cc`** - GET_CERT_INFO handler.
- **`get_depinfo_request_handler.hh/cc`** - GET_PKG_DEP_INFO handler.
- **`set_pkginfo_request_handler.hh/cc`** - SET_PKG_INFO handler.
- **`set_cert_request_handler.hh/cc`** - SET_CERT_INFO handler.
- **`query_request_handler.hh/cc`** - READ_QUERY/WRITE_QUERY handler.
- **`command_request_handler.hh/cc`** - COMMAND handler.
- **`create_db_request_handler.hh/cc`** - CREATE_DB handler.
- **`create_cache_request_handler.hh/cc`** - CREATE_CACHE handler.
- **`remove_all_cache_request_handler.hh/cc`** - REMOVE_ALL_CACHE handler.
- **`request_handler_direct_access.h/cc`** - Direct access mode handler (bypasses server).

#### **`/server/database/`** - Database operations
**Purpose**: Database handlers for SQLite operations

- **`abstract_db_handler.hh/cc`** - Base database handler with common DB operations.
- **`db_handle_provider.hh/cc`** - Provides database handles (file/memory DBs).
- **`query_handler.hh/cc`** - Generic query execution handler.
- **`pkg_get_db_handler.hh/cc`** - Package retrieval from database.
- **`pkg_set_db_handler.hh/cc`** - Package data updates.
- **`appinfo_db_handler.hh/cc`** - Application info database operations.
- **`cert_get_db_handler.hh/cc`** - Certificate retrieval.
- **`cert_set_db_handler.hh/cc`** - Certificate updates.
- **`depinfo_db_handler.hh/cc`** - Dependency info retrieval.
- **`create_db_handler.hh/cc`** - Database creation/initialization.
- **`cache_db_handler.hh/cc`** - Cache management operations.
- **`update_pending_cache_handler.hh/cc`** - Pending cache updates.
- **`remove_all_cache_db_handler.hh/cc`** - Cache removal operations.

#### **`/server/shared_memory/`** - Server-side shared memory
**Purpose**: Server-side shared memory management

- **`shm_manager.hh/cc`** - Shared memory manager, creates/manages shared memory segments.
- **`shm_writer.hh/cc`** - Writes package/app data to shared memory.

#### **`/server/cynara_checker/`** - Privilege checking
**Purpose**: Cynara-based privilege checking

- **`cynara_checker.hh/cc`** - Cynara integration for privilege checks, async privilege verification.

#### **Server Internal Files:**
- **`pkginfo_internal.cc`** - Internal package info operations.
- **`appinfo_internal.cc`** - Internal app info operations.
- **`certinfo_internal.cc`** - Internal certificate operations.
- **`initialize_db_internal.cc`** - Database initialization logic.
- **`pkgmgrinfo_internal.h`** - Internal header definitions.
- **`create_cache_request.hh/cc`** - Cache creation request handling.
- **`remove_all_cache_request.hh/cc`** - Cache removal request handling.
- **`cache_flag.hh`** - Cache status flag management.

---

### **4. `/manager/`** - Manager layer
**Purpose**: C API wrapper layer (C interface for C++ implementation)

- **`pkginfo_manager.h`** - C API declarations for package/app info operations (`_pkginfo_get_packages`, `_appinfo_get_applications`, etc.).
- **`pkginfo_manager.cc`** - C API implementations, bridges C API to C++ client/server.

---

### **5. `/parser/`** - XML parser
**Purpose**: XML manifest parsing for package/app metadata

#### **Headers (`/parser/include/`):**
- **`pkgmgr_parser.h`** - Main parser API, manifest parsing functions.
- **`pkgmgr_parser_db.h`** - Database-related parser functions.
- **`pkgmgr_parser_db_queries.h`** - SQL query generation for parsed data.
- **`pkgmgr_query_index.h`** - Query indexing utilities.

#### **Source (`/parser/src/`):**
- **`pkgmgr_parser.c`** - Main parser implementation, XML parsing logic.
- **`pkgmgr_parser_db.c`** - Database operations for parsed data.
- **`pkgmgr_parser_deprecated.c`** - Deprecated parser functions.
- **`pkgmgr_parser_internal.h`** - Internal parser definitions.
- **`pkgmgr_parser_debug.h`** - Debug utilities.

#### **Schema Files:**
- **`manifest.xsd.in`** - Manifest XML schema template.
- **`manifest.xsd.ref`** - Manifest schema reference.
- **`xml.xsd.in`** - XML schema template.

---

### **6. `/utils/`** - Utilities
**Purpose**: General utility functions

- **`logging.hh/cc`** - Logging utilities using dlog, log levels (ERROR, WARNING, INFO, DEBUG).

---

## Overall Architecture Pattern

1. Client-server architecture: client sends requests via sockets, server processes them.
2. Request handler pattern: factory creates handlers by request type.
3. Database abstraction: handlers use abstract DB handlers for SQLite operations.
4. Filter system: pluggable filters for package/app filtering.
5. IPC serialization: parcelables for request/response serialization.
6. Shared memory: efficient data sharing between processes.
7. Thread pool: worker threads process requests concurrently.
8. Privilege checking: Cynara integration for security.

The codebase follows a layered architecture:
- **Manager Layer** (C API) → **Client Layer** (C++ client) → **Server Layer** (C++ server) → **Database Layer** (SQLite)

This is a Tizen package manager information service providing package and application metadata to system components.

