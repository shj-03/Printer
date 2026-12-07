#include "usb_printer.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <usb/usb_host.h>

UsbPrinter usbPrinter;

// WCH CH340 / CH341 USB VID & PIDs (Ender-3 V3 SE uses CH340)
static constexpr uint16_t CH34X_VID       = 0x1A86;
static constexpr uint16_t CH340_PID       = 0x7523;
static constexpr uint16_t CH340K_PID      = 0x7522;
static constexpr uint16_t CH341_PID       = 0x5523;

// CH34x Vendor Control Requests
static constexpr uint8_t CH34X_REQ_READ_VERSION = 0x5F;
static constexpr uint8_t CH34X_REQ_WRITE_REG    = 0x9A;
static constexpr uint8_t CH34X_REQ_READ_REG     = 0x95;
static constexpr uint8_t CH34X_REQ_SERIAL_INIT  = 0xA1;
static constexpr uint8_t CH34X_REQ_MODEM_CTRL   = 0xA4;

// Internal USB Host driver state
enum class SerialChipType {
    UNKNOWN,
    CH34X,
    CDC_ACM
};

struct UsbHostState {
    usb_host_client_handle_t client_hdl = nullptr;
    usb_device_handle_t dev_hdl = nullptr;
    uint8_t dev_addr = 0;
    volatile bool need_open = false;
    volatile bool need_close = false;
    volatile bool ready = false;

    SerialChipType chip_type = SerialChipType::UNKNOWN;
    uint8_t iface_num = 0;
    uint8_t ep_in_addr = 0;
    uint16_t ep_in_mps = 64;
    uint8_t ep_out_addr = 0;
    uint16_t ep_out_mps = 64;

    usb_transfer_t* rx_xfer = nullptr;
    usb_transfer_t* tx_xfer = nullptr;
    usb_transfer_t* ctrl_xfer = nullptr;

    SemaphoreHandle_t ctrl_sem = nullptr;
    SemaphoreHandle_t tx_sem = nullptr;
    SemaphoreHandle_t tx_mutex = nullptr;
    esp_err_t ctrl_status = ESP_OK;
    esp_err_t tx_status = ESP_OK;

    String rx_line_buf;
    UsbPrinter::LineCallback line_cb = nullptr;
    uint32_t baudrate = 115200;
    volatile bool* connected_flag = nullptr;
    String* device_info_ptr = nullptr;
};

static UsbHostState s_usb;

// ----------------------------------------------------------------------------
// Transfer Callbacks
// ----------------------------------------------------------------------------
static void ctrl_transfer_cb(usb_transfer_t* transfer) {
    s_usb.ctrl_status = (transfer->status == USB_TRANSFER_STATUS_COMPLETED) ? ESP_OK : ESP_FAIL;
    xSemaphoreGive(s_usb.ctrl_sem);
}

static void tx_transfer_cb(usb_transfer_t* transfer) {
    s_usb.tx_status = (transfer->status == USB_TRANSFER_STATUS_COMPLETED) ? ESP_OK : ESP_FAIL;
    xSemaphoreGive(s_usb.tx_sem);
}

static void rx_transfer_cb(usb_transfer_t* transfer) {
    if (!s_usb.ready || s_usb.need_close) {
        return;
    }

    if (transfer->status == USB_TRANSFER_STATUS_COMPLETED && transfer->actual_num_bytes > 0) {
        const char* data = reinterpret_cast<const char*>(transfer->data_buffer);
        for (int i = 0; i < transfer->actual_num_bytes; ++i) {
            char c = data[i];
            if (c == '\r') continue;
            if (c == '\n') {
                if (s_usb.rx_line_buf.length() > 0) {
                    String line = s_usb.rx_line_buf;
                    s_usb.rx_line_buf = "";
                    if (s_usb.line_cb) {
                        s_usb.line_cb(line);
                    }
                }
            } else {
                if (s_usb.rx_line_buf.length() < 256) {
                    s_usb.rx_line_buf += c;
                }
            }
        }
    }

    // Resubmit RX transfer continuously while connected
    if (s_usb.ready && !s_usb.need_close &&
        transfer->status != USB_TRANSFER_STATUS_NO_DEVICE &&
        transfer->status != USB_TRANSFER_STATUS_CANCELED) {
        transfer->num_bytes = s_usb.ep_in_mps;
        esp_err_t err = usb_host_transfer_submit(transfer);
        if (err != ESP_OK) {
            Serial.printf("[USB] RX resubmit failed: %d\n", err);
        }
    }
}

