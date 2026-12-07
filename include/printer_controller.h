#pragma once

#include <Arduino.h>
#include <FS.h>
#include <vector>
#include <deque>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

enum class PrintState {
    IDLE,
    PRINTING,
    PAUSED,
    CANCELLING,
    ERROR
};

struct PrinterStatus {
    bool usbConnected = false;
    String usbDeviceInfo;
    PrintState state = PrintState::IDLE;
    String stateStr = "IDLE";

    float nozzleTemp = 0.0f;
    float nozzleTarget = 0.0f;
    float bedTemp = 0.0f;
    float bedTarget = 0.0f;

    String currentFile;
    size_t fileBytesSent = 0;
    size_t fileBytesTotal = 0;
    uint32_t linesSent = 0;
    uint32_t printElapsedSec = 0;
    String lastError;
};

class PrinterController {
public:
    bool begin();

    bool startPrint(const String& filename);
    bool pausePrint();
    bool resumePrint();
    bool cancelPrint();
    bool emergencyStop();

    // 수동 G-code 명령 큐에 추가 (대기 중 또는 일시정지 중 사용)
    bool enqueueCommand(const String& gcode);

    PrinterStatus getStatus();
    std::vector<String> getConsoleLog();

    // 내부 태스크 및 수신 콜백
    void _taskLoop();
    void _onPrinterLine(const String& line);

private:
    String cleanGcodeLine(const String& raw);
    void parseTemperature(const String& line);
    void appendLog(const String& entry);
    bool sendAndWaitOk(const String& cmd);
    void closePrintFile();

    SemaphoreHandle_t _mutex = nullptr;
    SemaphoreHandle_t _okSem = nullptr;

    PrintState _state = PrintState::IDLE;
    String _currentFile;
    File _printFile;
    size_t _fileBytesSent = 0;
    size_t _fileBytesTotal = 0;
    uint32_t _linesSent = 0;
    uint32_t _printStartMs = 0;
    uint32_t _pausedDurationMs = 0;
    uint32_t _pauseStartMs = 0;
    String _lastError;

    float _nozzleTemp = 0.0f;
    float _nozzleTarget = 0.0f;
    float _bedTemp = 0.0f;
    float _bedTarget = 0.0f;

    volatile bool _waitingOk = false;
    volatile uint32_t _lastActivityMs = 0;
    volatile bool _pauseRequested = false;
    volatile bool _resumeRequested = false;
    volatile bool _cancelRequested = false;

    std::deque<String> _cmdQueue;
    std::deque<String> _consoleLog;
    static constexpr size_t MAX_CONSOLE_LINES = 80;
};

extern PrinterController printerController;
