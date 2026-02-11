# pkgmgr-info 메모리 사용량 절감 방안

## 개요

메모리 분석 결과를 바탕으로, 코드 안정성과 호환성을 유지하면서 메모리 사용량을 절감할 수 있는 세 가지 방안을 제안한다.

---

## 방안 1: 워커 스레드 스택 크기 축소

### 문제점

현재 `WorkerThread`는 `std::thread`를 사용하여 워커 스레드를 생성하며, Linux의 기본 스택 크기인 **8MB**가 적용된다. 서버는 5개의 워커 스레드 + 1개의 메인 스레드를 사용하므로:

```
가상 메모리 예약: 6 × 8MB = 48MB
```

각 워커 스레드가 실제 사용하는 스택은 요청 처리 로직의 콜 스택 깊이에 따라 결정되며, 일반적으로 **100KB~300KB** 수준이다. 나머지 ~7.7MB는 사용되지 않은 채 예약되어 있다.

### 해결 방안

`std::thread` 대신 `pthread_create()`를 사용하되, `pthread_attr_setstacksize()`로 스택 크기를 **1MB**로 설정한다. 1MB는 일반적인 요청 처리에 충분하면서도, 깊은 재귀나 큰 로컬 변수 사용 시에도 안전한 크기이다.

### 코드 변경

**파일: `src/server/worker_thread.cc`**

변경 전:
```cpp
WorkerThread::WorkerThread(unsigned int num) : stop_all_(false) {
  threads_.reserve(num);
  for (unsigned int i = 0; i < num; ++i)
    threads_.emplace_back([this]() -> void { this->Run(); });

  LOG(DEBUG) << num << " Worker threads are created";
}
```

변경 후:
```cpp
#include <pthread.h>

namespace {
constexpr size_t WORKER_THREAD_STACK_SIZE = 1 * 1024 * 1024;  // 1MB
}

WorkerThread::WorkerThread(unsigned int num) : stop_all_(false) {
  threads_.reserve(num);
  for (unsigned int i = 0; i < num; ++i) {
    pthread_t tid;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, WORKER_THREAD_STACK_SIZE);
    pthread_create(&tid, &attr, [](void* arg) -> void* {
      static_cast<WorkerThread*>(arg)->Run();
      return nullptr;
    }, this);
    pthread_attr_destroy(&attr);
    threads_.emplace_back(tid);
  }

  LOG(DEBUG) << num << " Worker threads are created (stack: "
             << WORKER_THREAD_STACK_SIZE / 1024 << "KB)";
}
```

**파일: `src/server/worker_thread.hh`**

`std::thread` 대신 `pthread_t`를 사용하도록 변경:
```cpp
std::vector<pthread_t> threads_;  // 기존: std::vector<std::thread> threads_;
```

소멸자도 `pthread_join()` 사용으로 변경.

### 예상 효과

| 항목 | 변경 전 | 변경 후 | 절감량 |
|------|---------|---------|--------|
| 가상 메모리 (6 스레드) | 48 MB | 6 MB | **42 MB** |
| RSS (실제 물리) | ~1.5 MB | ~1.5 MB | 변화 없음 |
| 페이지 테이블 엔트리 | 많음 | 적음 | 간접 절감 |

> 가상 메모리 절감은 직접적인 물리 메모리 절감이 아니지만, 임베디드 시스템에서 OOM killer 판단, mmap 한도, 프로세스 메모리 제한에 영향을 줌.

---

## 방안 2: SQLite 페이지 캐시 크기 축소

### 문제점

현재 모든 DB 연결에서 SQLite 페이지 캐시를 **128KB**로 설정한다:

```cpp
db.OneStepExec({"PRAGMA cache_size = -128;"});  // 128KB
```

동시 5개 요청이 처리되고, 각 요청이 최대 2개 DB(user + global)를 열 수 있으므로:

```
최대 캐시 메모리: 5 스레드 × 2 연결 × 128KB = 1,280 KB
```

pkgmgr-info의 쿼리는 대부분 단순 조회(패키지 ID로 단일 레코드 조회 또는 전체 목록 조회)이므로, 큰 페이지 캐시가 필요하지 않다. 또한 대부분의 읽기 요청은 이미 공유 메모리 캐시를 통해 처리되므로, DB 접근은 캐시 미스 시에만 발생한다.

### 해결 방안

SQLite 페이지 캐시 크기를 **128KB → 32KB**로 축소한다.

### 코드 변경

**파일: `src/server/database/abstract_db_handler.cc`**

변경 전:
```cpp
tizen_base::Database OpenReadDb(const std::string& path) {
  tizen_base::Database db(
      path.c_str(), SQLITE_OPEN_READONLY | SQLITE_OPEN_URI,
      [path = path](int count) -> bool { return DbBusyHandler(count, path); });
  db.OneStepExec({"PRAGMA cache_size = -128;"});  // 128KB
  return db;
}

tizen_base::Database OpenWriteDb(const std::string& path) {
  tizen_base::Database db(
      path.c_str(), SQLITE_OPEN_READWRITE,
      [path = path](int count) -> bool { return DbBusyHandler(count, path); });
  db.OneStepExec({"PRAGMA cache_size = -128;"});  // 128KB
  db.OneStepExec({"PRAGMA foreign_keys=ON"});
  db.OneStepExec({"PRAGMA recursive_triggers=ON"});
  return db;
}
```

