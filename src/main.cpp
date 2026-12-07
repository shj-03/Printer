#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>

#include "config.h"
#include "board_pins.h"
#include "storage_manager.h"
#include "camera_server.h"
#include "usb_printer.h"
#include "printer_controller.h"
#include "web_server.h"

static void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false); // Prevent latency spikes during G-code upload & MJPEG streaming

    bool configured = (strcmp(WIFI_SSID, "YOUR_WIFI_SSID") != 0 && strlen(WIFI_SSID) > 0);
    if (configured) {
        Serial.printf("[WIFI] Connecting to '%s'", WIFI_SSID);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
            delay(500);
            Serial.print(".");
        }
        Serial.println();
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WIFI] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
        if (MDNS.begin(MDNS_HOSTNAME)) {
            MDNS.addService("http", "tcp", WEB_SERVER_PORT);
            Serial.printf("[WIFI] mDNS ready: http://%s.local\n", MDNS_HOSTNAME);
        }
    } else {
        Serial.println("[WIFI] STA connection failed -> Starting AP fallback mode");
        WiFi.mode(WIFI_AP);
        WiFi.softAP(AP_FALLBACK_SSID, AP_FALLBACK_PASS);
        Serial.printf("[WIFI] AP SSID: %s | PASS: %s | IP: %s\n",
                      AP_FALLBACK_SSID, AP_FALLBACK_PASS, WiFi.softAPIP().toString().c_str());
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n========================================");
    Serial.println("  Ender-3 V3 SE ESP32-S3 Print Server");
    Serial.println("========================================");

    Serial.printf("[SYS] PSRAM: %s (%u bytes free)\n",
                  psramFound() ? "OK" : "NOT FOUND",
                  (unsigned)ESP.getFreePsram());

    // 1. Storage (MicroSD first, LittleFS fallback)
    storageManager.begin();

    // 2. Wi-Fi (STA with AP fallback)
    connectWiFi();

    // 3. Camera MJPEG server (port 81)
    cameraServer.begin(CAM_SERVER_PORT);

    // 4. USB Host for Ender-3 V3 SE (CH340 / CDC-ACM on Native USB-OTG port)
    usbPrinter.begin(PRINTER_BAUDRATE);

    // 5. Marlin G-code streamer & temperature controller
    printerController.begin();

    // 6. Main Web Dashboard & REST API (port 80)
    webServerApp.begin(WEB_SERVER_PORT);

    Serial.println("[SYS] Boot complete! Open the IP above in your browser.");
}

void loop() {
    // Everything runs asynchronously in FreeRTOS tasks (USB Host, Printer Controller, HTTP servers).
    // Auto-reconnect Wi-Fi if in STA mode and connection drops.
    static uint32_t lastCheck = 0;
    if (millis() - lastCheck > 10000) {
        lastCheck = millis();
        if (WiFi.getMode() == WIFI_STA && WiFi.status() != WL_CONNECTED) {
            Serial.println("[WIFI] Connection lost, reconnecting...");
            WiFi.reconnect();
        }
    }
    delay(500);
}
