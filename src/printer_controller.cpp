#include "printer_controller.h"
#include "usb_printer.h"
#include "storage_manager.h"
#include "config.h"

PrinterController printerController;

static void printer_task(void* arg) {
    static_cast<PrinterController*>(arg)->_taskLoop();
}

static const char* stateToString(PrintState st) {
    switch (st) {
        case PrintState::IDLE:       return "IDLE";
        case PrintState::PRINTING:   return "PRINTING";
        case PrintState::PAUSED:     return "PAUSED";
        case PrintState::CANCELLING: return "CANCELLING";
        case PrintState::ERROR:      return "ERROR";
    }
    return "UNKNOWN";
}

bool PrinterController::begin() {
    _mutex = xSemaphoreCreateMutex();
    _okSem = xSemaphoreCreateBinary();

    usbPrinter.onLineReceived([this](const String& line) {
        this->_onPrinterLine(line);
    });

    xTaskCreatePinnedToCore(printer_task, "printer_ctrl", 6144, this, 6, nullptr, 1);
    return true;
}

void PrinterController::appendLog(const String& entry) {
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        _consoleLog.push_back(entry);
        while (_consoleLog.size() > MAX_CONSOLE_LINES) {
            _consoleLog.pop_front();
        }
        xSemaphoreGive(_mutex);
    }
}

void PrinterController::parseTemperature(const String& line) {
    // Typical Marlin format: "ok T:200.00 /200.00 B:60.00 /60.00 @:64 B@:0"
    int tIdx = line.indexOf("T:");
    if (tIdx >= 0) {
        float tCur = 0, tTar = 0;
        int slash = line.indexOf('/', tIdx);
        if (slash > tIdx) {
            tCur = line.substring(tIdx + 2, slash).toFloat();
            tTar = line.substring(slash + 1).toFloat();
        }
        float bCur = _bedTemp, bTar = _bedTarget;
        int bIdx = line.indexOf("B:", tIdx);
        if (bIdx >= 0) {
            int bSlash = line.indexOf('/', bIdx);
            if (bSlash > bIdx) {
                bCur = line.substring(bIdx + 2, bSlash).toFloat();
                bTar = line.substring(bSlash + 1).toFloat();
            }
        }
        if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            _nozzleTemp = tCur;
            _nozzleTarget = tTar;
            _bedTemp = bCur;
            _bedTarget = bTar;
            xSemaphoreGive(_mutex);
        }
    }
}

void PrinterController::_onPrinterLine(const String& line) {
    _lastActivityMs = millis();

    // Parse temperature updates from M105 or auto-report
    if (line.indexOf("T:") >= 0) {
        parseTemperature(line);
    }

    // Avoid flooding console with pure M105 responses during printing
    bool isTempOnly = line.startsWith("ok T:") || line.startsWith(" T:");
    if (!isTempOnly) {
        appendLog("< " + line);
    }

    // Check for Marlin flow-control acknowledgements
    if (line.startsWith("ok") || line == "ok") {
        if (_waitingOk) {
            _waitingOk = false;
            xSemaphoreGive(_okSem);
        }
    } else if (line.indexOf("busy:") >= 0) {
        // Printer is busy (e.g. M109/M190 heating or G28/G29 leveling) -> extend timeout!
        _lastActivityMs = millis();
    } else if (line.startsWith("Error:") || line.indexOf("Thermal Runaway") >= 0) {
        if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            _lastError = line;
            xSemaphoreGive(_mutex);
        }
    }
}

String PrinterController::cleanGcodeLine(const String& raw) {
    String s = raw;
    int commentIdx = s.indexOf(';');
    if (commentIdx >= 0) {
        s = s.substring(0, commentIdx);
    }
    s.trim();
    return s;
}

