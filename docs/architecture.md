# pkgmgr-info 코드 구조 및 동작 분석 문서

## 1. 개요

`pkgmgr-info`는 Tizen 플랫폼에서 설치된 패키지 및 애플리케이션의 메타데이터를 관리하는 시스템 서비스이다. 클라이언트-서버 아키텍처를 기반으로, 클라이언트 라이브러리(`libpkgmgr-info`)를 통해 외부 프로세스에 패키지/앱 정보 조회 API를 제공하고, 서버 데몬(`pkgmgr-info-server`)이 실제 데이터 조회 및 캐시 관리를 수행한다.

---

## 2. 디렉토리 구조

```
pkgmgr-info/
├── include/                          # 공개 API 헤더
│   ├── pkgmgr-info.h                 # 메인 공개 API (패키지/앱/인증서 정보 조회)
│   ├── pkgmgrinfo_basic.h            # 기본 데이터 구조체 (package_x, application_x 등)
│   ├── pkgmgrinfo_type.h             # 타입 정의, 열거형, 콜백 타입
│   └── pkgmgrinfo_extension.h        # 확장 API (parcel 변환, UID 유틸)
├── src/
│   ├── client/                        # 클라이언트 라이브러리
│   │   ├── pkginfo_client.hh/cc       # 소켓 통신 클라이언트 구현
│   ├── common/                        # 공유 코드 (클라이언트/서버 공통)
│   │   ├── parcel/                    # IPC 직렬화 (Parcelable 클래스들)
│   │   ├── socket/                    # 소켓 통신 추상화
│   │   ├── shared_memory/             # 공유 메모리 리더
│   │   ├── filter_checker/            # 패키지/앱 필터 체커
│   │   ├── pkgmgr_info_handle.hh/cc   # 직렬화된 핸들 (View/Own 패턴)
│   │   ├── pkgmgr_info_handle_container.hh/cc  # 핸들 컨테이너 (메모리 풀)
│   │   ├── pkgmgr_info_handle_writer.hh/cc     # 핸들 직렬화 작성기
│   │   └── pkgmgrinfo_*.cc           # 공개 API C 구현체
│   ├── server/                        # 서버 데몬
│   │   ├── main.cc                    # 서버 진입점
│   │   ├── runner.hh/cc               # 메인 이벤트 루프 및 요청 수신
│   │   ├── worker_thread.hh/cc        # 워커 스레드 풀
│   │   ├── request_handler/           # 요청 핸들러 (팩토리 패턴)
│   │   ├── database/                  # SQLite DB 핸들러
│   │   ├── shared_memory/             # 공유 메모리 작성기 (ShmManager, ShmWriter)
│   │   └── cynara_checker/            # 권한 검사 (Cynara)
│   ├── manager/                       # C API 래퍼 레이어
│   │   └── pkginfo_manager.h/cc       # C → C++ 브릿지
│   ├── parser/                        # XML 매니페스트 파서
│   └── utils/                         # 유틸리티 (로깅 등)
├── tool/                              # DB 생성/복구 도구
└── test/                              # 유닛 테스트
```

---

## 3. 계층 구조 (Layer Architecture)

```
┌─────────────────────────────────────────────────────┐
│                  외부 클라이언트 프로세스               │
│  (앱 매니저, 런처, 설치 관리자 등, 최대 50개 동시)      │
└──────────────────────┬──────────────────────────────┘
                       │ C API 호출
┌──────────────────────▼──────────────────────────────┐
│              공개 API 레이어 (include/)               │
│  pkgmgrinfo_pkginfo_get_pkginfo()                    │
│  pkgmgrinfo_appinfo_get_appinfo()                    │
│  pkgmgrinfo_pkginfo_filter_foreach_pkginfo() 등      │
└──────────────────────┬──────────────────────────────┘
                       │
┌──────────────────────▼──────────────────────────────┐
│         매니저 레이어 (src/manager/)                   │
│  _pkginfo_get_packages() → PkgInfoClient              │
└──────────┬───────────────────────┬──────────────────┘
           │                       │
    ┌──────▼──────┐    ┌───────────▼────────────┐
    │ 공유 메모리  │    │   소켓 IPC 통신          │
    │ 읽기 (SHM)  │    │  (Unix Domain Socket)    │
    │ ShmPkgReader │    │  PkgInfoClient           │
    │ ShmAppReader │    │  → /run/pkgmgr-info-     │
    └──────┬──────┘    │      server               │
           │           └───────────┬───────────────┘
           │                       │
           │    ┌──────────────────▼──────────────┐
           │    │       서버 데몬 (server/)         │
           │    │  Runner → WorkerThread(5개)       │
           │    │  → RequestHandlerFactory          │
           │    │  → AbstractRequestHandler          │
           │    └────────────┬─────────────────────┘
           │                 │
           │    ┌────────────▼─────────────────────┐
           │    │    데이터베이스 레이어 (database/) │
           │    │  AbstractDBHandler → SQLite3       │
           │    │  PkgGetDBHandler, AppinfoDBHandler │
           │    └────────────┬─────────────────────┘
           │                 │
    ┌──────▼─────────────────▼─────────────────────┐
    │        공유 메모리 캐시 (shared_memory/)       │
    │   ShmManager → ShmWriter (서버 측 쓰기)        │
    │   ShmReader (클라이언트 측 읽기)                │
    │   4개 SHM 세그먼트/캐시: config, handle,       │
    │                          index, keys           │
    └──────────────────────────────────────────────┘
```

