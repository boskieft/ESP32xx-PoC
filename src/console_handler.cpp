/*
***********************************************************************************************************************
    Console input handler

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <Arduino.h>
#include <WiFi.h>

#include "hal.h"
#include "oled.h"
#include "mynetwork.h"
#include "system.h"
#include "dotmatrix.h"
#include "neopixel_ring.h"
#include "console.h"
#include "console_driver.h"
#include "console_handler.h"

#define TAG "CONHAN"

static bool isNeopixelAnimationActive = false; // default: Neopixel ring is NOT active

void consoleInputHandler(unsigned long currentMillis) {
    // Simple console, using single char commands
    char cmd;
    if ((cmd = consoleDriver.readChar())) {
        switch (cmd) {
        case '\r':
        case '\n':
            // ignore
            break;
        case '?':
            console.logPrintf("* = restart\n");
            console.logPrintf("! = crash\n");
            console.logPrintf("a = analog read (mV)\n");
            console.logPrintf("d = disconnect WiFi (and reconnect) - using reconnect()\n");
            console.logPrintf("D = disconnect WiFi (and reconnect) - using disconnect()\n");
            console.logPrintf("f = forget network settings (and disconnect)\n");
            console.logPrintf("l = endless loop (Watchdog should reset the system)\n");
            console.logPrintf("m = memory info\n");
            console.logPrintf("n = network info\n");
            console.logPrintf("o = show millis() on OLED\n");
            console.logPrintf("O = clear OLED\n");
            console.logPrintf("q = toggle Neopixel ring animation\n");
            console.logPrintf("Q = erase Neopixel ring\n");
            console.logPrintf("k = kill Neopixel ring\n");
            console.logPrintf("= = log statistics\n");
            console.logPrintf("- = rotate Neopixel ring to the left\n");
            console.logPrintf("+ = rotate Neopixel ring to the right\n");
            console.logPrintf("s = system info\n");
            console.logPrintf("x = show `Hello!` on dotMatrix\n");
            console.logPrintf("X = clear dotMatrix\n");
            console.logPrintf("0...6 = set log level for the console\n");
            break;
        case '*':
            console.logPrintf("Do restart...\n");
            consoleDriver.flush();
            ESP.restart();
            break;
        case '!':
            console.logPrintf("Do crash...\n");
            consoleDriver.flush();
            {
                char *cptr = nullptr;
                *cptr = '!';
            }
            break;
        case 'a': {
            console.logPrintf("Analog read: %u mV\n", hal.readAnalog());
        } break;
        case 'd':
            console.logPrintf("Do disconnect/reconnect WiFi - using reconnect()\n");
            if (!WiFi.reconnect()) {
                ESP_LOGE(TAG, "ERROR: Failed to reconnect WiFi");
            }
            break;
        case 'D':
            console.logPrintf("Do disconnect/reconnect WiFi - using disconnect()\n");
            if (!WiFi.disconnect(/*radio Off*/ false, /*erase AP info*/ false)) {
                ESP_LOGE(TAG, "ERROR: Failed to disconnect WiFi");
            }
            break;
        case 'f':
            forgetNetwork();
            break;
        case 'l':
            console.logPrintf("Entering endless loop, the Watchdog should reset the system soon...\n");
            while (true) {
                // Endless loop
            }
            break;
        case 'm':
            showMemoryInfo();
            break;
        case 'n':
            showNetworkInfo();
            break;
        case 'o':
            oledLog.print(millis());
            oledLog.writeChar('\n');
            break;
        case 'O':
            oledLog.writeChar('\f');
            // Note: used text lib u8x8 does not support setPowerSave()
            break;
        case 'q':
            isNeopixelAnimationActive = !isNeopixelAnimationActive;
            break;
        case 'Q':
            allBlackNeopixelRing();
            break;
        case '/':
            killNeopixelRing();
            break;
        case '=':
            logNeopixelStatistics();
            consoleDriver.logDiagnostics();
            break;
        case '-':
            rotateLeftRing();
            break;
        case '+':
            rotateRightRing();
            break;
        case 'x':
            dmx.showMessage("Hello!");
            break;
        case 'X':
            dmx.showMessage("");
            break;
        case 's':
            showSystemInfo();
            break;
        case ('0' + ESP_LOG_NONE):
        case ('0' + ESP_LOG_ERROR):
        case ('0' + ESP_LOG_WARN):
        case ('0' + ESP_LOG_INFO):
        case ('0' + ESP_LOG_DEBUG):
        case ('0' + ESP_LOG_VERBOSE):
        case ('0' + ESP_LOG_VERBOSE + 1): // out of range, use to test error handling
            console.setLogLevel("*", (esp_log_level_t)(cmd - '0'));
            console.showLogLevel("*");
            break;
        default:
            console.logPrintf("Unknown command=`%c`\n", cmd);
            break;
        }
    } // else: no char from console input
    if (isNeopixelAnimationActive) {
        loopNeopixelRing(currentMillis);
    }
}
