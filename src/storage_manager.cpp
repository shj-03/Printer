#include "storage_manager.h"
#include "board_pins.h"
#include "config.h"

#include <SD_MMC.h>
#include <LittleFS.h>

StorageManager storageManager;

bool StorageManager::begin() {
    // 1. Try MicroSD card first (SD_MMC 1-bit mode on Freenove ESP32-S3-WROOM CAM)
    SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);
    if (SD_MMC.begin("/sdcard", true, false, SDMMC_FREQ_DEFAULT)) {
        uint8_t cardType = SD_MMC.cardType();
        if (cardType != CARD_NONE) {
            _useSD = true;
            _fs = &SD_MMC;
            Serial.printf("[STORAGE] MicroSD mounted! Total: %llu MB, Used: %llu MB\n",
                          SD_MMC.totalBytes() / (1024ULL * 1024ULL),
                          SD_MMC.usedBytes() / (1024ULL * 1024ULL));
        }
    }

    // 2. Fallback to internal 16MB Flash (LittleFS)
    if (!_useSD) {
        Serial.println("[STORAGE] MicroSD not found -> falling back to LittleFS (Flash)");
        if (!LittleFS.begin(true)) {
            Serial.println("[STORAGE] ERROR: LittleFS mount failed!");
            return false;
        }
        _fs = &LittleFS;
        Serial.printf("[STORAGE] LittleFS mounted! Total: %llu KB, Used: %llu KB\n",
                      (uint64_t)LittleFS.totalBytes() / 1024ULL,
                      (uint64_t)LittleFS.usedBytes() / 1024ULL);
    }

    if (!_fs->exists(GCODE_DIR)) {
        _fs->mkdir(GCODE_DIR);
    }
    return true;
}

uint64_t StorageManager::totalBytes() const {
    if (_useSD) return SD_MMC.totalBytes();
    return LittleFS.totalBytes();
}

uint64_t StorageManager::usedBytes() const {
    if (_useSD) return SD_MMC.usedBytes();
    return LittleFS.usedBytes();
}

String StorageManager::sanitizeFilename(const String& rawName) const {
    String s = rawName;
    // Strip any path components
    int lastSlash = max(s.lastIndexOf('/'), s.lastIndexOf('\\'));
    if (lastSlash >= 0) {
        s = s.substring(lastSlash + 1);
    }
    String clean;
    clean.reserve(s.length());
    for (size_t i = 0; i < s.length(); ++i) {
        char c = s[i];
        if (isalnum((unsigned char)c) || c == '.' || c == '-' || c == '_' || c == ' ') {
            clean += c;
        }
    }
    clean.trim();
    if (clean.isEmpty() || clean.startsWith(".")) {
        clean = "upload.gcode";
    }
    if (clean.length() > 64) {
        clean = clean.substring(0, 64);
    }
    return clean;
}

String StorageManager::fullPath(const String& filename) const {
    String clean = sanitizeFilename(filename);
    return String(GCODE_DIR) + "/" + clean;
}

std::vector<GcodeFileInfo> StorageManager::listGcodeFiles() {
    std::vector<GcodeFileInfo> list;
    if (!_fs) return list;

    File dir = _fs->open(GCODE_DIR);
    if (!dir || !dir.isDirectory()) return list;

    File entry = dir.openNextFile();
    while (entry) {
        if (!entry.isDirectory()) {
            String name = String(entry.name());
            int slash = name.lastIndexOf('/');
            if (slash >= 0) name = name.substring(slash + 1);

            String lower = name;
            lower.toLowerCase();
            if (lower.endsWith(".gcode") || lower.endsWith(".gco") || lower.endsWith(".gc")) {
                list.push_back({name, entry.size()});
            }
        }
        entry.close();
        entry = dir.openNextFile();
    }
    dir.close();
    return list;
}

bool StorageManager::deleteFile(const String& filename) {
    if (!_fs) return false;
    String path = fullPath(filename);
    if (!_fs->exists(path)) return false;
    return _fs->remove(path);
}

bool StorageManager::exists(const String& filename) {
    if (!_fs) return false;
    return _fs->exists(fullPath(filename));
}

File StorageManager::openRead(const String& filename) {
    if (!_fs) return File();
    return _fs->open(fullPath(filename), FILE_READ);
}

File StorageManager::openWrite(const String& filename) {
    if (!_fs) return File();
    String path = fullPath(filename);
    if (_fs->exists(path)) {
        _fs->remove(path);
    }
    return _fs->open(path, FILE_WRITE);
}
