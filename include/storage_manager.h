#pragma once

#include <Arduino.h>
#include <FS.h>
#include <vector>

struct GcodeFileInfo {
    String name;
    size_t size;
};

class StorageManager {
public:
    bool begin();
    bool isUsingSD() const { return _useSD; }
    String getStorageType() const { return _useSD ? "MicroSD" : "LittleFS (Flash)"; }

    uint64_t totalBytes() const;
    uint64_t usedBytes() const;

    // 안전한 파일명 검증 및 전체 경로 생성 (/gcodes/<name>)
    String sanitizeFilename(const String& rawName) const;
    String fullPath(const String& filename) const;

    std::vector<GcodeFileInfo> listGcodeFiles();
    bool deleteFile(const String& filename);
    bool exists(const String& filename);

    File openRead(const String& filename);
    File openWrite(const String& filename);

private:
    bool _useSD = false;
    FS* _fs = nullptr;
};

extern StorageManager storageManager;