// ----------------------------------------------------------------------------
// Synchronous Control Transfer Helper
// ----------------------------------------------------------------------------
static esp_err_t usb_control_transfer_sync(uint8_t bmRequestType, uint8_t bRequest,
                                           uint16_t wValue, uint16_t wIndex,
                                           uint8_t* data, uint16_t wLength) {
    if (!s_usb.dev_hdl || !s_usb.ctrl_xfer) return ESP_ERR_INVALID_STATE;

    usb_setup_packet_t* setup = reinterpret_cast<usb_setup_packet_t*>(s_usb.ctrl_xfer->data_buffer);
    setup->bmRequestType = bmRequestType;
    setup->bRequest = bRequest;
    setup->wValue = wValue;
    setup->wIndex = wIndex;
    setup->wLength = wLength;

    if ((bmRequestType & 0x80) == 0 && data && wLength > 0) {
        memcpy(s_usb.ctrl_xfer->data_buffer + sizeof(usb_setup_packet_t), data, wLength);
    }

    s_usb.ctrl_xfer->device_handle = s_usb.dev_hdl;
    s_usb.ctrl_xfer->bEndpointAddress = 0;
    s_usb.ctrl_xfer->callback = ctrl_transfer_cb;
    s_usb.ctrl_xfer->context = nullptr;
    s_usb.ctrl_xfer->num_bytes = sizeof(usb_setup_packet_t) + wLength;
    s_usb.ctrl_xfer->timeout_ms = 1000;

    xSemaphoreTake(s_usb.ctrl_sem, 0);
    esp_err_t err = usb_host_transfer_submit_control(s_usb.client_hdl, s_usb.ctrl_xfer);
    if (err != ESP_OK) return err;

    if (xSemaphoreTake(s_usb.ctrl_sem, pdMS_TO_TICKS(1500)) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }

    if (s_usb.ctrl_status == ESP_OK && (bmRequestType & 0x80) != 0 && data && wLength > 0) {
        memcpy(data, s_usb.ctrl_xfer->data_buffer + sizeof(usb_setup_packet_t), wLength);
    }
    return s_usb.ctrl_status;
}

// ----------------------------------------------------------------------------
// CH340 / CH341 Initialization (115200 8N1)
// ----------------------------------------------------------------------------
static esp_err_t init_ch34x(uint32_t baudrate) {
    uint8_t buf[2] = {0};

    // 1. Read chip version (best-effort)
    usb_control_transfer_sync(0xC0, CH34X_REQ_READ_VERSION, 0, 0, buf, 2);
    Serial.printf("[USB] CH34x version: 0x%02X 0x%02X\n", buf[0], buf[1]);

    // 2. Serial init
    esp_err_t err = usb_control_transfer_sync(0x40, CH34X_REQ_SERIAL_INIT, 0, 0, nullptr, 0);
    if (err != ESP_OK) return err;

    // 3. Calculate CH34x baudrate prescaler & divisor
    // Standard Linux ch341.c formula:
    uint32_t factor = 1532620800UL / baudrate;
    uint8_t prescaler = 3;
    while (factor > 0xFFF0 && prescaler > 0) {
        factor >>= 3;
        prescaler--;
    }
    factor = 0x10000 - factor;
    uint16_t baud_val = (factor & 0xFF00) | prescaler | 0x0080;
    uint16_t mod_val  = (factor & 0x00FF);

    // Write baudrate prescaler + divisor (register 0x1312)
    err = usb_control_transfer_sync(0x40, CH34X_REQ_WRITE_REG, 0x1312, baud_val, nullptr, 0);
    if (err != ESP_OK) return err;

    // Write baudrate mod register (register 0x0F2C)
    usb_control_transfer_sync(0x40, CH34X_REQ_WRITE_REG, 0x0F2C, mod_val, nullptr, 0);

    // 4. Line control: 8N1, RX+TX enabled (0xC3) on register 0x2518
    err = usb_control_transfer_sync(0x40, CH34X_REQ_WRITE_REG, 0x2518, 0x00C3, nullptr, 0);
    if (err != ESP_OK) return err;

    // 5. Modem control: DTR=1, RTS=1 (active-low bits 5 & 6 -> ~0x60 = 0x9F)
    err = usb_control_transfer_sync(0x40, CH34X_REQ_MODEM_CTRL, 0x009F, 0, nullptr, 0);
    return err;
}