bool PrinterController::sendAndWaitOk(const String& cmd) {
    if (!usbPrinter.isConnected()) return false;

    xSemaphoreTake(_okSem, 0);
    _waitingOk = true;
    _lastActivityMs = millis();

    if (cmd != "M105") {
        appendLog("> " + cmd);
    }

    if (!usbPrinter.sendLine(cmd)) {
        _waitingOk = false;
        return false;
    }

    // Wait for 'ok', extending automatically if 'busy:' or temperature reports arrive
    while (_waitingOk) {
        if (xSemaphoreTake(_okSem, pdMS_TO_TICKS(250)) == pdTRUE) {
            return true;
        }
        if (!usbPrinter.isConnected() || _cancelRequested) {
            _waitingOk = false;
            return false;
        }
        if (millis() - _lastActivityMs > GCODE_OK_TIMEOUT_MS) {
            appendLog("! Timeout waiting for ok on: " + cmd);
            _waitingOk = false;
            return false;
        }
    }
    return true;
}

void PrinterController::closePrintFile() {
    if (_printFile) {
        _printFile.close();
    }
}

bool PrinterController::startPrint(const String& filename) {
    if (!usbPrinter.isConnected()) return false;

    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(500)) != pdTRUE) return false;
    if (_state != PrintState::IDLE && _state != PrintState::ERROR) {
        xSemaphoreGive(_mutex);
        return false;
    }

    File f = storageManager.openRead(filename);
    if (!f || f.size() == 0) {
        if (f) f.close();
        xSemaphoreGive(_mutex);
        return false;
    }

    _printFile = f;
    _currentFile = storageManager.sanitizeFilename(filename);
    _fileBytesTotal = f.size();
    _fileBytesSent = 0;
    _linesSent = 0;
    _printStartMs = millis();
    _pausedDurationMs = 0;
    _lastError = "";
    _pauseRequested = false;
    _resumeRequested = false;
    _cancelRequested = false;
    _state = PrintState::PRINTING;

    xSemaphoreGive(_mutex);
    appendLog("=== Start Print: " + _currentFile + " ===");
    return true;
}

bool PrinterController::pausePrint() {
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(300)) != pdTRUE) return false;
    bool ok = (_state == PrintState::PRINTING);
    if (ok) _pauseRequested = true;
    xSemaphoreGive(_mutex);
    return ok;
}

bool PrinterController::resumePrint() {
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(300)) != pdTRUE) return false;
    bool ok = (_state == PrintState::PAUSED);
    if (ok) _resumeRequested = true;
    xSemaphoreGive(_mutex);
    return ok;
}

bool PrinterController::cancelPrint() {
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(300)) != pdTRUE) return false;
    bool ok = (_state == PrintState::PRINTING || _state == PrintState::PAUSED);
    if (ok) _cancelRequested = true;
    xSemaphoreGive(_mutex);
    return ok;
}

bool PrinterController::emergencyStop() {
    _cancelRequested = true;
    appendLog("!!! EMERGENCY STOP (M112) !!!");
    return usbPrinter.sendLine("M112");
}

bool PrinterController::enqueueCommand(const String& gcode) {
    String clean = cleanGcodeLine(gcode);
    if (clean.isEmpty()) return false;
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(300)) != pdTRUE) return false;
    if (_cmdQueue.size() < 20) {
        _cmdQueue.push_back(clean);
        xSemaphoreGive(_mutex);
        return true;
    }
    xSemaphoreGive(_mutex);
    return false;
}

PrinterStatus PrinterController::getStatus() {
    PrinterStatus st;
    st.usbConnected = usbPrinter.isConnected();
    st.usbDeviceInfo = usbPrinter.getDeviceInfo();

    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        st.state = _state;
        st.stateStr = stateToString(_state);
        st.nozzleTemp = _nozzleTemp;
        st.nozzleTarget = _nozzleTarget;
        st.bedTemp = _bedTemp;
        st.bedTarget = _bedTarget;
        st.currentFile = _currentFile;
        st.fileBytesSent = _fileBytesSent;
        st.fileBytesTotal = _fileBytesTotal;
        st.linesSent = _linesSent;
        st.lastError = _lastError;

        if (_state == PrintState::PRINTING) {
            st.printElapsedSec = (millis() - _printStartMs - _pausedDurationMs) / 1000;
        } else if (_state == PrintState::PAUSED) {
            st.printElapsedSec = (_pauseStartMs - _printStartMs - _pausedDurationMs) / 1000;
        }
        xSemaphoreGive(_mutex);
    }
    return st;
}

std::vector<String> PrinterController::getConsoleLog() {
    std::vector<String> out;
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        out.assign(_consoleLog.begin(), _consoleLog.end());
        xSemaphoreGive(_mutex);
    }
    return out;
}

