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

#include "mynetwork.h"

#define TAG "CONSIN"

static bool isNeopixelAnimationActive = false; // default: Neopixel ring is NOT active

void listSingleCharCommands(void) {
    LOG("Single char console commands:\n");
    LOG("\ta = analog read (mV)\n");
    LOG("\td = disconnect WiFi (and reconnect) - using reconnect()\n");
    LOG("\tD = disconnect WiFi (and reconnect) - using disconnect()\n");
    LOG("\tf = forget network settings (and disconnect)\n");
    LOG("\tn = network info\n");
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
    default:
        LOG("Unknown command=`%c`\n", cmd);
        break;
    }
}
