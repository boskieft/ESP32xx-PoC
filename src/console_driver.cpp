/*
***********************************************************************************************************************
    Console driver to handle low-level console I/O

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
-----------------------------------------------------------------------------------------------------------------------
    Depending on the ESP32xx chip used, it will select either USB Serial JTAG or the UART

    Tested successfully on ESP32, -S3, -C3 and -C6
    ESP32-S2 with USB CDC was not working reliably, code removed.
***********************************************************************************************************************
*/
#include <esp_err.h>
#include <esp_log.h>
#include <sdkconfig.h>
#include <freertos/FreeRTOS.h>

#include "logger.h"
#include "console_driver.h"

static const char *TAG = "CONDRV";

ConsoleDriver consoleDriver;

//---------------------------------------------------------
//  Console buffer sizes and timing
//---------------------------------------------------------
static const int CONDRV_TX_BUFFER_SIZE = 256; // smaller will cause transmission failures due to overflow at intense logging
static const int CONDRV_RX_BUFFER_SIZE = 256; // don't need it this big here, but 128 causes runtime error: uart_driver_install(1942): uart rx buffer length error

// UART speed
static const int CONDRV_UART_TX_BPS = 115200; // 115.2 kbps

// Time [RTOS ticks] to transmit the entire TX buffer
static const TickType_t CONDRV_UART_TX_BUFFER_TICKS = 1 + pdMS_TO_TICKS((1000 * (CONDRV_TX_BUFFER_SIZE * (8 + 2))) / CONDRV_UART_TX_BPS); // 115.2 kbps
static const TickType_t CONDRV_USB_TX_BUFFER_TICKS = 1 + pdMS_TO_TICKS((1000 * (CONDRV_TX_BUFFER_SIZE * 8)) / 1000000);                   // assuming 1 Mbps

//=============================================================================
//  Determine the consoleDriver backend, either:
//  - CONDRV_BACKEND_USB_SERIAL_JTAG
//  - CONDRV_BACKEND_UART
//=============================================================================
#if ((defined(CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG_ENABLED) && (CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG_ENABLED == 1)) && \
     (defined(SOC_USB_SERIAL_JTAG_SUPPORTED) && (SOC_USB_SERIAL_JTAG_SUPPORTED == 1)))
//---------------------------------
//  USB Serial JTAG
//
//  ESP32-C3, C6, S3
//---------------------------------
#define CONDRV_BACKEND_USB_SERIAL_JTAG 1
#include <driver/usb_serial_jtag.h>

#else
//---------------------------------
//  UART
//
//  ESP32
//---------------------------------
#define CONDRV_BACKEND_UART 1
#include <driver/uart.h>
#if defined(CONFIG_ESP_CONSOLE_UART) && (CONFIG_ESP_CONSOLE_UART == 1)
// Use configured UART port
#define CONDRV_UART_NUM ((uart_port_t)CONFIG_ESP_CONSOLE_UART_NUM)
#else
// Assume UART port 0
#define CONDRV_UART_NUM UART_NUM_0
#endif
#endif

//=============================================================================
//  Initialize the consoleDriver backend
//
//  Do NOT call Serial.begin()
//=============================================================================
void ConsoleDriver::init(void) {
    esp_err_t rv;
    ESP_LOGI(TAG, "Install driver for console logging and command input...");
#if defined(CONDRV_BACKEND_USB_SERIAL_JTAG)
    //---------------------------------
    //  Init USB Serial JTAG
    //---------------------------------
    if (usb_serial_jtag_is_driver_installed()) {
        isInstalled = true;
        ESP_LOGI(TAG, "Using the already installed USB Serial JTAG driver"); // never seen
    } else {
        usb_serial_jtag_driver_config_t cfg = {
            .tx_buffer_size = CONDRV_TX_BUFFER_SIZE,
            .rx_buffer_size = CONDRV_RX_BUFFER_SIZE,
        };

        rv = usb_serial_jtag_driver_install(&cfg);
        if (rv == ESP_OK) {
            isInstalled = true;
            ESP_LOGI(TAG, "Installed USB Serial JTAG driver");
        } else {
            ESP_LOGE(TAG, "FAILED to install USB Serial JTAG driver: `%s`", esp_err_to_name(rv)); // will this show up anyway?
        }
    }
#else
    //---------------------------------
    //  Init UART
    //---------------------------------
    if (uart_is_driver_installed(CONDRV_UART_NUM)) {
        isInstalled = true;
        ESP_LOGI(TAG, "Using the already installed UART driver");
    } else {
        uart_config_t uartCfg = {
            .baud_rate = CONDRV_UART_TX_BPS,
            .data_bits = UART_DATA_8_BITS,
            .parity = UART_PARITY_DISABLE,
            .stop_bits = UART_STOP_BITS_1,
            .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, // no RTS/CTS
            .source_clk = UART_SCLK_DEFAULT,
        };

        rv = uart_driver_install(CONDRV_UART_NUM,
                                 CONDRV_RX_BUFFER_SIZE,
                                 CONDRV_TX_BUFFER_SIZE,
                                 /*event_queue_size=*/0,
                                 /*event_queue=*/NULL,
                                 /*flags=*/0);
        if (rv == ESP_OK) {
            rv = uart_param_config(CONDRV_UART_NUM, &uartCfg);
        }
        if (rv == ESP_OK) {
            isInstalled = true;
            ESP_LOGI(TAG, "Installed UART driver");
        } else {
            ESP_LOGE(TAG, "FAILED to install/configure UART driver: `%s`", esp_err_to_name(rv)); // will this show up anyway?
        }
    }
#endif
}

