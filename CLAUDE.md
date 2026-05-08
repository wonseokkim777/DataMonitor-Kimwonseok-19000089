# CLAUDE.md — DataMonitor

## 프로젝트 개요

주문 및 시료 재고 현황을 실시간으로 표시하는 Windows 콘솔 POC입니다.
C++17, Visual Studio 2022 (v143), x64 전용입니다.

## 빌드

```cmd
msbuild DataMonitor\DataMonitor.vcxproj /p:Configuration=Debug /p:Platform=x64
```

출력: `DataMonitor\x64\Debug\DataMonitor.exe`

## 아키텍처

| 파일 | 역할 |
|------|------|
| `main.cpp` | 진입점. 100ms 폴링 루프로 키 입력 감지, 2초마다 `tick()` → `render()` 호출 |
| `DataStore.h` | 인메모리 Mock 엔진. `tick()` 1회 호출 = 1 시뮬레이션 스텝 |
| `ConsoleUI.h` | Windows Console API 렌더러. 커서를 (0,0)으로 이동 후 전체 화면 덮어쓰기 |

## 핵심 설계 결정

### 한국어 문자열 처리
MSVC는 CP-949(시스템 코드 페이지)로 소스 파일을 읽으므로, 한국어 문자열 리터럴은
UTF-8 hex 이스케이프(`\xEC\xA3\xBC` 등)로 작성되어 있습니다.
`ConsoleUI` 생성자에서 `SetConsoleOutputCP(CP_UTF8)` 호출 후 `WriteConsoleA`로 출력합니다.
한국어를 추가할 때 반드시 UTF-8 hex 이스케이프를 사용하거나, vcxproj에 `/utf-8` 플래그가
이미 추가되어 있으므로 일반 한국어 리터럴을 사용해도 됩니다.

### NOMINMAX
`Windows.h`가 `min`/`max` 매크로를 정의하여 `std::max`와 충돌합니다.
`main.cpp`와 `ConsoleUI.h` 양쪽에 `#define NOMINMAX`가 선언되어 있습니다.
Windows.h를 include하는 새 파일에는 반드시 동일하게 선언하세요.

### 깜빡임 없는 갱신
`SetConsoleCursorPosition(hOut_, {0,0})`으로 커서를 맨 위로 이동한 뒤
전체 내용을 덮어씁니다. 별도의 화면 클리어(`system("cls")`)를 호출하지 않습니다.

## 확장 가이드

### Mock → 실제 DB 연동

`DataStore::tick()`을 다음과 같이 교체하면 됩니다.

```cpp
void tick() {
    // SQL Server 예시 (ODBC 또는 사내 래퍼 사용)
    orders_  = DB::queryOrders("SELECT TOP 12 ... WHERE status <> 'DONE'");
    samples_ = DB::querySamples("SELECT * FROM sample_inventory");
    lastUpdate_ = nowStr();
}
```

### 갱신 주기 변경

`main.cpp`의 루프 반복 횟수를 변경합니다.

```cpp
// 현재: 20회 × 100ms = 2초
for (int i = 0; i < 20; ++i) { ... Sleep(100); }

// 5초로 변경: 50회 × 100ms
for (int i = 0; i < 50; ++i) { ... Sleep(100); }
```

### 시료 항목 추가/수정

`DataStore::init()` 내 `inits[]` 배열에 항목을 추가합니다.

```cpp
{"신규시료명", 초기재고, 최소기준수량, "보관위치"},
```

### 상태 임계값 변경

`DataStore::calcStatus()`의 조건을 수정합니다.

```cpp
static SampleStatus calcStatus(const SampleItem& s) {
    if (s.stock == 0)             return SampleStatus::OUT_OF_STOCK;
    if (s.stock < s.minStock / 2) return SampleStatus::CRITICAL;  // 50% 미만 → 위험
    if (s.stock < s.minStock)     return SampleStatus::LOW;        // 기준 미만 → 부족
    return SampleStatus::NORMAL;
}
```

## 주의사항

- 콘솔 창 크기가 110 열 미만이면 레이아웃이 밀립니다. `ConsoleUI` 생성자에서 창 크기를 강제 설정하고 있으나, 일부 터미널 에뮬레이터에서는 무시될 수 있습니다.
- 단일 스레드 구조이므로 DB 쿼리 지연이 있을 경우 갱신이 블로킹됩니다. 실제 연동 시 `std::thread` 또는 `std::async`로 비동기 처리를 고려하세요.
