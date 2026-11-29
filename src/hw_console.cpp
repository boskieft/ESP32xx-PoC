#define TAG "HWCON"

#include <esp_err.h>
#include <esp_log.h>
#include <sdkconfig.h>
#include <soc/soc_caps.h>
#include "hw_console.h"
#include "logger.h"

int hwConsoleTxFailures = 0;
int hwConsoleTxMaxRetries = 0;

void logConsoleTxStatistics(void) {
    ESP_LOGI(TAG, "Console TX Failures: %d, Max Retries: %d", hwConsoleTxFailures, hwConsoleTxMaxRetries);
}

// #define HW_CONSOLE_TX_BUFFER_SIZE 64
#define HW_CONSOLE_TX_BUFFER_SIZE 256
//  #define HW_CONSOLE_TX_BUFFER_SIZE 1024
// #define HW_CONSOLE_TX_BUFFER_SIZE 4096
#define HW_CONSOLE_RX_BUFFER_SIZE 256 //@@@TODO: can be much smaller?
///////////static const char *TAG = "HWCON";
static bool hwConsoleReady = false;
//---------------------------------------------------------
//  Determine the console backend, either:
//  - HW_CONSOLE_BACKEND_USB_CDC
//  - HW_CONSOLE_BACKEND_USB_SERIAL_JTAG
//  - HW_CONSOLE_BACKEND_UART using HW_CONSOLE_UART_NUM
//---------------------------------------------------------
#if (defined(CONFIG_ESP_CONSOLE_USB_CDC) && (CONFIG_ESP_CONSOLE_USB_CDC == 1)) || \
    (defined(ARDUINO_USB_CDC_ON_BOOT) && (ARDUINO_USB_CDC_ON_BOOT == 1) &&        \
     defined(ARDUINO_USB_MODE) && (ARDUINO_USB_MODE == 0))
// TinyUSB CDC
#define HW_CONSOLE_BACKEND_USB_CDC 1
#include <tusb.h>
#elif defined(CONFIG_IDF_TARGET_ESP32C3) && defined(CONFIG_ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG) && (CONFIG_ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG == 1)
//@@@Copilot: On C3, secondary VFS routes stdio via primary UART; use the USB Serial/JTAG driver directly for command input
#define HW_CONSOLE_BACKEND_USB_SERIAL_JTAG 1
#include <driver/usb_serial_jtag.h>
#elif defined(CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG) && (CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG == 1)
//  USB Serial JTAG
#define HW_CONSOLE_BACKEND_USB_SERIAL_JTAG 1
#include <driver/usb_serial_jtag.h>
#elif defined(CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG_ENABLED) && (CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG_ENABLED == 1) && defined(SOC_USB_SERIAL_JTAG_SUPPORTED) && (SOC_USB_SERIAL_JTAG_SUPPORTED == 1)
//@@@Copilot: Pioarduino can enable USB Serial JTAG as a secondary console while CONFIG still lists UART as primary
#define HW_CONSOLE_BACKEND_USB_SERIAL_JTAG 1
#include <driver/usb_serial_jtag.h>
#elif defined(CONFIG_ESP_CONSOLE_UART) && (CONFIG_ESP_CONSOLE_UART == 1)
// UART
#define HW_CONSOLE_BACKEND_UART 1
#include <driver/uart.h>
#define HW_CONSOLE_UART_NUM ((uart_port_t)CONFIG_ESP_CONSOLE_UART_NUM)
#elif defined(CONFIG_CONSOLE_UART) && (CONFIG_CONSOLE_UART == 1)
// UART (legacy)
#define HW_CONSOLE_BACKEND_UART 1
#include <driver/uart.h>
#define HW_CONSOLE_UART_NUM ((uart_port_t)CONFIG_CONSOLE_UART_NUM)
#else
// Default to UART if no console backend is specified
#define HW_CONSOLE_BACKEND_UART 1
#include <driver/uart.h>
#define HW_CONSOLE_UART_NUM UART_NUM_0
#endif

//=========================================================
//  Initialize the console backend
//
//  Do NOT call Serial.begin()
//=========================================================
// Time [RTOS ticks] to transmit the entire TX buffer
static const TickType_t HW_CONSOLE_UART_TX_BUFFER_TICKS = 1 + pdMS_TO_TICKS((1000 * (HW_CONSOLE_TX_BUFFER_SIZE * 8)) / 115200); // 115.2 kbps
static const TickType_t HW_CONSOLE_USB_TX_BUFFER_TICKS = 1 + pdMS_TO_TICKS((1000 * (HW_CONSOLE_TX_BUFFER_SIZE * 8)) / 1000000); // assuming 1 Mbps