// ----------------------------------------------------------------------------
// Standard USB CDC-ACM Initialization (Fallback)
// ----------------------------------------------------------------------------
static esp_err_t init_cdc_acm(uint32_t baudrate, uint8_t ctrl_iface) {
    uint8_t line_coding[7];
    line_coding[0] = (uint8_t)(baudrate & 0xFF);
    line_coding[1] = (uint8_t)((baudrate >> 8) & 0xFF);
    line_coding[2] = (uint8_t)((baudrate >> 16) & 0xFF);
    line_coding[3] = (uint8_t)((baudrate >> 24) & 0xFF);
    line_coding[4] = 0; // 1 stop bit
    line_coding[5] = 0; // No parity
    line_coding[6] = 8; // 8 data bits

    // SET_LINE_CODING (0x20)
    esp_err_t err = usb_control_transfer_sync(0x21, 0x20, 0, ctrl_iface, line_coding, 7);
    if (err != ESP_OK) return err;

    // SET_CONTROL_LINE_STATE (0x22): DTR=1, RTS=1
    return usb_control_transfer_sync(0x21, 0x22, 0x0003, ctrl_iface, nullptr, 0);
}

// ----------------------------------------------------------------------------
// USB Host Client Event Callback
// ----------------------------------------------------------------------------
static void client_event_cb(const usb_host_client_event_msg_t* event_msg, void* arg) {
    switch (event_msg->event) {
        case USB_HOST_CLIENT_EVENT_NEW_DEV:
            Serial.printf("[USB] New device detected at address %d\n", event_msg->new_dev.address);
            s_usb.dev_addr = event_msg->new_dev.address;
            s_usb.need_open = true;
            break;
        case USB_HOST_CLIENT_EVENT_DEV_GONE:
            Serial.println("[USB] Device disconnected!");
            s_usb.ready = false;
            if (s_usb.connected_flag) *s_usb.connected_flag = false;
            if (s_usb.device_info_ptr) *s_usb.device_info_ptr = "Disconnected";
            s_usb.need_close = true;
            break;
        default:
            break;
    }
}

