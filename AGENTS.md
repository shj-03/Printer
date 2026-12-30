# AGENTS.md — 프로젝트 컨텍스트 및 작업 인수인계 (자동 로드됨)

이 파일은 다른 PC에서 Antigravity(또는 다른 코딩 에이전트)로 프로젝트를 이어서 작업할 때 **현재 진행 단계, 확정된 설계 결정, 상세 대화 기록 위치**를 자동으로 불러오기 위한 문서입니다.

- **상세 대화 및 조사 기록**: `docs/CHAT_HISTORY.md` 를 반드시 참고하세요.
- 사용자가 다른 컴퓨터에서 `"이어서 진행하자"` 또는 `"3단계 진행해"`라고 요청하면, 아래 로드맵과 확정 규격에 맞춰 **3단계부터** 바로 이어서 진행하면 됩니다.
- 작업 후 사용자가 업로드(push)를 요청하면 이 파일(`AGENTS.md`)의 진행 상태와 `docs/CHAT_HISTORY.md`도 함께 최신 상태로 업데이트해 커밋하세요.

---

## 1. 프로젝트 목표 및 하드웨어 환경
- **보드**: ESP32-S3 N16R8 CAM (16MB QIO Flash + 8MB OPI PSRAM, OV2640/OV3660 카메라, MicroSD 슬롯, USB-C 2포트)
- **프린터**: Creality Ender-3 V3 SE (Marlin 펌웨어, CH340 USB-to-Serial 115200 bps)
- **연결 구조**:
  - ESP32-S3 Native USB-OTG 포트(`GPIO 19/20`, Host 모드) ↔ Ender-3 V3 SE 전면 USB-C 포트 *(주의: C-to-C 직결 시 CC 저항 문제로 인식 실패 가능성이 높으므로 `USB-C to A OTG 젠더 + USB-A to C 케이블` 권장, 필요 시 5V 역전원 차단)*
  - ESP32-S3 전원은 별도 5V 어댑터(UART USB-C 포트)로 공급
  - G-code 파일은 ESP32의 MicroSD(우선) / LittleFS(폴백)에 저장 후 USB 시리얼로 한 줄씩 실시간 스트리밍 출력

---

## 2. 4단계 진행 로드맵 및 현재 상태

- [x] **1단계: 전체 폴더 구조와 필요한 라이브러리 설계** *(완료)*
- [x] **2단계: 웹 프론트엔드(`web/index.html` & `include/web_ui.h`) 작성** *(완료)*
- [ ] **3단계: ESP32-S3 웹서버 + 상태/콘솔 폴링 API + MicroSD 파일 API 구현** *(다음 진행할 단계)*
- [ ] **4단계: USB Host 시리얼 스트리밍 고도화(`M155`, 남은 시간, 멀티라인 명령) 및 `//action:` 양방향 파싱 구현** *(대기)*

---

## 3. 사용자와 합의된 핵심 설계 결정 (임의 변경 금지)

1. **통신 백엔드 방식 (1번 방식 채택)**:
   - 무거운 외부 `ESPAsyncWebServer` / WebSocket을 쓰지 않고, **ESP-IDF 순정 내장 `esp_http_server` + 1.5초 경량 HTTP 폴링**을 사용한다 (장시간 출력 안정성 최우선, 외부 라이브러리는 `ArduinoJson ^7.0.0` 1개만 유지).
   - 카메라 MJPEG 서버는 포트 `81`(`camera_server.cpp`), 메인 웹/REST API는 포트 `80`(`web_server.cpp`)으로 분리한다.
