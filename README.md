# F.F-Platform

## Project Purpose

SDV(Software-Defined Vehicle) 환경을 위한 C++17 기반 Feature Flag 플랫폼.  
기존 차량 소프트웨어를 재작성하지 않고, 각 기능을 독립 프로세스로 감싸서
생명주기 관리·기능 간 통신·동적 기능 제어를 중앙에서 처리한다.

<br>

## Requirements

- CMake 3.16+
- C++17
- Protobuf / gRPC
- Linux (fork/exec 기반)

<br>

## Architecture Principles

1. **기존 소프트웨어를 Feature로 감싼다** - 기존 소프트웨어를 수정하지 않고, Platform의 Feature 클래스로 래핑하여 통합한다.
2. **Platform이 Feature의 생명주기를 관리한다** - 실행, 종료, 모니터링, 재시작 등.
3. **Feature 간 통신을 Platform이 중개한다** - Event-Bus를 통한 느슨한 연결.
4. **Feature Flag 기능으로 Feature를 동적 제어한다** - Shadow Mode, Kill Switch, A/B Testing 등.

<br>

## Future Feature Flag Capabilities
- **Shadow Mode**: Feature를 실제 차량 제어 없이 시뮬레이션 실행
- **Kill Switch**: 문제 발견 시 특정 Feature 즉시 중단
- **A/B Testing**: 동일 Feature의 다른 버전을 선택적으로 실행
- **Gradual Rollout**: Feature를 차량군에 점진적으로 배포