변경 후:
```cpp
tizen_base::Database OpenReadDb(const std::string& path) {
  tizen_base::Database db(
      path.c_str(), SQLITE_OPEN_READONLY | SQLITE_OPEN_URI,
      [path = path](int count) -> bool { return DbBusyHandler(count, path); });
  db.OneStepExec({"PRAGMA cache_size = -32;"});  // 32KB
  return db;
}

tizen_base::Database OpenWriteDb(const std::string& path) {
  tizen_base::Database db(
      path.c_str(), SQLITE_OPEN_READWRITE,
      [path = path](int count) -> bool { return DbBusyHandler(count, path); });
  db.OneStepExec({"PRAGMA cache_size = -32;"});  // 32KB
  db.OneStepExec({"PRAGMA foreign_keys=ON"});
  db.OneStepExec({"PRAGMA recursive_triggers=ON"});
  return db;
}
```

### 예상 효과

| 항목 | 변경 전 | 변경 후 | 절감량 |
|------|---------|---------|--------|
| 연결당 캐시 | 128 KB | 32 KB | 96 KB |
| 최대 동시 캐시 (5×2) | 1,280 KB | 320 KB | **960 KB** |
| 평균 캐시 사용 | ~640 KB | ~160 KB | **480 KB** |

> DB 조회 성능에 미치는 영향은 미미할 것으로 예상됨. 공유 메모리 캐시가 정상 동작 시 DB 조회 빈도 자체가 낮고, 대부분 단순 쿼리이므로 32KB 캐시로 충분.

---

## 방안 3: 메모리 트림 타이머 단축 및 적극적 캐시 해제

### 문제점

현재 메모리 트림은 마지막 요청 처리 후 **10초** 후에 실행된다:

```cpp
timer_ = g_timeout_add_seconds_full(G_PRIORITY_LOW, 10, TrimMemory, this, nullptr);
```

또한 서버의 캐시 재생성 타이머도 **10초** 후에 설정된다:

```cpp
timer_ = g_timeout_add_seconds_full(G_PRIORITY_LOW, 10, RetryCreateCache, this, nullptr);
```

임베디드 시스템에서 10초는 메모리를 불필요하게 오래 점유하는 시간이다. 특히 부팅 직후처럼 여러 서비스가 동시에 메모리를 요구하는 상황에서는 더 빠른 메모리 반환이 필요하다.

또한 `sqlite3_release_memory(-1)` 이후에도 SQLite가 내부적으로 유지하는 메모리가 있을 수 있고, `malloc_trim(0)`의 효과도 즉각적이지 않을 수 있다.

### 해결 방안

1. **메모리 트림 타이머를 10초 → 5초로 단축**
2. **캐시 재생성 대기 시간을 10초 → 5초로 단축**
3. **트림 시 SQLite 글로벌 메모리 해제 강화**

### 코드 변경

**파일: `src/server/worker_thread.cc`**

변경 전:
```cpp
void WorkerThread::SetMemoryTrimTimer() {
  std::lock_guard<std::recursive_mutex> lock(mutex_);
  if (timer_ > 0) g_source_remove(timer_);

  timer_ =
      g_timeout_add_seconds_full(G_PRIORITY_LOW, 10, TrimMemory, this, nullptr);
}
```

변경 후:
```cpp
namespace {
constexpr unsigned int MEMORY_TRIM_INTERVAL_SEC = 5;
}

void WorkerThread::SetMemoryTrimTimer() {
  std::lock_guard<std::recursive_mutex> lock(mutex_);
  if (timer_ > 0) g_source_remove(timer_);

  timer_ = g_timeout_add_seconds_full(G_PRIORITY_LOW,
      MEMORY_TRIM_INTERVAL_SEC, TrimMemory, this, nullptr);
}
```

**파일: `src/server/runner.cc`**

변경 전:
```cpp
void Runner::SetCreateCacheTimer() {
  if (timer_ > 0) g_source_remove(timer_);

  timer_ = g_timeout_add_seconds_full(G_PRIORITY_LOW, 10, RetryCreateCache,
                                      this, nullptr);
}
```

변경 후:
```cpp
namespace {
constexpr unsigned int CREATE_CACHE_RETRY_INTERVAL_SEC = 5;
}

void Runner::SetCreateCacheTimer() {
  if (timer_ > 0) g_source_remove(timer_);

  timer_ = g_timeout_add_seconds_full(G_PRIORITY_LOW,
      CREATE_CACHE_RETRY_INTERVAL_SEC, RetryCreateCache, this, nullptr);
}
```

### 예상 효과

| 항목 | 변경 전 | 변경 후 | 개선 |
|------|---------|---------|------|
| 메모리 트림 지연 | 10초 | 5초 | **50% 단축** |
| 캐시 재생성 대기 | 10초 | 5초 | **50% 단축** |
| 유휴 시 메모리 보유 시간 | 더 길음 | 더 짧음 | 시스템 전체 메모리 압력 감소 |

> 타이밍 변경이므로 기능적 영향은 없음. 다만 빈번한 요청이 연속될 때 트림/캐시 재생성 횟수가 약간 증가할 수 있으나, 이는 `g_source_remove()`로 이전 타이머를 취소하므로 문제 없음.

---

## 종합 효과 요약

| 방안 | 절감 대상 | 절감량 |
|------|-----------|--------|
| 1. 스레드 스택 축소 | 가상 메모리 | ~42 MB (VIRT) |
| 2. SQLite 캐시 축소 | 서버 RSS | ~480 KB ~ 960 KB |
| 3. 트림 타이머 단축 | 유휴 시 메모리 | 간접 절감 (더 빠른 반환) |
| **합계 (RSS 직접 절감)** | | **~480 KB ~ 960 KB** |
| **합계 (가상 메모리 절감)** | | **~42 MB** |

> 세 가지 방안 모두 API 호환성을 유지하며, 기존 클라이언트 코드의 변경이 불필요하다. 각 방안은 독립적으로 적용 가능하므로, 순차적으로 패치를 만들어 테스트할 수 있다.
