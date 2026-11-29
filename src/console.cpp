#include <Arduino.h>
#include <AsyncTCP.h>
#include <WiFi.h>

#include "hal.h"
#include "logger.h"
#include "oled.h"
#include "mynetwork.h"
#include "system.h"
#include "dotmatrix.h"
#include "neopixel_ring.h"
#include "hw_console.h"

#define TAG "CONS"

static bool isNeopixelAnimationActive = false; // default: Neopixel ring is NOT active

void consoleLoop(unsigned long currentMillis) {
    // Simple console, using single char commands
    char cmd;
    if (hwConsoleReadChar(&cmd)) {
        switch (cmd) {
        case '\r':
        case '\n':
            // ignore
            break;
        case '?':
            LOG_PRINTF("* = restart\n");
            LOG_PRINTF("! = crash\n");
            LOG_PRINTF("a = analog read (mV)\n");
            LOG_PRINTF("d = disconnect WiFi (and reconnect) - using reconnect()\n");
            LOG_PRINTF("D = disconnect WiFi (and reconnect) - using disconnect()\n");
            LOG_PRINTF("f = forget network settings (and disconnect)\n");
            LOG_PRINTF("l = endless loop (Watchdog should reset the system)\n");
            LOG_PRINTF("m = memory info\n");
            LOG_PRINTF("n = network info\n");
            LOG_PRINTF("o = show millis() on OLED\n");
            LOG_PRINTF("O = clear OLED\n");
            LOG_PRINTF("q = toggle Neopixel ring animation\n");
            LOG_PRINTF("Q = erase Neopixel ring\n");
            LOG_PRINTF("k = kill Neopixel ring\n");
            LOG_PRINTF("= = log statistics\n");
            LOG_PRINTF("- = rotate Neopixel ring to the left\n");
            LOG_PRINTF("+ = rotate Neopixel ring to the right\n");
            LOG_PRINTF("s = system info\n");
            LOG_PRINTF("x = show `Hello!` on dotMatrix\n");
            LOG_PRINTF("X = clear dotMatrix\n");
            LOG_PRINTF("0...6 = set log level for the console\n");
            break;
        case '*':
            LOG_PRINTF("Do restart...\n");
            hwConsoleFlush();
            ESP.restart();
            break;
        case '!':
            LOG_PRINTF("Do crash...\n");
            hwConsoleFlush();
            {
                char *cptr = nullptr;
                *cptr = '!';
            }
            break;
        case 'a': {
            LOG_PRINTF("Analog read: %u mV\n", hal.readAnalog());
        } break;
        case 'd':
            LOG_PRINTF("Do disconnect/reconnect WiFi - using reconnect()\n");
            if (!WiFi.reconnect()) {
                LOGE("ERROR: Failed to reconnect WiFi");
            }
            break;
        case 'D':
            LOG_PRINTF("Do disconnect/reconnect WiFi - using disconnect()\n");
            if (!WiFi.disconnect(/*radio Off*/ false, /*erase AP info*/ false)) {
                LOGE("ERROR: Failed to disconnect WiFi");
            }
            break;
        case 'f':
            forgetNetwork();
            break;
        case 'l':
            LOG_PRINTF("Entering endless loop, the Watchdog should reset the system soon...\n");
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
            logConsoleTxStatistics();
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
            LOG_SET_LEVEL((esp_log_level_t)(cmd - '0'));
            LOG_SHOW_LEVEL();
            break;
        default:
            LOG_PRINTF("Unknown command=`%c`\n", cmd);
            break;
        }
    }
    if (isNeopixelAnimationActive) {
        loopNeopixelRing(currentMillis);
    }
}
