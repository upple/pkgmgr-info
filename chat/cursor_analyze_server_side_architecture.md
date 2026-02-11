# Analyze server-side architecture
_Exported on 2026. 2. 11. at 18시 58분 9초 GMT+9 from Cursor (2.4.31)_

---

**Cursor**


Exploring the server-side code. Starting by examining the directory structure, then reading key files.



Reading key files to understand the architecture:



Reading request handling and database-related files:



Reading database and cache-related files:



Reading database handler and cache-related files:



Reading shared memory files and example request handlers:



Reading one more request handler to understand the flow:



## Server Architecture Analysis

### 1. Server Initialization and Startup

**Entry Point (`main.cc`):**
- Uses GLib main loop (`g_main_loop`)
- If running as root, daemonizes via `Daemonizer`
- Creates `Runner` with 5 worker threads (configurable)
- Sets up signal handlers (SIGTERM) via `signalfd`
- Notifies systemd when ready (`sd_notify`)

**Daemonization (`daemonizer.cc`):**
- Sets OOM score adjustment (-100)
- Drops privileges to `app_fw` user/group
- Adjusts process capabilities (keeps required caps)

**Runner Initialization (`runner.cc`):**
- Creates Unix domain socket at `/run/pkgmgr-info-server`
- Initializes CynaraChecker for privilege checks
- Creates worker thread pool (default: 5 threads, capped to CPU count)
- Registers for system locale changes and database change events
- Sets CPU inheritance for resource management
- Triggers initial cache creation if needed

### 2. Request Handling Flow

**Request Reception:**
```
Client Socket → ServerSocket::Accept() → Runner::OnReceiveRequest()
  → Creates PkgRequest → Queues to WorkerThread
```

**Request Processing Pipeline:**
1. **Socket Accept** (`runner.cc:80-91`): GLib I/O watch on server socket accepts connections
2. **Request Creation** (`pkg_request.cc`): Wraps client FD in `PkgRequest`
3. **Queue to Worker** (`worker_thread.cc:92-99`): Thread-safe queue with condition variable
4. **Worker Processing** (`worker_thread.cc:112-163`):
   - Receives data from socket (request type, TID, data size, payload)
   - Privilege check via CynaraChecker (if not already checked)
   - Stops DB change listening for write requests
   - Factory creates appropriate handler
   - Handler processes request
   - Response sent back via socket

**Request Handler Factory:**
- Maps `ReqType` to handler instances
- Handlers: `GetPkginfoRequestHandler`, `GetAppinfoRequestHandler`, `CreateCacheRequestHandler`, etc.

**Request Lifecycle:**
```
PkgRequest::ReceiveData() → Parse request type → CynaraChecker → 
RequestHandlerFactory::GetRequestHandler() → Handler::HandleRequest() → 
Handler::ExtractResult() → PkgRequest::SendData()
```

### 3. Database Handling and Caching

**Database Connection Management:**

**DBHandleProvider** (singleton per UID):
- Provides database paths for parser DB and cert DB
- Supports per-user and global databases
- Paths: user-specific parser DB + global parser DB

**AbstractDBHandler:**
- Base class for database operations
- Connection types:
  - `OPERATION_TYPE_READ`: Read-only with busy handler (max 15s wait)
  - `OPERATION_TYPE_WRITE`: Read-write with foreign keys enabled
  - `OPERATION_TYPE_CREATE`: Creates new database
- SQLite cache size: 128KB per connection (`PRAGMA cache_size = -128`)
- Uses shared mutex for thread-safe access (`AbstractDBHandler::lock_`)
- Busy handler retries up to 300 times (0.05s intervals = 15s max)

**Database Handlers:**
- `PkgGetDBHandler`: Reads package info
- `AppinfoDBHandler`: Reads application info
- `CacheDBHandler`: Manages cache operations
- `CertGetDBHandler`/`CertSetDBHandler`: Certificate operations
- `CreateDBHandler`: Database initialization

**No Connection Pooling:**
- Connections are created per request in `AbstractDBHandler::Connect()`
- Connections stored in `db_handle_list_` per handler instance
- Cleared after request completion (`ClearDBHandle()`)

### 4. Memory Management Patterns

**Shared Memory Caching (`shm_manager.cc`):**

**ShmManager** (singleton per UID):
- Manages two shared memory regions:
  - Package info cache (`.pkgmgr_info_pkg_{uid}`)
  - Application info cache (`.pkgmgr_info_app_{uid}`)
- Uses `ShmWriter` template for both caches