void hwConsoleInit(void) {
#if defined(HW_CONSOLE_BACKEND_USB_CDC)
    // Init TinyUSB CDC
    // should already been initialized by the Arduino core when USB CDC on boot is enabled.
    ESP_LOGI(TAG, "Using TinyUSB CDC for logging and console");
    hwConsoleReady = true;
#elif defined(HW_CONSOLE_BACKEND_USB_SERIAL_JTAG_VFS)
    //@@@Copilot: Use ESP-IDF's non-blocking VFS implementation; it avoids claiming the USB interrupt itself
    esp_err_t result = usb_serial_jtag_vfs_register();
    hwConsoleReady = ((result == ESP_OK) || (result == ESP_ERR_INVALID_STATE));
    if (hwConsoleReady) {
        usb_serial_jtag_vfs_use_nonblocking();
        int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
        if (flags >= 0) {
            //@@@Copilot: VFS read must not block the main loop when no command is available
            (void)fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
        }
        ESP_LOGI(TAG, "Using USB Serial JTAG on VFS for logging and console");
    } else {
        ESP_LOGE(TAG, "usb_serial_jtag_vfs_register failed: %s", esp_err_to_name(result));
    }
#elif defined(HW_CONSOLE_BACKEND_USB_SERIAL_JTAG)
    // Init USB Serial JTAG (ESP32-C3, C6, @@@TODO: more?)
    if (usb_serial_jtag_is_driver_installed()) {
        ESP_LOGI(TAG, "Using the already installed USB Serial JTAG for logging and console");
        hwConsoleReady = true;
    } else {
        usb_serial_jtag_driver_config_t cfg = {
            .tx_buffer_size = HW_CONSOLE_TX_BUFFER_SIZE,
            .rx_buffer_size = HW_CONSOLE_RX_BUFFER_SIZE,
        };
        //@@@Copilot: Avoid startup panic when USB Serial JTAG is unavailable or already reserved by the framework
        esp_err_t result = usb_serial_jtag_driver_install(&cfg);
        hwConsoleReady = ((result == ESP_OK) || (result == ESP_ERR_INVALID_STATE)); //@@@TODO: can ESP_ERR_INVALID_STATE really occur here?
        if (hwConsoleReady) {
            ESP_LOGI(TAG, "Using USB Serial JTAG for logging and console (rv=`%s`)", esp_err_to_name(result));
        } else {
            ESP_LOGE(TAG, "usb_serial_jtag_driver_install failed: %s", esp_err_to_name(result));
        }
    }
#else
    // Init UART
    if (!uart_is_driver_installed(HW_CONSOLE_UART_NUM)) {
        uart_config_t uartCfg = {
            .baud_rate = 115200,
            .data_bits = UART_DATA_8_BITS,
            .parity = UART_PARITY_DISABLE,
            .stop_bits = UART_STOP_BITS_1,
            .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
            .source_clk = UART_SCLK_DEFAULT,
        };
        //@@@Copilot: Keep console failures from aborting application startup
        esp_err_t result = uart_driver_install(HW_CONSOLE_UART_NUM,
                                               HW_CONSOLE_RX_BUFFER_SIZE,
                                               HW_CONSOLE_TX_BUFFER_SIZE,
                                               /*queue_size=*/0,
                                               /*queue=*/NULL,
                                               /*flags=*/0);
        if (result == ESP_OK) {
            result = uart_param_config(HW_CONSOLE_UART_NUM, &uartCfg);
        }
        hwConsoleReady = (result == ESP_OK);
        if (hwConsoleReady) {
            ESP_LOGI(TAG, "Using UART for logging and console");
        } else {
            ESP_LOGE(TAG, "UART console initialization failed: %s", esp_err_to_name(result));
        }
    } else {
        hwConsoleReady = true;
    }
#endif
    ESP_LOGI(TAG, ">>> UART TX buffer ticks=%d", HW_CONSOLE_UART_TX_BUFFER_TICKS);
    ESP_LOGI(TAG, ">>> USB TX buffer ticks=%d", HW_CONSOLE_USB_TX_BUFFER_TICKS);
}

//=========================================================
//  Try to read one single character from the console
//=========================================================
bool hwConsoleReadChar(char *charPtr) {
    if (!hwConsoleReady || (charPtr == nullptr)) {
        return false;
    }

#if defined(HW_CONSOLE_BACKEND_USB_CDC)
    if (!tud_cdc_n_connected(0) || (tud_cdc_n_available(0) == 0)) {
        return false;
    }
    return (tud_cdc_n_read(0, charPtr, 1) == 1);
#elif defined(HW_CONSOLE_BACKEND_USB_SERIAL_JTAG_VFS)
    return (read(STDIN_FILENO, charPtr, 1) == 1);
#elif defined(HW_CONSOLE_BACKEND_USB_SERIAL_JTAG)
    return (usb_serial_jtag_read_bytes(charPtr, 1, 0) == 1);
#else
    return (uart_read_bytes(HW_CONSOLE_UART_NUM, charPtr, 1, 0) == 1);
#endif
}