// ----------------------------------------------------------------------------
// Open & Configure Detected USB Serial Printer
// ----------------------------------------------------------------------------
static void open_and_configure_device() {
    esp_err_t err = usb_host_device_open(s_usb.client_hdl, s_usb.dev_addr, &s_usb.dev_hdl);
    if (err != ESP_OK) {
        Serial.printf("[USB] Failed to open device: %d\n", err);
        return;
    }

    const usb_device_desc_t* dev_desc = nullptr;
    err = usb_host_get_device_descriptor(s_usb.dev_hdl, &dev_desc);
    if (err != ESP_OK || !dev_desc) {
        Serial.println("[USB] Failed to get device descriptor");
        usb_host_device_close(s_usb.client_hdl, s_usb.dev_hdl);
        s_usb.dev_hdl = nullptr;
        return;
    }

    uint16_t vid = dev_desc->idVendor;
    uint16_t pid = dev_desc->idProduct;
    Serial.printf("[USB] VID=0x%04X PID=0x%04X Class=0x%02X\n", vid, pid, dev_desc->bDeviceClass);

    s_usb.chip_type = SerialChipType::UNKNOWN;
    if (vid == CH34X_VID && (pid == CH340_PID || pid == CH340K_PID || pid == CH341_PID)) {
        s_usb.chip_type = SerialChipType::CH34X;
    } else if (dev_desc->bDeviceClass == USB_CLASS_COMM || dev_desc->bDeviceClass == USB_CLASS_MISC) {
        s_usb.chip_type = SerialChipType::CDC_ACM;
    }

    const usb_config_desc_t* config_desc = nullptr;
    err = usb_host_get_active_config_descriptor(s_usb.dev_hdl, &config_desc);
    if (err != ESP_OK || !config_desc) {
        Serial.println("[USB] Failed to get config descriptor");
        usb_host_device_close(s_usb.client_hdl, s_usb.dev_hdl);
        s_usb.dev_hdl = nullptr;
        return;
    }

    // Parse descriptors to find Bulk IN & Bulk OUT endpoints
    s_usb.ep_in_addr = 0;
    s_usb.ep_out_addr = 0;
    s_usb.iface_num = 0;
    uint8_t cdc_ctrl_iface = 0;

    int offset = 0;
    uint8_t current_iface = 0;
    while (offset < config_desc->wTotalLength) {
        const usb_standard_desc_t* desc = usb_parse_next_descriptor(
            reinterpret_cast<const usb_standard_desc_t*>(config_desc),
            config_desc->wTotalLength, &offset);
        if (!desc) break;

        if (desc->bDescriptorType == USB_B_DESCRIPTOR_TYPE_INTERFACE) {
            const usb_intf_desc_t* intf = reinterpret_cast<const usb_intf_desc_t*>(desc);
            current_iface = intf->bInterfaceNumber;
            if (intf->bInterfaceClass == USB_CLASS_COMM) {
                cdc_ctrl_iface = current_iface;
                if (s_usb.chip_type == SerialChipType::UNKNOWN) {
                    s_usb.chip_type = SerialChipType::CDC_ACM;
                }
            }
        } else if (desc->bDescriptorType == USB_B_DESCRIPTOR_TYPE_ENDPOINT) {
            const usb_ep_desc_t* ep = reinterpret_cast<const usb_ep_desc_t*>(desc);
            if ((ep->bmAttributes & USB_BM_ATTRIBUTES_XFERTYPE_MASK) == USB_BM_ATTRIBUTES_XFER_BULK) {
                if (ep->bEndpointAddress & USB_B_ENDPOINT_ADDRESS_EP_DIR_MASK) {
                    s_usb.ep_in_addr = ep->bEndpointAddress;
                    s_usb.ep_in_mps = ep->wMaxPacketSize;
                    s_usb.iface_num = current_iface;
                } else {
                    s_usb.ep_out_addr = ep->bEndpointAddress;
                    s_usb.ep_out_mps = ep->wMaxPacketSize;
                    s_usb.iface_num = current_iface;
                }
            }
        }
    }

    if (s_usb.ep_in_addr == 0 || s_usb.ep_out_addr == 0) {
        Serial.println("[USB] No Bulk IN/OUT endpoints found! Unsupported device.");
        usb_host_device_close(s_usb.client_hdl, s_usb.dev_hdl);
        s_usb.dev_hdl = nullptr;
        return;
    }

    // Claim interface
    err = usb_host_interface_claim(s_usb.client_hdl, s_usb.dev_hdl, s_usb.iface_num, 0);
    if (err != ESP_OK) {
        Serial.printf("[USB] Failed to claim interface %d: %d\n", s_usb.iface_num, err);
        usb_host_device_close(s_usb.client_hdl, s_usb.dev_hdl);
        s_usb.dev_hdl = nullptr;
        return;
    }

    // Initialize chip
    if (s_usb.chip_type == SerialChipType::CH34X) {
        err = init_ch34x(s_usb.baudrate);
    } else {
        err = init_cdc_acm(s_usb.baudrate, cdc_ctrl_iface);
    }

    if (err != ESP_OK) {
        Serial.printf("[USB] Chip init failed: %d\n", err);
        usb_host_interface_release(s_usb.client_hdl, s_usb.dev_hdl, s_usb.iface_num);
        usb_host_device_close(s_usb.client_hdl, s_usb.dev_hdl);
        s_usb.dev_hdl = nullptr;
        return;
    }

    // Allocate RX/TX transfers if needed
    if (!s_usb.rx_xfer) {
        usb_host_transfer_alloc(s_usb.ep_in_mps, 0, &s_usb.rx_xfer);
    }
    if (!s_usb.tx_xfer) {
        usb_host_transfer_alloc(256, 0, &s_usb.tx_xfer);
    }

    s_usb.rx_line_buf = "";
    s_usb.ready = true;
    if (s_usb.connected_flag) *s_usb.connected_flag = true;
    if (s_usb.device_info_ptr) {
        char info[64];
        snprintf(info, sizeof(info), "%s (VID:%04X PID:%04X @ %lu)",
                 s_usb.chip_type == SerialChipType::CH34X ? "CH34x" : "CDC-ACM",
                 vid, pid, (unsigned long)s_usb.baudrate);
        *s_usb.device_info_ptr = info;
    }

    // Start continuous Bulk IN reading
    s_usb.rx_xfer->device_handle = s_usb.dev_hdl;
    s_usb.rx_xfer->bEndpointAddress = s_usb.ep_in_addr;
    s_usb.rx_xfer->callback = rx_transfer_cb;
    s_usb.rx_xfer->context = nullptr;
    s_usb.rx_xfer->num_bytes = s_usb.ep_in_mps;
    usb_host_transfer_submit(s_usb.rx_xfer);

    Serial.printf("[USB] Printer ready! EP_IN=0x%02X EP_OUT=0x%02X\n",
                  s_usb.ep_in_addr, s_usb.ep_out_addr);
}

