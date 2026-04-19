# 주요 결정 기록 (Architecture / Policy)

아키텍트와 개발 간 **합의한 중요한 결정**만 짧게 남긴다.  
상세 설계·원칙은 [ARCHITECTURE.md](./ARCHITECTURE.md)를 본다.

## 기록 형식

아래 블록을 복사해 **최신 항목이 위**에 오도록 추가한다.

```markdown
### YYYY-MM-DD — 제목 (한 줄)

- **결정**: 무엇을 했는지
- **근거**: 왜 그렇게 했는지
- **영향**: 코드·설정·테스트·다이어그램 중 무엇이 바뀌는지 (선택)
- **관련**: 이슈/PR/커밋/파일 경로 (선택)
```

---

## 기록

### 2026-04-17 — Unleash C++ SDK 결함 패치 (빈 toggle 배열 처리)

- **결정**: `third_party/unleash/src/toggleFetcher.cpp`의 "빈 응답 무시" 로직을 제거하고, 서버가 200 OK로 반환한 toggle 배열은 크기와 무관하게 항상 `_flagStore`에 반영하도록 수정한다.
- **문제점**: SDK 원본 코드가 `if (toggleSet->size()) { ... }` 조건으로 **빈 배열(`{"toggles":[]}`)을 무시**하고 있었다. Unleash **Frontend API**는 활성화된 toggle만 반환하므로, "전체 OFF" 상태는 빈 배열로 돌아온다. SDK가 이를 무시하여 마지막 ON 상태가 계속 유지되었고, **차량에서 "OFF" 명령이 적용되지 않는 현상**이 발생했다.
- **근거**: 
  - feature flag 시스템은 **"서버가 보낸 최신 상태를 반드시 반영"** 하는 것이 기본 원칙.
  - "빈 응답 = 이전 상태 유지"라는 방어 로직은 Frontend API 맥락에서 오히려 안전을 해친다 (비상 OFF 명령 무시 등).
  - 진짜 "상태 변경 없음"은 HTTP 304로 서버가 명확히 알려주며, 상위 레이어에서 이미 분기 처리됨.
- **교훈**: 외부 SDK를 차량 시스템에 도입할 때는 **API 계약을 SDK가 어떻게 해석하는지 반드시 검증**해야 한다. `size() > 0` 같은 부주의한 조건 한 줄이 실제 차량 안전 이슈로 이어질 수 있다.
- **후속 과제 (TODO)**: 현재는 브랜치 상태에서 SDK 소스를 직접 패치해 운영 중. 다음 중 하나로 정리 필요.
  1. **자체 구현(UnleashFetcher)으로 교체** — 단순 HTTP GET + JSON 파싱 + on/off 맵 (약 150~200 LOC). SDK 전체 제거 가능. 단순 on/off용으로는 가장 깔끔.
  2. **Client API(`/api/client/features`) 전환** — 빈 배열 문제가 구조적으로 발생하지 않아 SDK 원본 복원 가능.
  3. **현재 패치 유지** — 업스트림 업그레이드 시 덮일 위험.
- **선택 기준**: A/B 테스트·Canary·Shadow 같은 **strategies 기반 고급 기능을 쓸 계획**이면 SDK(1, 2 경로)가 유리. 단순 on/off로 끝낼 거면 자체 구현(1번)이 안전.
- **영향**: `third_party/unleash/src/toggleFetcher.cpp` 수정 (`[SDV-PATCH]` 주석 마킹).
- **관련**: `third_party/unleash/src/toggleFetcher.cpp`, `src/Platform/CenterCommunication/src/Signal.cpp`

### 2026-04-17 — 단위 테스트 제거, 테스트 UI(Nginx) 도입