---

## 4. 주요 공개 API

### 4.1 패키지 정보 API

| API | 설명 |
|-----|------|
| `pkgmgrinfo_pkginfo_get_pkginfo(pkgid, &handle)` | 패키지 ID로 패키지 정보 핸들 획득 |
| `pkgmgrinfo_pkginfo_get_list(callback, data)` | 설치된 모든 패키지 목록 순회 |
| `pkgmgrinfo_pkginfo_filter_create(&filter)` | 패키지 필터 생성 |
| `pkgmgrinfo_pkginfo_filter_foreach_pkginfo(filter, cb, data)` | 필터 조건에 맞는 패키지 순회 |
| `pkgmgrinfo_pkginfo_get_pkgname(handle, &name)` | 패키지 이름 조회 |
| `pkgmgrinfo_pkginfo_get_version(handle, &version)` | 패키지 버전 조회 |
| `pkgmgrinfo_pkginfo_destroy_pkginfo(handle)` | 핸들 해제 |

### 4.2 애플리케이션 정보 API

| API | 설명 |
|-----|------|
| `pkgmgrinfo_appinfo_get_appinfo(appid, &handle)` | 앱 ID로 앱 정보 핸들 획득 |
| `pkgmgrinfo_appinfo_get_installed_list(callback, data)` | 설치된 모든 앱 목록 순회 |
| `pkgmgrinfo_appinfo_filter_create(&filter)` | 앱 필터 생성 |
| `pkgmgrinfo_appinfo_filter_foreach_appinfo(filter, cb, data)` | 필터 조건에 맞는 앱 순회 |
| `pkgmgrinfo_appinfo_get_appid(handle, &appid)` | 앱 ID 조회 |
| `pkgmgrinfo_appinfo_get_label(handle, &label)` | 앱 라벨 조회 |
| `pkgmgrinfo_appinfo_destroy_appinfo(handle)` | 핸들 해제 |

### 4.3 인증서/업데이트/아카이브 정보 API

| API | 설명 |
|-----|------|
| `pkgmgrinfo_pkginfo_create_certinfo(&handle)` | 인증서 정보 핸들 생성 |
| `pkgmgrinfo_pkginfo_load_certinfo(pkgid, handle, uid)` | 인증서 정보 로드 |
| `pkgmgrinfo_updateinfo_get_updateinfo(pkgid, &handle)` | 업데이트 정보 조회 |
| `pkgmgrinfo_archiveinfo_get_archiveinfo(path, &handle)` | 아카이브(설치파일) 정보 조회 |

---

## 5. 핵심 데이터 구조

### 5.1 직렬화된 핸들 시스템

패키지/앱 정보는 이진 직렬화 형태로 메모리에 저장된다.

```
┌────────────────────────────────────────────┐
│          직렬화된 핸들 (바이너리 블롭)        │
├────────────────────────────────────────────┤
│  문자열 풀 (String Pool)                    │
│  "org.example.app\0" "1.0.0\0" ...         │
├────────────────────────────────────────────┤
│  중첩 구조 (Label, Icon, Metadata 등)       │
├────────────────────────────────────────────┤
│  인덱스 구조 (PkgInfoIndex/AppInfoIndex)    │
│  각 필드는 int32_t 오프셋 → 문자열 풀 참조   │
└────────────────────────────────────────────┘
```