static void close_device() {
    s_usb.ready = false;
    if (s_usb.dev_hdl) {
        usb_host_endpoint_halt(s_usb.dev_hdl, s_usb.ep_in_addr);
        usb_host_endpoint_flush(s_usb.dev_hdl, s_usb.ep_in_addr);
        usb_host_endpoint_halt(s_usb.dev_hdl, s_usb.ep_out_addr);
        usb_host_endpoint_flush(s_usb.dev_hdl, s_usb.ep_out_addr);
        usb_host_interface_release(s_usb.client_hdl, s_usb.dev_hdl, s_usb.iface_num);
        usb_host_device_close(s_usb.client_hdl, s_usb.dev_hdl);
        s_usb.dev_hdl = nullptr;
    }
    if (s_usb.rx_xfer) {
        usb_host_transfer_free(s_usb.rx_xfer);
        s_usb.rx_xfer = nullptr;
    }
    if (s_usb.tx_xfer) {
        usb_host_transfer_free(s_usb.tx_xfer);
        s_usb.tx_xfer = nullptr;
    }
    Serial.println("[USB] Device resources released.");
}

// ----------------------------------------------------------------------------
// FreeRTOS Task Wrappers
// ----------------------------------------------------------------------------
static void usb_lib_task(void* arg) {
    static_cast<UsbPrinter*>(arg)->_usbLibTaskLoop();
}

static void usb_client_task(void* arg) {
    static_cast<UsbPrinter*>(arg)->_usbClientTaskLoop();
}

