#pragma once

// ============================================================================
// Freenove / 일반 ESP32-S3-WROOM CAM (N16R8, USB-C 2포트 + SD슬롯) 핀맵
// ============================================================================

// OV2640 / OV3660 카메라 핀맵
#define CAM_PIN_PWDN    -1
#define CAM_PIN_RESET   -1
#define CAM_PIN_XCLK    15
#define CAM_PIN_SIOD    4
#define CAM_PIN_SIOC    5

#define CAM_PIN_D7      16  // Y9
#define CAM_PIN_D6      17  // Y8
#define CAM_PIN_D5      18  // Y7
#define CAM_PIN_D4      12  // Y6
#define CAM_PIN_D3      10  // Y5
#define CAM_PIN_D2      8   // Y4
#define CAM_PIN_D1      9   // Y3
#define CAM_PIN_D0      11  // Y2

#define CAM_PIN_VSYNC   6
#define CAM_PIN_HREF    7
#define CAM_PIN_PCLK    13

// MicroSD 카드 슬롯 (SD_MMC 1-bit 모드)
#define SD_MMC_CLK      39
#define SD_MMC_CMD      38
#define SD_MMC_D0       40

// 상태 LED (보드에 따라 GPIO 2 또는 미사용)
#define STATUS_LED_PIN  2