- **PkgInfoIndex**: 35개 이상의 문자열 필드 + 리스트 필드 (icon, label, author, description, privileges, dependencies, metadata 등)
- **AppInfoIndex**: 55개 이상의 문자열 필드 + 리스트 필드 (label, icon, category, appcontrol, splashscreen, metadata 등)
- **HandleView**: 메모리 풀을 참조하는 읽기 전용 뷰 (복사 없음)
- **Handle**: 소유권을 가진 핸들 (`std::unique_ptr<uint8_t, free>`)

### 5.2 핸들 컨테이너 (HandleContainer)

```cpp
template <typename HandleViewType>
class HandleContainer {
    std::unique_ptr<uint8_t, decltype(&free)> memory_pool_;  // 메모리 풀
    size_t pool_size_;      // 풀 전체 크기
    size_t used_size_;      // 사용 중인 크기
    std::vector<HandleViewType> handles_;  // 핸들 뷰 목록
};
```

- 초기 크기: 4096 바이트
- 동적 확장: 부족 시 `max(pool_size * 2, (used + required) * 3/2)`로 확장
- 단일 연속 메모리 블록에 모든 핸들 데이터를 저장

---

## 6. 동작 과정

### 6.1 서버 시작 과정

```
main() → Daemonizer (fork, OOM 점수 설정, 권한 설정)
       → Runner 생성
          ├─ CynaraChecker 초기화
          ├─ ServerSocket 생성 (/run/pkgmgr-info-server)
          ├─ WorkerThread 풀 생성 (기본 5개, CPU 코어 수 이하)
          ├─ CPU Inheritance 설정
          ├─ SystemLocale 이벤트 등록
          ├─ DbChangeObserver 리스닝 시작
          └─ CreateCacheRequest 큐잉 (초기 캐시 생성)
       → GLib Main Loop 실행
```

### 6.2 읽기 요청 처리 과정 (GET_PKG_INFO / GET_APP_INFO)

**클라이언트 측:**
```
1. pkgmgrinfo_pkginfo_get_pkginfo(pkgid)
2. → _pkginfo_get_packages() [매니저 레이어]
3. → 공유 메모리 읽기 시도 (ShmPkgReader)
   ├─ 성공: SHM에서 직접 데이터 읽기 (DB 접근 없음)
   └─ 실패: PkgInfoClient로 소켓 IPC 요청
4. → PkgInfoClient: 소켓 연결 → 요청 전송 → 응답 수신
```

**서버 측:**
```
1. Runner::OnReceiveRequest() → Accept()
2. → PkgRequest 생성 → WorkerThread 큐에 추가
3. → WorkerThread::Run() → PkgRequest::ReceiveData()
4. → CynaraChecker 권한 검사
5. → RequestHandlerFactory::GetRequestHandler(GET_PKG_INFO)
6. → GetPkginfoRequestHandler::HandleRequest()
   ├─ FilterParcelable 역직렬화
   ├─ PkgGetDBHandler 생성 (uid, pid)
   ├─ DB 연결 → SQL 실행 → 결과 직렬화
   └─ ROPkgInfoParcelable로 결과 포장
7. → PkgRequest::SendData() → 클라이언트에 응답 전송
```

### 6.3 공유 메모리 캐시 동작

**캐시 구조 (UID별 4쌍 = 8개 SHM 세그먼트):**
```
.pkgmgr_info_pkg_{uid}_config   ← 상태(VALID/WRITING/INVALID) + rwlock
.pkgmgr_info_pkg_{uid}_handle   ← 패키지 핸들 데이터 (바이너리 블롭)
.pkgmgr_info_pkg_{uid}_indexs   ← HandleMappingData 배열 (key_index, index, len)
.pkgmgr_info_pkg_{uid}_keys     ← 정렬된 키 문자열 (이진 검색용)

.pkgmgr_info_app_{uid}_config   ← 동일 구조 (앱용)
.pkgmgr_info_app_{uid}_handle
.pkgmgr_info_app_{uid}_indexs
.pkgmgr_info_app_{uid}_keys
```

