#include "web_server.h"
#include "web_ui.h"
#include "config.h"
#include "storage_manager.h"
#include "printer_controller.h"
#include "camera_server.h"

#include <WiFi.h>
#include <ArduinoJson.h>
#include <esp_http_server.h>

WebServerApp webServerApp;
static httpd_handle_t s_httpd = nullptr;

// ----------------------------------------------------------------------------
// Helpers: Auth, URL decoding, JSON response
// ----------------------------------------------------------------------------
static bool check_auth(httpd_req_t* req) {
    const char* pass = WEB_AUTH_PASSWORD;
    if (!pass || pass[0] == '\0') {
        return true; // Auth disabled
    }
    char hdr[128] = {0};
    if (httpd_req_get_hdr_value_str(req, "X-Auth-Token", hdr, sizeof(hdr)) == ESP_OK) {
        if (strcmp(hdr, pass) == 0) {
            return true;
        }
    }
    httpd_resp_set_status(req, "401 Unauthorized");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, "{\"ok\":false,\"error\":\"Unauthorized\"}");
    return false;
}

static String url_decode(const String& src) {
    String out;
    out.reserve(src.length());
    for (size_t i = 0; i < src.length(); ++i) {
        if (src[i] == '%' && i + 2 < src.length()) {
            char hex[3] = { src[i + 1], src[i + 2], 0 };
            out += static_cast<char>(strtol(hex, nullptr, 16));
            i += 2;
        } else if (src[i] == '+') {
            out += ' ';
        } else {
            out += src[i];
        }
    }
    return out;
}

static String get_query_param(httpd_req_t* req, const char* key) {
    size_t len = httpd_req_get_url_query_len(req);
    if (len == 0) return "";
    String query;
    query.reserve(len + 1);
    char* buf = static_cast<char*>(malloc(len + 1));
    if (!buf) return "";
    if (httpd_req_get_url_query_str(req, buf, len + 1) == ESP_OK) {
        char val[128] = {0};
        if (httpd_query_key_value(buf, key, val, sizeof(val)) == ESP_OK) {
            query = url_decode(String(val));
        }
    }
    free(buf);
    return query;
}

static esp_err_t send_json(httpd_req_t* req, const JsonDocument& doc, const char* status = "200 OK") {
    String out;
    serializeJson(doc, out);
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, out.c_str(), out.length());
}

// ----------------------------------------------------------------------------
// Route Handlers
// ----------------------------------------------------------------------------
static esp_err_t handle_index(httpd_req_t* req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, INDEX_HTML, strlen_P(INDEX_HTML));
}

static esp_err_t handle_status(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;

    PrinterStatus st = printerController.getStatus();
    JsonDocument doc;
    doc["usbConnected"]  = st.usbConnected;
    doc["usbDevice"]     = st.usbDeviceInfo;
    doc["state"]         = st.stateStr;
    doc["nozzleTemp"]    = st.nozzleTemp;
    doc["nozzleTarget"]  = st.nozzleTarget;
    doc["bedTemp"]       = st.bedTemp;
    doc["bedTarget"]     = st.bedTarget;
    doc["currentFile"]   = st.currentFile;
    doc["fileBytesSent"] = st.fileBytesSent;
    doc["fileBytesTotal"]= st.fileBytesTotal;
    doc["linesSent"]     = st.linesSent;
    doc["elapsedSec"]    = st.printElapsedSec;
    doc["lastError"]     = st.lastError;

    doc["storageType"]   = storageManager.getStorageType();
    doc["storageTotal"]  = storageManager.totalBytes();
    doc["storageUsed"]   = storageManager.usedBytes();
    doc["cameraOk"]      = cameraServer.isAvailable();
    doc["camPort"]       = CAM_SERVER_PORT;

    doc["ip"]            = (WiFi.getMode() == WIFI_AP) ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    doc["rssi"]          = WiFi.RSSI();
    return send_json(req, doc);
}

static esp_err_t handle_files_get(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;

    auto files = storageManager.listGcodeFiles();
    JsonDocument doc;
    JsonArray arr = doc["files"].to<JsonArray>();
    for (const auto& f : files) {
        JsonObject o = arr.add<JsonObject>();
        o["name"] = f.name;
        o["size"] = f.size;
    }
    return send_json(req, doc);
}

static esp_err_t handle_files_delete(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;

    String name = get_query_param(req, "name");
    bool ok = !name.isEmpty() && storageManager.deleteFile(name);
    JsonDocument doc;
    doc["ok"] = ok;
    return send_json(req, doc, ok ? "200 OK" : "400 Bad Request");
}

