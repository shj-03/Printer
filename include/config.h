#pragma once

// 개인 Wi-Fi / 비밀번호는 include/secrets.h 에서 관리합니다 (.gitignore 적용)
#if __has_include("secrets.h")
#include "secrets.h"
#endif

// ============================================================================
// Wi-Fi 기본값 (secrets.h 가 없을 때 사용되는 fallback)
// ============================================================================
#ifndef WIFI_SSID
#define WIFI_SSID           "YOUR_WIFI_SSID"
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD       "YOUR_WIFI_PASSWORD"
#endif

// Wi-Fi 연결 실패 시 생성되는 임시 AP(핫스팟) 설정
#define AP_FALLBACK_SSID    "Ender3-Server-Setup"
#define AP_FALLBACK_PASS    "12345678"
#define WIFI_CONNECT_TIMEOUT_MS 15000

// mDNS 호스트네임 (같은 Wi-Fi에서 http://ender.local 로 접속 가능)
#define MDNS_HOSTNAME       "ender"

// ============================================================================
// 웹 서버 보안 설정 (추후 외부 인터넷 접속 시 secrets.h에서 반드시 설정하세요!)
// ============================================================================
#ifndef WEB_AUTH_PASSWORD
#define WEB_AUTH_PASSWORD   ""
#endif

// 웹 서버 포트 (메인 UI/API: 80, 카메라 MJPEG 스트림: 81)
#define WEB_SERVER_PORT     80
#define CAM_SERVER_PORT     81

// ============================================================================
// Ender-3 V3 SE 프린터 통신 설정
// ============================================================================
#define PRINTER_BAUDRATE    115200
#define TEMP_POLL_INTERVAL_MS 2000
#define GCODE_OK_TIMEOUT_MS   30000  // 일반 명령 응답 타임아웃 (busy 수신 시 자동 연장)

// 업로드된 G-code 저장 폴더 (SD 카드 또는 LittleFS 내)
#define GCODE_DIR           "/gcodes"
