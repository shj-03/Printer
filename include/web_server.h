#pragma once

#include <Arduino.h>

class WebServerApp {
public:
    bool begin(uint16_t port = 80);
};

extern WebServerApp webServerApp;
