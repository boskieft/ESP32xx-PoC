/*
***********************************************************************************************************************
    Console input handler

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <WiFi.h>

#include "hal.h"
#include "console.h"
#include "console_driver.h"
#include "console_handler.h"

#include "oled.h"
#include "dotmatrix.h"
#include "mynetwork.h"
#include "neopixel_ring.h"

#define TAG "CONHAN"

static const int MAX_TOKENS = 11; // command itself + max 10 args
static const int MAX_LINE_LEN = 50;

//--------------------------------------------------
//  Console commands in external files
//
//  Refer to stub when not implemented
//  Using `extern "C"` to prevent C++ name mangling
//--------------------------------------------------
extern "C" ConsoleCommand *getStubConsole(void) {
    return (nullptr);
}

extern "C" ConsoleCommand *getConsoleConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getSystemConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getDebugVarConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getStatusLEDConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getStatusDisplayConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getWifiConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getNTPConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getFilesConsole() __attribute__((weak, alias("getStubConsole")));

//--------------------------------------------------
//  Standard console commands
//
//  Will be listed and processed in this order
//--------------------------------------------------
static ConsoleCommand *consoleCommands[] = {
    getConsoleConsole(),       // Console
    getSystemConsole(),        // System
    getDebugVarConsole(),      // Debug Variables
    getStatusLEDConsole(),     // Status LED
    getStatusDisplayConsole(), // Status Display
    getWifiConsole(),          // WiFi
    getNTPConsole(),           // NTP
    getFilesConsole(),         // Files
};

// #################################################################################################
static bool isNeopixelAnimationActive = false; // default: Neopixel ring is NOT active

static void listSingleCharCommands(void) {
    console.logPrintf("Single char console commands:\n");
    console.logPrintf("\ta = analog read (mV)\n");
    console.logPrintf("\td = disconnect WiFi (and reconnect) - using reconnect()\n");
    console.logPrintf("\tD = disconnect WiFi (and reconnect) - using disconnect()\n");
    console.logPrintf("\tf = forget network settings (and disconnect)\n");
    console.logPrintf("\th = help (this single char command info)\n");
    console.logPrintf("\tl = endless loop (Watchdog should reset the system)\n");
    console.logPrintf("\tn = network info\n");
    console.logPrintf("\to = show millis() on OLED\n");
    console.logPrintf("\tO = clear OLED\n");
    console.logPrintf("\tq = toggle Neopixel ring animation\n");
    console.logPrintf("\tQ = erase Neopixel ring\n");
    console.logPrintf("\tk = kill Neopixel ring\n");
    console.logPrintf("\t= = log statistics\n");
    console.logPrintf("\t- = rotate Neopixel ring to the left\n");
    console.logPrintf("\t+ = rotate Neopixel ring to the right\n");
    console.logPrintf("\tx = show `Hello!` on dotMatrix\n");
    console.logPrintf("\tX = clear dotMatrix\n");
    console.logPrintf("\t0...6 = set log level for the console\n");
}

static void doSingleCharCommand(char cmd) {
    switch (cmd) {
    case '\r':
    case '\n':
        // ignore
        break;
    case '?':
        listSingleCharCommands();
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
    case 'h':
        listSingleCharCommands();
        break;
    case 'l':
        console.logPrintf("Entering endless loop, the Watchdog should reset the system soon...\n");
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
        console.setLogLevel("*", (esp_log_level_t)(cmd - '0'));
        console.showLogLevel("*");
        break;
    default:
        console.logPrintf("Unknown command=`%c`\n", cmd);
        break;
    }
}

// #################################################################################################

//--------------------------------------------------
//  Do the console command
//--------------------------------------------------
static void listStandardCommands(void) {
    console.logPrintf("Console commands [options|?]:\n");
    for (auto cmd : consoleCommands) {
        if (cmd != nullptr) {
            console.logPrintf("\t%s\n", cmd->getKeyword());
        } // else: command not implemented, so ignore
    }
}

static bool doStandardCommand(uint8_t argc, char *argv[]) {
    for (auto cmd : consoleCommands) {
        if ((cmd != nullptr && strcmp(argv[0], cmd->getKeyword()) == 0)) {
            cmd->doCommand(argc, argv);
            return (true);
        } // else: command not implemented, or command does not match, so ignore
    }
    return false; // No matching command found
}

static void doCommand(uint8_t argc, char *argv[]) {
    if (strcmp(argv[0], "?") == 0) {
        listStandardCommands();
        listSingleCharCommands(); //@@@TODO: remove once all single commands have been ported to standard commands
    } else if (doStandardCommand(argc, argv)) {
    } else {
        doSingleCharCommand(argv[0][0]); //@@@TODO: remove once all single commands have been ported to standard commands
    }
}

//--------------------------------------------------
//  Parse arguments from received line
//  and do the Console command
//--------------------------------------------------
static void parseLine(char *tokenPtr) {
    uint8_t argc = 0;
    char *argv[MAX_TOKENS];
    char *endPtr = nullptr;

    while (argc < MAX_TOKENS) {
        while ((*tokenPtr == ' ')) {
            tokenPtr++; // skip leading spaces before token
        }

        if (*tokenPtr == 0x00) {
            break; // all done
        }

        if ((endPtr = strchr(tokenPtr, ' '))) {
            *endPtr = 0x00; // terminate token
            endPtr++;
        }
        // else: last token, is automatically terminated by end of line

        argv[argc] = tokenPtr; // store token
        argc++;

        if (endPtr) {
            // Move to next token (if any)
            tokenPtr = endPtr;
        } else {
            // No next token after this one, all done
            break;
        }
    }

    if (endPtr) {
        while (*endPtr == ' ') {
            // skip leading spaces in remaining line
            endPtr++;
        }
        if (*endPtr != 0x00) {
            console.logPrintf("\nWARNING: ignored extra input=`%s`\n", endPtr);
        }
    }

    if (argc) {
        doCommand(argc, argv);
    }
}

//--------------------------------------------------
//  Call frequently
//--------------------------------------------------
void loopConsoleHandler(unsigned long currentMillis) {
    static char line[MAX_LINE_LEN + 1]; // reserve 1 for 0x00
    static int linePos = 0;
    char ch;

    for (;;) {
        if (!(ch = consoleDriver.readChar())) {
            break; // out of for loop if no char received
        }

        //-----------------------------
        //  Handle received char
        //-----------------------------
        switch (ch) {
        case '\n': // LF, ignore
            break;

        case '\r':
            //--------------------------------------------------
            //  Enter key (CR)
            //
            //  Terminate line and process
            //--------------------------------------------------
            console.logPrintf("%c", ch); // echo to Terminal(s) (preventing need for local echo in Terminal)
            line[linePos] = 0x00;
            parseLine(line);

            // After parsing, repair the token separators (needed for "Redo")
            for (int i = 0; i < linePos; i++) {
                if (line[i] == 0x00) {
                    line[i] = ' ';
                }
            }
            linePos = 0; // ready for next input
            break;

        case '\b': // Backspace key
        case 127:  // Del or Backspace key
            //--------------------------------------------------
            //  Backspace
            //
            //  Erase previous char from external Terminal
            //  and from line
            //--------------------------------------------------
            if (linePos > 0) {
                console.logPrintf("\b \b"); // erase previous char from Terminal
                linePos--;
            } // else: already at start of line, ignore
            break;

        default:
            //--------------------------------------------------
            //  Normal char
            //
            //  Show on Terminal(s), and add to line
            //--------------------------------------------------
            if (linePos < (sizeof(line) - 1)) {
                console.logPrintf("%c", ch); // echo to Terminal(s) (preventing need for local echo in Terminal)
                line[linePos] = ch;          // add to line
                linePos++;
            } // else: line is full, ignore additional chars
            break;
        }
    }
    if (isNeopixelAnimationActive) {
        loopNeopixelRing(currentMillis); //@@@TODO: refactor
    }
}
