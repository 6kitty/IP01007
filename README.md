# 네트워크보안과프로그래밍실습 - SWUmart Home 온도 모니터링 시스템

TCP 소켓 프로그래밍 기반의 스마트홈 온도 모니터링 시스템입니다. I/O 멀티플렉싱(`select()`)을 활용한 다중 클라이언트 서버 구조로 구현되었습니다.

## 시스템 구조

```
Commander (Port 8080)  ──┐
                         ├──→  Coordinator (Server)  ──→  온도 상태 관리
Monitor  (Port 8081)   ──┘
```

| 구성 요소 | 역할 | 포트 |
|-----------|------|------|
| **Coordinator** | 중앙 서버. 두 클라이언트의 요청을 `select()` 기반 I/O 멀티플렉싱으로 동시 처리 | 8080, 8081 |
| **Commander** | 대화형 클라이언트. 온도 조회(QUERY) 및 경계값 설정(CONFIGURE) 명령 전송 | 8080 |
| **Monitor** | 폴링 클라이언트. 3초 간격으로 온도 안전 여부(POLLING) 확인 | 8081 |

## 프로토콜

**QUERY** - 현재 온도 및 경계값 조회
```
요청: QUERY
응답: Current temperature: 25C, Upper bound: 30C, Lower bound: -5C
```

**CONFIGURE** - 온도 경계값 설정
```
요청: CONFIGURE UPPER_BOUND 20
응답: Upper bound: 20C

요청: CONFIGURE LOWER_BOUND -7
응답: Lower bound: -7C
```

**POLLING** - 온도 안전 상태 확인
```
요청: POLLING
응답: safe / warning
```

## 파일 구조

```
[NetProject]_files/
├── Commander.c       # Commander 클라이언트 소스
├── Commander         # Commander 실행 파일
├── Coordinator.c     # Coordinator 서버 소스
├── Coordinator       # Coordinator 실행 파일
├── Monitor.c         # Monitor 클라이언트 소스
└── Monitor           # Monitor 실행 파일
[NetProject]_report.pdf   # 프로젝트 보고서 (구현 설명, Wireshark 패킷 캡처 포함)
```

## 빌드 및 실행

### 컴파일

```bash
cd [NetProject]_files
gcc Commander.c -o Commander
gcc Coordinator.c -o Coordinator
gcc Monitor.c -o Monitor
```

### 실행

터미널 3개에서 순서대로 실행합니다.

```bash
# 터미널 1 - 서버 실행
./Coordinator

# 터미널 2 - Monitor 실행
./Monitor

# 터미널 3 - Commander 실행
./Commander
```

Commander 실행 후 프롬프트에서 명령어를 입력합니다:
```
SWUmart Home >> QUERY
SWUmart Home >> CONFIGURE UPPER_BOUND 20
SWUmart Home >> CONFIGURE LOWER_BOUND -7
```

## 구현 환경

- **언어**: C
- **OS**: Ubuntu 22.04.5 LTS (WSL)
- **컴파일러**: GCC
- **인코딩**: UTF-8