static esp_err_t handle_upload(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;

    String rawName = get_query_param(req, "name");
    String cleanName = storageManager.sanitizeFilename(rawName);
    Serial.printf("[WEB] Uploading G-code: %s (%d bytes)\n", cleanName.c_str(), req->content_len);

    File f = storageManager.openWrite(cleanName);
    if (!f) {
        JsonDocument doc;
        doc["ok"] = false;
        doc["error"] = "Failed to open file for writing";
        return send_json(req, doc, "500 Internal Server Error");
    }

    constexpr size_t BUF_SIZE = 4096;
    uint8_t* buf = static_cast<uint8_t*>(malloc(BUF_SIZE));
    if (!buf) {
        f.close();
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    size_t remaining = req->content_len;
    size_t written = 0;
    bool ok = true;

    while (remaining > 0) {
        int toRead = min(remaining, BUF_SIZE);
        int received = httpd_req_recv(req, reinterpret_cast<char*>(buf), toRead);
        if (received <= 0) {
            if (received == HTTPD_SOCK_ERR_TIMEOUT) {
                continue;
            }
            ok = false;
            break;
        }
        if (f.write(buf, received) != (size_t)received) {
            ok = false;
            break;
        }
        written += received;
        remaining -= received;
    }

    free(buf);
    f.close();

    if (!ok) {
        storageManager.deleteFile(cleanName);
        JsonDocument doc;
        doc["ok"] = false;
        doc["error"] = "Upload interrupted or storage full";
        return send_json(req, doc, "500 Internal Server Error");
    }

    Serial.printf("[WEB] Upload complete: %s (%u bytes)\n", cleanName.c_str(), (unsigned)written);
    JsonDocument doc;
    doc["ok"] = true;
    doc["name"] = cleanName;
    doc["size"] = written;
    return send_json(req, doc);
}

static esp_err_t handle_print_start(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;

    String name = get_query_param(req, "name");
    bool ok = !name.isEmpty() && printerController.startPrint(name);
    JsonDocument doc;
    doc["ok"] = ok;
    if (!ok) doc["error"] = "Cannot start print (check USB connection & printer state)";
    return send_json(req, doc, ok ? "200 OK" : "400 Bad Request");
}

static esp_err_t handle_print_pause(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;
    JsonDocument doc;
    doc["ok"] = printerController.pausePrint();
    return send_json(req, doc);
}

static esp_err_t handle_print_resume(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;
    JsonDocument doc;
    doc["ok"] = printerController.resumePrint();
    return send_json(req, doc);
}

static esp_err_t handle_print_cancel(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;
    JsonDocument doc;
    doc["ok"] = printerController.cancelPrint();
    return send_json(req, doc);
}

static esp_err_t handle_print_estop(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;
    JsonDocument doc;
    doc["ok"] = printerController.emergencyStop();
    return send_json(req, doc);
}

static esp_err_t handle_command(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;

    char buf[256] = {0};
    int len = min((int)sizeof(buf) - 1, (int)req->content_len);
    int r = httpd_req_recv(req, buf, len);
    if (r <= 0) {
        JsonDocument doc;
        doc["ok"] = false;
        return send_json(req, doc, "400 Bad Request");
    }
    buf[r] = '\0';
    bool ok = printerController.enqueueCommand(String(buf));
    JsonDocument doc;
    doc["ok"] = ok;
    return send_json(req, doc);
}

static esp_err_t handle_console(httpd_req_t* req) {
    if (!check_auth(req)) return ESP_OK;

    auto lines = printerController.getConsoleLog();
    JsonDocument doc;
    JsonArray arr = doc["lines"].to<JsonArray>();
    for (const auto& l : lines) {
        arr.add(l);
    }
    return send_json(req, doc);
}

// ----------------------------------------------------------------------------
// Server Startup
// ----------------------------------------------------------------------------
bool WebServerApp::begin(uint16_t port) {
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.server_port = port;
    cfg.max_uri_handlers = 16;
    cfg.max_open_sockets = 7;
    cfg.lru_purge_enable = true;
    cfg.stack_size = 8192;
    cfg.recv_wait_timeout = 15;
    cfg.send_wait_timeout = 15;

    if (httpd_start(&s_httpd, &cfg) != ESP_OK) {
        Serial.println("[WEB] Failed to start HTTP server");
        return false;
    }

    const httpd_uri_t routes[] = {
        { "/",                 HTTP_GET,    handle_index,        nullptr },
        { "/api/status",       HTTP_GET,    handle_status,       nullptr },
        { "/api/files",        HTTP_GET,    handle_files_get,    nullptr },
        { "/api/files",        HTTP_DELETE, handle_files_delete, nullptr },
        { "/api/upload",       HTTP_POST,   handle_upload,       nullptr },
        { "/api/print/start",  HTTP_POST,   handle_print_start,  nullptr },
        { "/api/print/pause",  HTTP_POST,   handle_print_pause,  nullptr },
        { "/api/print/resume", HTTP_POST,   handle_print_resume, nullptr },
        { "/api/print/cancel", HTTP_POST,   handle_print_cancel, nullptr },
        { "/api/print/estop",  HTTP_POST,   handle_print_estop,  nullptr },
        { "/api/command",      HTTP_POST,   handle_command,      nullptr },
        { "/api/console",      HTTP_GET,    handle_console,      nullptr },
    };

    for (const auto& r : routes) {
        httpd_register_uri_handler(s_httpd, &r);
    }

    Serial.printf("[WEB] HTTP server started on port %u\n", port);
    return true;
}
