# Analyze client-side and common code
_Exported on 2026. 2. 11. at 18시 58분 17초 GMT+9 from Cursor (2.4.31)_

---

**Cursor**


Exploring the client and common code. Starting with the directory structure, then examining key files.



Checking the actual directory structure:



Reading key files to understand the architecture:



Reading parcel/serialization files and data structures:



Reading data structures, database, and shared memory files:



Reading database and shared memory files:



Searching for database schema information:



## Detailed Analysis of pkgmgr-info Client and Common Code

### 1. Client-Server Connection and Request Flow

**Client Architecture (`src/client/`):**
- Main client class: `PkgInfoClient` (`pkginfo_client.hh/cc`)
- Connection mechanism: Unix domain sockets (abstract namespace)
- Socket path: `/run/pkgmgr-info-server`
- Connection class: `ClientSocket` (`common/socket/client_socket.hh/cc`)

**Request Flow:**
1. Client creation: `PkgInfoClient` wraps a parcelable request with UID and request type
2. Connection: `ClientSocket::Connect()` with retry logic (3 attempts, 100ms delay)
3. Request types: Defined in `common/request_type.hh`:
   - `GET_PKG_INFO`, `GET_APP_INFO` (read-only, can use direct access)
   - `SET_PKG_INFO`, `SET_CERT_INFO`, `WRITE_QUERY` (write operations)
   - `CREATE_DB`, `CREATE_CACHE`, `REMOVE_ALL_CACHE`
4. Direct access fallback: If server is unavailable or for specific request types, the client uses `RequestHandlerDirectAccess()` which:
   - Dynamically loads `libpkgmgr-info-server.so.0`
   - Calls `_request_handler_direct_access()` function directly
   - Bypasses IPC for offline scenarios

**Protocol:**
```
1. Send ReqType (enum)
2. Send thread ID (pid_t)
3. Send parcel length (size_t)
4. Send parcel data (serialized request)
5. Receive response length (size_t)
6. Receive response data (serialized result)
```

**Timeout handling:**
- Default: 5 seconds (read), 60 seconds (write operations)
- Configurable via `PKGMGR_SOCKET_TIMEOUT` environment variable
- Uses `SO_RCVTIMEO` socket option

### 2. Parcel/Serialization Mechanism

**Base Architecture:**
- Base class: `AbstractParcelable` (`common/parcel/abstract_parcelable.hh`)
- Uses Tizen Parcel API (`tizen_base::Parcel`)
- Factory pattern: `ParcelableFactory` creates appropriate parcelable types

**Parcelable Types:**
- `AppInfoParcelable` - Application information
- `PkgInfoParcelable` - Package information  
- `CertInfoParcelable` - Certificate information
- `DepInfoParcelable` - Dependency information
- `QueryParcelable` - Database queries
- `ResultParcelable` - Operation results
- `CommandParcelable` - Commands
- `CreateDBParcelable` - Database creation
- `ROPkgInfoParcelable`, `ROAppInfoParcelable` - Read-only variants

**Serialization Format:**
Each parcelable writes:
1. Type (int32)
2. UID (int32) - converted using `ConvertUID()` for user mapping
3. Return code (int32)
4. Type-specific data (strings, buffers, nested structures)

**String Handling:**
- Nullable strings: Write bool (is_null), then string if not null
- Uses `WriteCString()` / `ReadCString()` for C strings
- Uses `WriteString()` / `ReadString()` for std::string

**Buffer Handling:**
- Format: `[uint32_t size][data bytes]`
- Memory allocation: Uses `malloc()` for received buffers

**Parcelable Factory:**
- Singleton pattern (`GetInst()`)
- Reads first int32 to determine type
- Creates appropriate parcelable instance
- Deserializes using `ReadFromParcel()`

### 3. Common Data Structures

**Package Info (`package_x`):**
Defined in `pkgmgrinfo_basic.h` (referenced but not directly visible). Accessed via:
- `PkgInfoHandleView` / `PkgInfoHandle` (`common/pkgmgr_info_handle.hh`)
- Serialized format with index-based access
- Fields include: package ID, version, install location, size, timestamps, icons, labels, authors, descriptions, licenses, privileges, dependencies, plugins, metadata

**App Info (`application_x`):**
- `AppInfoHandleView` / `AppInfoHandle` (`common/pkgmgr_info_handle.hh`)
- Fields include: app ID, exec path, component type, categories, icons, labels, permissions, app controls, splash screens, metadata

**Handle System:**
- View types (`*HandleView`): Read-only views into serialized data
- Own types (`*Handle`): Owned data with `std::unique_ptr<uint8_t, decltype(&free)>`
- Serialized format: Binary blob with:
  - Index structure at end (offsets to strings/data)
  - String pool
  - Nested structures (icons, labels, etc.)