- **결정**: C++ 단위 테스트(`tests/` 디렉토리)를 전면 제거하고, Unleash REST API 기반의 **정적 웹 테스트 UI**를 `docker/test-ui/`에 Nginx 컨테이너로 구축한다.
- **근거**: 단위 테스트는 Unleash SDK 통합 이후 현실적 가치가 낮아졌다. E2E 검증은 실제 Unleash 서버와 연동하는 UI 기반 시나리오 테스트가 더 효과적이다. 테스트 UI는 경량(Nginx + 정적 HTML/JS)으로 시작하되, 향후 복잡한 테스트 로직이 필요하면 **Spring 프레임워크로 전환**한다.
- **영향**: `tests/` 삭제, `CMakeLists.txt`에서 `add_subdirectory(tests)` 제거. `docker/test-ui/` 생성 (Dockerfile, nginx.conf, index.html). `docker-compose.yml`에 `test-ui` 서비스 추가 (포트 8080).
- **관련**: `docker/test-ui/`, `docker/docker-compose.yml`

### 2026-04-17 — 운영 파라미터 하드코딩 금지 원칙

- **결정**: 타이밍(폴링 주기, 메트릭 전송 주기), URL, 토큰 등 **운영 파라미터는 소스 코드에 하드코딩하지 않는다.** 반드시 설정 파일(`SdvPlatform.conf`)에서 읽어야 한다.
- **근거**: 하드코딩은 재빌드 없이 값을 변경할 수 없고, 환경(개발/테스트/양산)마다 다른 값이 필요할 때 대응이 불가능하다. Configuration-Driven 원칙의 확장.
- **영향**: `unleash_poll_sec`, `unleash_metric_sec` 설정 항목 추가. Signal 생성자에 간격 파라미터 추가. 기존 하드코딩(15초/60초) 제거.
- **관련**: `config/SdvPlatform.conf`, `Signal.h`, `Signal.cpp`

### 2026-04-17 — Unleash SDK 통합, Signal 데몬 단일화

- **결정**: SignalReceiver + SignalSender를 제거하고, Signal 클래스 하나로 통합하여 Unleash C++ SDK를 래핑한다.
- **근거**: 외부 Feature Flag 관리를 Unleash 오픈소스로 전환. HTTP stub 2개(Receiver/Sender)를 SDK 래핑 데몬 1개로 단순화.
- **영향**: `Signal.h/.cpp` 재작성, `SignalReceiver/SignalSender` 삭제, `SdvPlatform.conf`에서 통합, `CMakeLists.txt` 업데이트. `FeatureEvaluator`는 변경 없음(동일 파일 포맷 유지).
- **관련**: `feature/unleash-integration` 브랜치, `third_party/unleash/`

### 2026-04-16 — Feature 기본 OFF, FLAG_ON 대기 방식으로 변경

- **결정**: Flag 초기값을 ON → OFF로 변경. Feature는 시작 시 즉시 종료하지 않고, EventBus에 등록 후 FLAG_ON 수신까지 유휴 대기.
- **근거**: Feature Flag 플랫폼의 본질에 부합. 프로세스 재시작 없이 동적 on/off 제어 가능.
- **영향**: `Flag.cpp`, `Feature.cpp`, 자식 Feature 3개(Adas, EvEnergy, Navigation) execute() 내 flag 체크 추가. QuitTheSystem 이벤트 처리 제거.

### 2026-04-16 — 차량 HPC 배포 원칙 명문화

- **결정**: 이 플랫폼은 차량 HPC(Linux)에서 동작하며, 테스트 프로그램/관리 UI/외부 서버는 차량 OS에서 실행하지 않는다.
- **근거**: 차량 시스템 격리 원칙. 차량 내부는 플랫폼 구성요소만, 외부 시스템(Unleash 서버, Web UI)은 별도 Docker/클라우드에서 운영.
- **영향**: `ARCHITECTURE.md`에 Deployment Target 섹션 추가.

### 2026-03-21 — 주요 결정은 Markdown에 누적

- **결정**: 앞으로 주요 아키텍처·정책 결정은 본 파일(`markdown/Decisions.md`)에 기록한다.
- **근거**: LLM/세션이 바뀌어도 저장소가 단일 진실 공급원이 되도록 한다.
- **영향**: `ARCHITECTURE.md`와 역할 분리 — 큰 그림은 ARCHITECTURE, “언제 무엇을 결정했는지”는 본 파일.

<!-- 새 결정은 위 블록 바로 아래에 추가 -->