//=============================================================================
//  Try to read one single character from the console
//
//  Returns the read character, or 0x00 if none available
//=============================================================================
char ConsoleDriver::readChar(void) {
    char c = 0x00;
#if defined(CONDRV_BACKEND_USB_SERIAL_JTAG)
    (void)usb_serial_jtag_read_bytes(&c, 1, 0);
#else
    (void)uart_read_bytes(CONDRV_UART_NUM, &c, 1, 0);
#endif
    return (c);
}

//=============================================================================
//  Write (text) buffer to the console
//
//  Will retry a few times before giving up
//=============================================================================
void ConsoleDriver::writeBuffer(const char *buffer, size_t length) {
    if (!isInstalled || (buffer == nullptr) || (length == 0)) {
        return;
    }

    size_t written = 0;
    int retryCounter = 0;
    while (written < length) {
#if defined(CONDRV_BACKEND_USB_SERIAL_JTAG)
        int chunkSizeWritten = usb_serial_jtag_write_bytes(buffer + written, (length - written), 0);
#else
        int chunkSizeWritten = uart_tx_chars(CONDRV_UART_NUM, buffer + written, (uint32_t)(length - written));
#endif
        if (chunkSizeWritten > 0) {
            // Did send some
            written += chunkSizeWritten;
            if (written >= length) {
                break; // all done
            } // else: not all yet
        } else {
            // Nothing sent, TX buffer remains full?
            if (retryCounter >= 3) {
                txFailures++;
                break; // giving up (no monitor connected?)
            }
            retryCounter++;
            if (retryCounter > txMaxRetries) {
                txMaxRetries = retryCounter;
            }
        }
        // Wait at most the time required to transmit one entire buffer, then try the rest
#if defined(CONDRV_BACKEND_USB_SERIAL_JTAG)
        (void)usb_serial_jtag_wait_tx_done(CONDRV_USB_TX_BUFFER_TICKS);
#else
        (void)uart_wait_tx_done(CONDRV_UART_NUM, CONDRV_UART_TX_BUFFER_TICKS);
#endif
    }
}

//=========================================================
//  Flush the consoleDriver input and output
//=========================================================
void ConsoleDriver::flush(void) {
#if defined(CONDRV_BACKEND_USB_SERIAL_JTAG)
    // USB Serial JTAG driver has no explicit flush API in this SDK path
#else
    // UART
    (void)uart_wait_tx_done(CONDRV_UART_NUM, CONDRV_UART_TX_BUFFER_TICKS);
    uart_flush_input(CONDRV_UART_NUM);
#endif
}

//=========================================================
//  Log consoleDriver diagnostics
//=========================================================
void ConsoleDriver::logDiagnostics(void) {
    LOG("Console connection=");
#if defined(CONDRV_BACKEND_USB_SERIAL_JTAG)
    LOG("USB-JTAG\n");
#else
    LOG("UART\n");
#endif
    if (txFailures) {
        LOG("Console TX failures=%u\n", txFailures);
    } else {
        LOG("Console TX retries=%u\n", txMaxRetries);
    }
}
