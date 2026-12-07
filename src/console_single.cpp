/*
***********************************************************************************************************************
    Single Command console input handler

    @@@TODO: remove once all single commands have been ported to standard commands

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <WiFi.h>

#include "hal.h"
#include "console_driver.h"
#include "console_single.h"
#include "logger.h"

#include "oled.h"
#include "dotmatrix.h"
#include "mynetwork.h"
#include "neopixel_ring.h"

#define TAG "CONSIN"

static bool isNeopixelAnimationActive = false; // default: Neopixel ring is NOT active

void listSingleCharCommands(void) {
    LOG("Single char console commands:\n");
    LOG("\ta = analog read (mV)\n");
    LOG("\td = disconnect WiFi (and reconnect) - using reconnect()\n");
    LOG("\tD = disconnect WiFi (and reconnect) - using disconnect()\n");
    LOG("\tf = forget network settings (and disconnect)\n");
    LOG("\th = help (this single char command info)\n");
    LOG("\tl = endless loop (Watchdog should reset the system)\n");
    LOG("\tn = network info\n");
    LOG("\to = show millis() on OLED\n");
    LOG("\tO = clear OLED\n");
    LOG("\tq = toggle Neopixel ring animation\n");
    LOG("\tQ = erase Neopixel ring\n");
    LOG("\tk = kill Neopixel ring\n");
    LOG("\t= = log statistics\n");
    LOG("\t- = rotate Neopixel ring to the left\n");
    LOG("\t+ = rotate Neopixel ring to the right\n");
    LOG("\tx = show `Hello!` on dotMatrix\n");
    LOG("\tX = clear dotMatrix\n");
    LOG("\t0...6 = set log level for the console\n");
}

void doSingleCharCommand(char cmd) {
    switch (cmd) {
    case '\r':
    case '\n':
        // ignore
        break;
    case '?':
        listSingleCharCommands();
        break;
    case 'a': {
        LOG("Analog read: %u mV\n", hal.readAnalog());
    } break;
    case 'd':
        LOG("Do disconnect/reconnect WiFi - using reconnect()\n");
        if (!WiFi.reconnect()) {
            ESP_LOGE(TAG, "ERROR: Failed to reconnect WiFi");
        }
        break;
    case 'D':
        LOG("Do disconnect/reconnect WiFi - using disconnect()\n");
        if (!WiFi.disconnect(/*radio Off*/ false, /*erase AP info*/ false)) {
            ESP_LOGE(TAG, "ERROR: Failed to disconnect WiFi");
        }
        break;
    case 'f':
        forgetNetwork();
        break;
    case 'h':
        listSingleCharCommands();
        break;
    case 'l':
        LOG("Entering endless loop, the Watchdog should reset the system soon...\n");
        while (true) {
            // Endless loop
        }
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
    case ('0' + ESP_LOG_NONE):
    case ('0' + ESP_LOG_ERROR):
    case ('0' + ESP_LOG_WARN):
    case ('0' + ESP_LOG_INFO):
    case ('0' + ESP_LOG_DEBUG):
    case ('0' + ESP_LOG_VERBOSE):
    case ('0' + ESP_LOG_VERBOSE + 1): // out of range, use to test error handling
        logger.setLevel("*", (esp_log_level_t)(cmd - '0'));
        logger.showLevel("*");
        break;
    default:
        LOG("Unknown command=`%c`\n", cmd);
        break;
    }
}

void loopSingleCharCommands(unsigned long currentMillis) {
    if (isNeopixelAnimationActive) {
        loopNeopixelRing(currentMillis);
    }
}