**캐시 생성 과정:**
```
1. ShmManager::CreateSharedMemory()
2. → DB에서 모든 패키지 정보 조회 → PkgInfoHandleContainer에 적재
3. → 정렬 → ShmWriter::CreateSharedMemory()
   ├─ handle 세그먼트에 바이너리 데이터 기록
   ├─ index 세그먼트에 매핑 데이터 기록
   └─ keys 세그먼트에 키 문자열 기록
4. → DB에서 모든 앱 정보 조회 → 동일 과정
5. → 상태를 VALID로 설정
```

**캐시 읽기 과정 (클라이언트 측):**
```
1. ShmPkgReader::GetHandles()
2. → ShmReader::Load() → config 로드 → 상태 확인
3. → read lock 획득
4. → handle/index/key 매퍼 로드 (mmap)
5. → 키로 이진 검색 → 해당 handle 데이터 읽기
6. → lock 해제
```

### 6.4 캐시 갱신 과정

```
DB 변경 이벤트 (inotify) → DbChangeObserver::OnDbChanged()
→ RemoveAllCacheRequest 큐잉
→ 10초 타이머 후 RetryCreateCache()
→ CreateCacheRequest 큐잉 → 전체 캐시 재생성
```

**패키지 설치/제거 시:**
```
SET_PKG_INFO 요청 → RegisterPendingPackageInfo()
→ 패키지 쓰기 완료 후 UpdatePendingPackageInfo()
  ├─ 기존 패키지/앱 SHM 항목 삭제
  ├─ DB에서 최신 데이터 조회
  └─ SHM에 새 항목 추가
```

### 6.5 메모리 트림 과정

```
마지막 요청 처리 후 10초 경과 → WorkerThread::TrimMemory()
→ 크래시된 Writer PID 감지 및 캐시 갱신
→ sqlite3_release_memory(-1)   ← SQLite 내부 캐시 해제
→ malloc_trim(0)               ← glibc 힙 메모리 OS 반환
```

---

## 7. IPC 프로토콜

### 7.1 소켓 통신 프로토콜

```
클라이언트 → 서버:
  [ReqType: int]       요청 타입
  [TID: pid_t]         스레드 ID
  [Size: size_t]       Parcel 데이터 크기
  [Data: uint8_t*]     직렬화된 Parcel 데이터

서버 → 클라이언트:
  [Size: size_t]       응답 Parcel 데이터 크기
  [Data: uint8_t*]     직렬화된 응답 데이터
```

### 7.2 요청 타입 (ReqType)

| 타입 | 설명 | 종류 |
|------|------|------|
| `GET_PKG_INFO` | 패키지 정보 조회 | 읽기 |
| `GET_APP_INFO` | 앱 정보 조회 | 읽기 |
| `GET_CERT_INFO` | 인증서 정보 조회 | 읽기 |
| `GET_PKG_DEP_INFO` | 의존성 정보 조회 | 읽기 |
| `SET_PKG_INFO` | 패키지 정보 설정 | 쓰기 |
| `SET_CERT_INFO` | 인증서 정보 설정 | 쓰기 |
| `READ_QUERY` | 읽기 쿼리 실행 | 읽기 |
| `WRITE_QUERY` | 쓰기 쿼리 실행 | 쓰기 |
| `CREATE_DB` | DB 생성 | 쓰기 |
| `CREATE_CACHE` | 캐시 생성 | 내부 |
| `REMOVE_ALL_CACHE` | 전체 캐시 삭제 | 내부 |
| `COMMAND` | 커맨드 실행 | 쓰기 |

---

## 8. 보안

- **Cynara 권한 검사**: 쓰기 요청(`SET_PKG_INFO`, `SET_CERT_INFO`)에 대해 `http://tizen.org/privilege/packagemanager.admin` 권한 확인
- **소켓 크리덴셜**: Unix 도메인 소켓을 통한 PID/UID 전달
- **UID 변환**: 시스템 사용자(< REGULAR_USER)는 글로벌 사용자로 매핑
- **프로세스 역량(Capabilities)**: 데몬 시작 시 최소 권한으로 설정

---

## 9. Direct Access 모드

서버가 사용 불가능한 경우를 위한 폴백 메커니즘:

```
PkgInfoClient → 서버 연결 실패
→ libpkgmgr-info-server.so.0 동적 로드 (dlopen)
→ _request_handler_direct_access() 직접 호출
→ 서버 없이 DB 직접 접근
```

이 모드는 서버가 아직 시작되지 않았거나, 서버 프로세스가 비정상 종료된 경우에 사용된다.
