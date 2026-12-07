#pragma once

#include <Arduino.h>

class CameraServer {
public:
    bool begin(uint16_t port = 81);
    bool isAvailable() const { return _available; }

private:
    bool _available = false;
};

extern CameraServer cameraServer;