**ShmWriter Architecture:**
- Three shared memory segments per cache:
  1. **Config**: Status (VALID/WRITING/INVALID) and lock
  2. **Handles**: Actual data (package/app info)
  3. **Indexes**: Mapping data (key_index, index, len)
  4. **Keys**: String keys for lookup
- Status-based locking:
  - `VALID`: Readers can access
  - `WRITING`: Writer has exclusive access
  - `INVALID`: Cache is being rebuilt
- Free space tracking: `free_space_` set for handle reuse
- Binary search for key lookup (`GetHandleIndex`)

**Cache Lifecycle:**
1. **Creation**: `CreateSharedMemory()` reads all data from DB, writes to SHM
2. **Updates**: `UpdatePkg()`, `UpdateApp()` modify SHM in place
3. **Pending Writes**: Tracks packages being written by PID
4. **Crash Recovery**: `CrashedWriteRequestPIDs()` detects crashed writers and updates cache

**Memory Trim (`worker_thread.cc:165-193`):**
- Timer-based trimming (10 seconds after last request)
- Calls `sqlite3_release_memory(-1)` to free SQLite memory
- Calls `malloc_trim(0)` to return memory to OS
- Handles crashed writer processes

**SharedObject** (`shared_object.hh`):
- Thread-safe wrapper for shared state (e.g., locale)
- Uses mutex for synchronization

**CacheFlag** (`cache_flag.hh`):
- Tracks cache status: `UNPREPARED`, `PREPARING`, `PREPARED`
- Uses shared mutex for reader/writer coordination

### 5. Key Classes and Relationships

**Core Classes:**

```
Runner
├── ServerSocket (Unix domain socket)
├── WorkerThread (Thread pool)
│   ├── RequestHandlerFactory
│   └── CynaraChecker (Privilege checking)
├── SystemLocale (Event listener)
└── DbChangeObserver (Event listener)
```

**Request Handling:**
```
PkgRequest
└── DataSocket
    └── AbstractSocket

AbstractRequestHandler
├── GetPkginfoRequestHandler
│   └── PkgGetDBHandler
├── GetAppinfoRequestHandler
│   └── AppinfoDBHandler
├── CreateCacheRequestHandler
│   └── CacheDBHandler
└── [Other handlers...]
```

**Database Layer:**
```
AbstractDBHandler
├── DBHandleProvider (Singleton per UID)
│   └── Provides DB paths
├── PkgGetDBHandler
├── AppinfoDBHandler
├── CacheDBHandler
└── [Other DB handlers...]
```

**Caching Layer:**
```
ShmManager (Singleton per UID)
├── ShmWriter<PkgInfoHandleView> (Package cache)
│   ├── ShmConfigHandler
│   ├── ShmWriteMapper (handles)
│   ├── ShmWriteMapper (indexes)
│   └── ShmWriteMapper (keys)
└── ShmWriter<AppInfoHandleView> (App cache)
    └── [Same structure]
```

**Key Relationships:**
- **Runner** → **WorkerThread**: Manages thread pool and request queue
- **WorkerThread** → **RequestHandlerFactory**: Creates handlers per request type
- **RequestHandler** → **AbstractDBHandler**: Accesses database
- **AbstractDBHandler** → **DBHandleProvider**: Gets database paths
- **CreateCacheRequestHandler** → **ShmManager**: Creates/updates shared memory cache
- **ShmManager** → **ShmWriter**: Manages shared memory segments

**Event System:**
- `SystemLocale::IEvent`: Locale changes trigger cache invalidation
- `DbChangeObserver::IEvent`: DB changes trigger cache invalidation
- `CreateCacheRequest::IEvent`: Cache creation completion callback

### 6. Additional Architecture Notes

**Thread Safety:**
- Worker threads use mutex + condition variable for queue
- Database access uses `std::shared_mutex` for read/write coordination
- Shared memory uses status-based locking (VALID/WRITING/INVALID)
- PID tracking uses shared mutex (`pid_list_lock_`)

**Error Handling:**
- Exceptions caught in worker thread (`worker_thread.cc:152-159`)
- Error responses sent via `SendError()`
- Database busy handler retries with timeout
- Shared memory operations return error codes

**Performance Optimizations:**
- Shared memory cache avoids DB queries for read operations
- Binary search for cache lookups
- Free space reuse in shared memory
- Memory trimming after idle periods
- SQLite cache size tuning (128KB)

**Security:**
- CynaraChecker validates privileges before processing
- UID conversion for system users
- Process capabilities management
- Socket-based IPC with credential passing

This architecture uses a multi-threaded server with shared memory caching, event-driven updates, and privilege-based access control for package and application information management.