2. **실전 다이어트형 UI/기능 구성**:
   - **포함한 핵심 기능**:
     - Mainsail/Fluidd 스타일 반응형 3컬럼 다크 모드 (`web/index.html` 원본 수정 시 항상 `include/web_ui.h`의 `PROGMEM` 문자열과 동기화할 것)
     - 상단 고정 헤더: **서버 통신 상태 배지**, **프린터 USB 연결 배지**, 우측 **`비상 정지 (M112)` 즉시 전송 버튼**
     - 좌측: 출력 상태/진행률/경과·예상 남은 시간/전송 라인, `[일시정지]`, `[재개]`, `[출력 취소]`, 카메라 스트림(`[재생/일시정지]`, `[새로고침]`, `[스냅샷]`)
     - 중앙: 노즐·베드 현재/목표 온도 및 `PLA(200/60)`·`PETG(240/80)`·`냉각(0)` 프리셋, 이동 단위(`0.1 / 1 / 10 / 50mm`) 축 이동 + 홈(`G28`, `XY 홈`, `Z 홈`) + **`모터 해제 (M84)`**, 필라멘트 압출/후퇴(`5 / 10 / 25mm`, **170°C 미만 저온 보호 가드** 및 **출력 중 이동·압출 잠금**)
     - 우측: MicroSD 드래그 앤 드롭 업로드(Raw 바이너리 스트리밍), 파일 목록(파일명·용량), **`[출력 시작]` / `[출력 취소]` / `[삭제]` 실수 방지 커스텀 확인 모달 팝업**, 색상 구분 G-code 터미널(`↑`/`↓` 히스토리 지원)
   - **의도적으로 제외한 과잉 기능**:
     - 실시간 온도 변화 그래프(Canvas/SVG 차트) 제외
     - 출력 중 속도(`M220`)·유량(`M221`)·쿨링 팬(`M106`) 슬라이더 제외
     - 배선하지 않는 인클로저 환기 팬 / 외부 LED GPIO 제어 카드 제외
     - 파일 목록의 업로드 날짜 및 이를 위한 NTP 시간 동기화 제외
3. **본체 패널 양방향 연동 (`//action:*`) 정책**:
   - Ender-3 V3 SE 순정 펌웨어에서는 `HOST_ACTION_COMMANDS`가 비활성화되어 있을 가능성이 높지만, **일단 코드로 `//action:pause`, `//action:resume`, `//action:cancel` 파싱 및 상태 동기화를 구현**해 두고 추후 실제 프린터 연결 테스트 결과에 따라 유지/삭제를 결정하기로 함.

---

## 4. 프론트엔드(`web/index.html`) ↔ 백엔드(3·4단계) HTTP API 규격

3·4단계 구현 시 이미 완성된 `web/index.html`이 호출하는 아래 스펙을 정확히 맞춰야 합니다:

- `GET /` : `include/web_ui.h` (`INDEX_HTML`) 반환
- `GET /api/status` :
  ```json
  {
    "ip": "192.168.0.42",
    "usbConnected": true,
    "usbDevice": "CH340 (1A86:7523)",
    "state": "IDLE|PRINTING|PAUSED|CANCELLING|ERROR",
    "nozzleTemp": 200.1,
    "nozzleTarget": 200.0,
    "bedTemp": 60.0,
    "bedTarget": 60.0,
    "currentFile": "benchy.gcode",
    "fileBytesSent": 1512000,
    "fileBytesTotal": 3558000,
    "linesSent": 18420,
    "elapsedSec": 1458,
    "remainingSec": 1972,
    "lastError": "",
    "lastAction": "//action:pause",
    "storageType": "MicroSD",
    "storageUsed": 14889779,
    "storageTotal": 31914983424,
    "cameraOk": true,
    "camPort": 81
  }
  ```
- `GET /api/console` : `{ "lines": ["> G28", "< ok", "< //action:pause"] }`
- `GET /api/files` : `{ "files": [{ "name": "benchy.gcode", "size": 3558000 }] }`
- `POST /api/upload?name=<url_encoded>` : Raw body 청크를 받아 MicroSD `/gcodes/<cleanName>`에 스트리밍 저장
- `DELETE /api/files?name=<url_encoded>` : 파일 삭제
- `POST /api/print/start?name=<url_encoded>` / `POST /api/print/pause` / `POST /api/print/resume` / `POST /api/print/cancel`
- `POST /api/print/estop` : **큐를 기다리지 않고 즉시 `M112` 최우선 전송** 및 스트리밍 중단
- `POST /api/command` : `text/plain` 바디 지원. **개행(`\n`)으로 구분된 멀티라인 G-code**(예: 조그 이동 `G91\nG1 X10 F3000\nG90`, 예열 `M104 S200\nM140 S60`, 압출 `M83\nG1 E10 F300\nM82`)를 줄 단위로 분리해 명령 큐에 모두 넣어야 함! *(기존 `web_server.cpp` / `printer_controller.cpp` 점검·보완 필수 포인트)*