**Container Types:**
- `PkgInfoHandleContainer` / `AppInfoHandleContainer` (`pkgmgr_info_handle_container.hh`)
- Manages memory pool for multiple handles
- Uses `std::vector<HandleViewType>` for handles
- Memory pool: `std::unique_ptr<uint8_t, decltype(&free)>` with size tracking

**Filter Structures:**
- `pkgmgrinfo_filter_x` - Used for querying/filtering packages/apps
- Properties: String, int, bool filters
- Stored as GSList of nodes (`pkgmgrinfo_node_x`)

### 4. Database Schema

**Database Paths:**
- Parser DB: `{TZ_SYS_DB}/user/{uid}/.pkgmgr_parser.db`
- Cert DB: `{TZ_SYS_DB}/.pkgmgr_cert.db` (global)

**Database Usage:**
- Uses Tizen Database API (`tizen_base::Database`)
- SQLite3 backend (visible in server code)
- Tables inferred from queries:
  - Package information table
  - Application information table
  - Certificate information table
  - Plugin execution info table
  - Privilege tables

**Query Patterns:**
- Package queries: Filter by pkgid, version, type, etc.
- App queries: Filter by appid, component, package, etc.
- Certificate queries: Store/retrieve certificate chains

**Shared Memory Alternative:**
- For read operations (`GET_PKG_INFO`, `GET_APP_INFO`), shared memory is preferred
- Shared memory readers: `ShmPkgReader`, `ShmAppReader`
- Falls back to database if shared memory unavailable

### 5. Memory Allocation Patterns

**Client Library Patterns:**

**Smart Pointers:**
- `std::unique_ptr` for owned resources:
  - `std::unique_ptr<AbstractParcelable>` for parcels
  - `std::unique_ptr<ClientSocket>` for socket
  - `std::unique_ptr<uint8_t, decltype(&free)>` for raw memory pools

**C-style Allocation:**
- `malloc()` / `calloc()` / `free()` used in:
  - `pkginfo_client.cc`: `malloc(len)` for receiving data (line 157)
  - `pkgmgrinfo_private.h`: Various C API functions use `calloc()` / `strdup()` / `free()`
  - Certificate info structures
  - Update info structures

**Container Allocations:**
- `std::vector` for handle collections
- `std::string` for string management
- `std::optional` for nullable values

**Memory Pool Pattern:**
- `HandleContainer` uses a single memory pool:
  - `std::unique_ptr<uint8_t, decltype(&free)> memory_pool_`
  - Tracks `pool_size_` and `used_size_`
  - Handles stored as views into the pool
  - `Detach()` transfers ownership

**Shared Memory:**
- Uses `mmap()` for shared memory access
- `ShmMapper`, `ShmWriteMapper`, `ShmReadMapper` classes
- Memory-mapped files for efficient read access
- Locking via `pthread_rwlock_t` for concurrent access

**Memory Management Issues:**
- Mix of C and C++ allocation (potential for leaks if not careful)
- Some functions return raw pointers requiring manual `free()`
- RAII used where possible (smart pointers, containers)

### 6. Build Targets (CMakeLists.txt)

**Main Library:**
- Target: `${TARGET_LIB_PKGMGR_INFO}` (shared library)
- Sources:
  - `SRCS` - root source files
  - `CLIENT_SRCS` - client code
  - `COMMON_SRCS` - common code
  - `SOCKET_SRCS` - socket communication
  - `PARCEL_SRCS` - parcel serialization
  - `SHARED_MEMORY_SRCS` - shared memory
  - `MANAGER_SRCS` - manager code
  - `UTIL_SRCS` - utilities
  - `FILTER_CHECKER_SRCS` - filter checking
  - `PKG_FILTER_CHECKER_SRCS` - package filters
  - `APP_FILTER_CHECKER_SRCS` - app filters

**Properties:**
- `SOVERSION`: `${MAJORVER}`
- `VERSION`: `${FULLVER}`
- `COMPILE_FLAGS`: `-fpic`
- Links: `-ldl`

**Dependencies (via pkg-config):**
- Tizen platform libraries (CAPI, DLOG, GIO, GLIB)
- Database (TIZEN_DATABASE_DEPS)
- Parcel (PARCEL_DEPS)
- Security (CYNARA, LIBSMACK)
- System (LIBSYSTEMD, VCONF)

**Installation:**
- Library: `${LIB_INSTALL_DIR}`
- Headers:
  - Client headers: `include/pkgmgr-client/`
  - Common headers: `include/pkgmgr-common/` (parcel, socket, shared_memory)

**Subdirectories:**
- `server/` - Server executable
- `parser/` - Parser components

### Key Architectural Patterns

1. Dual access: Socket IPC + direct library access fallback
2. Serialization: Tizen Parcel with custom parcelable types
3. Memory: Mix of smart pointers and C allocation
4. Data access: Shared memory (preferred) + database (fallback)
5. Filtering: Chain-of-responsibility pattern for filters
6. Handle system: View/Own pattern for memory-efficient data access

This architecture supports both online (server) and offline (direct access) scenarios, with shared memory for performance and database for persistence.