// ----------------------------------------------------------------------------
// UsbPrinter Public Methods
// ----------------------------------------------------------------------------
bool UsbPrinter::begin(uint32_t baudrate) {
    _baudrate = baudrate;
    s_usb.baudrate = baudrate;
    s_usb.connected_flag = &_connected;
    s_usb.device_info_ptr = &_deviceInfo;
    s_usb.line_cb = _lineCb;

    s_usb.ctrl_sem = xSemaphoreCreateBinary();
    s_usb.tx_sem = xSemaphoreCreateBinary();
    s_usb.tx_mutex = xSemaphoreCreateMutex();

    usb_host_config_t host_config = {};
    host_config.skip_phy_setup = false;
    host_config.intr_flags = ESP_INTR_FLAG_LEVEL1;

    esp_err_t err = usb_host_install(&host_config);
    if (err != ESP_OK) {
        Serial.printf("[USB] usb_host_install failed: %d\n", err);
        return false;
    }

    usb_host_transfer_alloc(64, 0, &s_usb.ctrl_xfer);

    // Pin USB Host tasks to Core 0 so Wi-Fi/Web/Loop remain responsive
    xTaskCreatePinnedToCore(usb_lib_task, "usb_lib", 4096, this, 10, nullptr, 0);
    xTaskCreatePinnedToCore(usb_client_task, "usb_client", 4096, this, 9, nullptr, 0);

    Serial.println("[USB] USB Host stack started (waiting for Ender-3 V3 SE on Native USB port)...");
    return true;
}

void UsbPrinter::_usbLibTaskLoop() {
    while (true) {
        uint32_t event_flags = 0;
        usb_host_lib_handle_events(portMAX_DELAY, &event_flags);
        if (event_flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) {
            usb_host_device_free_all();
        }
    }
}

void UsbPrinter::_usbClientTaskLoop() {
    usb_host_client_config_t client_config = {};
    client_config.is_synchronous = false;
    client_config.max_num_event_msg = 5;
    client_config.async.client_event_callback = client_event_cb;
    client_config.async.callback_arg = nullptr;

    ESP_ERROR_CHECK(usb_host_client_register(&client_config, &s_usb.client_hdl));

    while (true) {
        usb_host_client_handle_events(s_usb.client_hdl, pdMS_TO_TICKS(50));

        if (s_usb.need_open) {
            s_usb.need_open = false;
            open_and_configure_device();
        }
        if (s_usb.need_close) {
            s_usb.need_close = false;
            close_device();
        }
    }
}

bool UsbPrinter::isConnected() const {
    return _connected && s_usb.ready;
}

String UsbPrinter::getDeviceInfo() const {
    return _deviceInfo;
}

void UsbPrinter::onLineReceived(LineCallback cb) {
    _lineCb = cb;
    s_usb.line_cb = cb;
}

bool UsbPrinter::sendLine(const String& line) {
    String payload = line;
    if (!payload.endsWith("\n")) {
        payload += "\n";
    }
    return sendRaw(reinterpret_cast<const uint8_t*>(payload.c_str()), payload.length());
}

bool UsbPrinter::sendRaw(const uint8_t* data, size_t len) {
    if (!isConnected() || !s_usb.dev_hdl || !s_usb.tx_xfer || len == 0) {
        return false;
    }

    if (xSemaphoreTake(s_usb.tx_mutex, pdMS_TO_TICKS(2000)) != pdTRUE) {
        return false;
    }

    bool ok = true;
    size_t offset = 0;
    while (offset < len) {
        if (!isConnected()) {
            ok = false;
            break;
        }
        size_t chunk = min(len - offset, (size_t)min((uint16_t)256, s_usb.ep_out_mps));
        memcpy(s_usb.tx_xfer->data_buffer, data + offset, chunk);
        s_usb.tx_xfer->device_handle = s_usb.dev_hdl;
        s_usb.tx_xfer->bEndpointAddress = s_usb.ep_out_addr;
        s_usb.tx_xfer->callback = tx_transfer_cb;
        s_usb.tx_xfer->context = nullptr;
        s_usb.tx_xfer->num_bytes = chunk;
        s_usb.tx_xfer->timeout_ms = 1000;

        xSemaphoreTake(s_usb.tx_sem, 0);
        esp_err_t err = usb_host_transfer_submit(s_usb.tx_xfer);
        if (err != ESP_OK) {
            ok = false;
            break;
        }
        if (xSemaphoreTake(s_usb.tx_sem, pdMS_TO_TICKS(1500)) != pdTRUE || s_usb.tx_status != ESP_OK) {
            ok = false;
            break;
        }
        offset += chunk;
    }

    xSemaphoreGive(s_usb.tx_mutex);
    return ok;
}