//=========================================================
//  Flush the console output
//  @@@TODO: also flush input?
//=========================================================
void hwConsoleFlush(void) {
#if defined(HW_CONSOLE_BACKEND_USB_CDC)
    if (tud_cdc_n_connected(0)) {
        tud_cdc_n_write_flush(0);
    }
#elif defined(HW_CONSOLE_BACKEND_USB_SERIAL_JTAG)
    //@@@Copilot: usb_serial_jtag driver has no explicit flush API in this SDK path
#elif defined(HW_CONSOLE_BACKEND_USB_SERIAL_JTAG_VFS)
    (void)fsync(STDOUT_FILENO);
#else
    (void)uart_wait_tx_done(HW_CONSOLE_UART_NUM, HW_CONSOLE_UART_TX_BUFFER_TICKS);
#endif
}

void hwConsoleInputFlush(void) {
#if defined(HW_CONSOLE_BACKEND_USB_CDC)
    //@@@TODO
#elif defined(HW_CONSOLE_BACKEND_USB_SERIAL_JTAG)
    //@@@TODO
#elif defined(HW_CONSOLE_BACKEND_USB_SERIAL_JTAG_VFS)
    //@@@TODO
#else
    uart_flush_input(HW_CONSOLE_UART_NUM);
#endif
}

//=========================================================
//  Write to the console
//
//  Will retry a few times before giving up
//=========================================================
size_t hwConsoleWrite(const char *buffer, size_t length) { //@@@TODO: make void?
    if (!hwConsoleReady || (buffer == nullptr) || (length == 0)) {
        return (0);
    }

#if defined(HW_CONSOLE_BACKEND_USB_CDC)
    //---------------------------------
    //  USB CDC
    //---------------------------------
    if (!tud_cdc_n_connected(0)) {
        return 0;
    }
    uint32_t available = tud_cdc_n_write_available(0);
    size_t writeLength = (length < available) ? length : available;
    if (writeLength == 0) {
        return (0);
    }
    return (size_t)tud_cdc_n_write(0, buffer, writeLength);
#elif defined(HW_CONSOLE_BACKEND_USB_SERIAL_JTAG_VFS)
    //---------------------------------
    //  USB Serial JTAG VFS
    //---------------------------------
    size_t written = write(STDOUT_FILENO, buffer, length);
    return ((written > 0) ? written : 0);
#elif defined(HW_CONSOLE_BACKEND_USB_SERIAL_JTAG)
    //---------------------------------
    //  USB Serial JTAG
    //---------------------------------
    size_t written = 0;
    int retryCounter = 0;
    while (written < length) {
        int chunkSizeWritten = usb_serial_jtag_write_bytes(buffer + written, (length - written), 0);
        if (chunkSizeWritten > 0) {
            // Did send some
            written += chunkSizeWritten;
            if (written >= length) {
                break; // done
            } // else: not all yet
        } else {
            // Nothing sent, TX buffer remains full?
            if (retryCounter >= 3) {
                hwConsoleTxFailures++;
                break; // giving up (no monitor connected?)
            }
            retryCounter++;
            if (retryCounter > hwConsoleTxMaxRetries) {
                hwConsoleTxMaxRetries = retryCounter;
            }
        }
        // Wait at most the time required to transmit one entire buffer, then try the rest
        usb_serial_jtag_wait_tx_done(HW_CONSOLE_USB_TX_BUFFER_TICKS);
    }
    return (written);
#else
    //---------------------------------
    //  UART
    //---------------------------------
    size_t written = 0;
    int retryCounter = 0;
    while (written < length) {
        int chunkSizeWritten = uart_tx_chars(HW_CONSOLE_UART_NUM, buffer + written, (uint32_t)(length - written));
        if (chunkSizeWritten > 0) {
            // Did send some
            written += chunkSizeWritten;
            if (written >= length) {
                break; // done
            } // else: not all yet
        } else {
            // Nothing sent, TX buffer remains full?
            if (retryCounter >= 3) {
                hwConsoleTxFailures++;
                break; // giving up (no monitor connected?)
            }
            retryCounter++;
            if (retryCounter > hwConsoleTxMaxRetries) {
                hwConsoleTxMaxRetries = retryCounter;
            }
        }
        // Wait at most the time required to transmit one entire buffer, then try the rest
        uart_wait_tx_done(HW_CONSOLE_UART_NUM, HW_CONSOLE_UART_TX_BUFFER_TICKS);
    }
    return (written);
#endif
}
