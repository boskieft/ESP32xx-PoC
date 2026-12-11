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
    LOG("\tn = network info\n");
    LOG("\to = show millis() on OLED\n");
    LOG("\tO = clear OLED\n");
    LOG("\tx = show `Hello!` on dotMatrix\n");
    LOG("\tX = clear dotMatrix\n");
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
    case 'x':
        dmx.showMessage("Hello!");
        break;
    case 'X':
        dmx.showMessage("");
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