void PrinterController::_taskLoop() {
    uint32_t lastTempPoll = 0;

    while (true) {
        // 1. If USB disconnected during print, abort safely
        if (!usbPrinter.isConnected()) {
            if (_state == PrintState::PRINTING || _state == PrintState::PAUSED) {
                if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
                    closePrintFile();
                    _state = PrintState::ERROR;
                    _lastError = "USB Printer Disconnected during print";
                    xSemaphoreGive(_mutex);
                }
                appendLog("! USB disconnected during print!");
            }
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }

        // 2. Handle Cancel request
        if (_cancelRequested) {
            _cancelRequested = false;
            if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
                _state = PrintState::CANCELLING;
                closePrintFile();
                xSemaphoreGive(_mutex);
            }
            appendLog("=== Cancelling Print ===");
            sendAndWaitOk("M104 S0");
            sendAndWaitOk("M140 S0");
            sendAndWaitOk("M106 S0");
            sendAndWaitOk("G91");
            sendAndWaitOk("G1 Z10 F600");
            sendAndWaitOk("G90");
            sendAndWaitOk("G28 X Y");
            sendAndWaitOk("M84");

            if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
                _state = PrintState::IDLE;
                _currentFile = "";
                _fileBytesSent = 0;
                _fileBytesTotal = 0;
                xSemaphoreGive(_mutex);
            }
            continue;
        }

        // 3. Handle Pause request
        if (_pauseRequested && _state == PrintState::PRINTING) {
            _pauseRequested = false;
            appendLog("=== Pausing Print ===");
            sendAndWaitOk("M400");
            sendAndWaitOk("G91");
            sendAndWaitOk("G1 E-2 F1800");
            sendAndWaitOk("G1 Z10 F600");
            sendAndWaitOk("G90");
            sendAndWaitOk("G1 X0 Y200 F3000");

            if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
                _state = PrintState::PAUSED;
                _pauseStartMs = millis();
                xSemaphoreGive(_mutex);
            }
            continue;
        }

        // 4. Handle Resume request
        if (_resumeRequested && _state == PrintState::PAUSED) {
            _resumeRequested = false;
            appendLog("=== Resuming Print ===");
            sendAndWaitOk("G91");
            sendAndWaitOk("G1 Z-10 F600");
            sendAndWaitOk("G1 E2 F1800");
            sendAndWaitOk("G90");

            if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
                _pausedDurationMs += (millis() - _pauseStartMs);
                _state = PrintState::PRINTING;
                xSemaphoreGive(_mutex);
            }
            continue;
        }

        // 5. Process any queued manual commands (allowed anytime, even mid-print for temp/fan)
        String manualCmd;
        if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            if (!_cmdQueue.empty()) {
                manualCmd = _cmdQueue.front();
                _cmdQueue.pop_front();
            }
            xSemaphoreGive(_mutex);
        }
        if (!manualCmd.isEmpty()) {
            sendAndWaitOk(manualCmd);
        }

        // 6. Periodic M105 temperature polling
        if (millis() - lastTempPoll >= TEMP_POLL_INTERVAL_MS) {
            lastTempPoll = millis();
            sendAndWaitOk("M105");
        }

        // 7. Stream next G-code line if PRINTING
        if (_state == PrintState::PRINTING) {
            if (_printFile && _printFile.available()) {
                String rawLine = _printFile.readStringUntil('\n');
                size_t pos = _printFile.position();

                if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
                    _fileBytesSent = pos;
                    xSemaphoreGive(_mutex);
                }

                String cmd = cleanGcodeLine(rawLine);
                if (!cmd.isEmpty()) {
                    if (sendAndWaitOk(cmd)) {
                        if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
                            _linesSent++;
                            xSemaphoreGive(_mutex);
                        }
                    }
                }
            } else {
                // Finished!
                appendLog("=== Print Completed: " + _currentFile + " ===");
                if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
                    closePrintFile();
                    _fileBytesSent = _fileBytesTotal;
                    _state = PrintState::IDLE;
                    xSemaphoreGive(_mutex);
                }
            }
        } else {
            vTaskDelay(pdMS_TO_TICKS(25));
        }
    }
}
