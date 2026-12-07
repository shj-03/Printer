#pragma once

#include <Arduino.h>
#include <functional>

// ============================================================================
// ESP32-S3 Native USB-OTG Host -> Ender-3 V3 SE (CH340 / CH341 / CDC-ACM)
// ============================================================================
class UsbPrinter {
public:
    using LineCallback = std::function<void(const String& line)>;

    bool begin(uint32_t baudrate = 115200);
    bool isConnected() const;
    String getDeviceInfo() const;

    // G-code 한 줄 전송 (개행 자동 추가)
    bool sendLine(const String& line);
    // Raw 바이트 전송
    bool sendRaw(const uint8_t* data, size_t len);

    // 프린터로부터 수신된 라인 콜백 등록
    void onLineReceived(LineCallback cb);

    // 내부 FreeRTOS 태스크에서 호출
    void _usbLibTaskLoop();
    void _usbClientTaskLoop();

private:
    LineCallback _lineCb = nullptr;
    uint32_t _baudrate = 115200;
    volatile bool _connected = false;
    String _deviceInfo = "Disconnected";
};

extern UsbPrinter usbPrinter;
