/*
***********************************************************************************************************************
    Console

    Handle commands from the console input

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <freertos/FreeRTOS.h>

#include "logger.h"
#include "console.h"
#include "console_driver.h"
#include "console_single.h" //@@@TODO: remove once all single commands have been ported to standard commands

#define TAG "CONSOL"

static const int MAX_TOKENS = 11; // command itself + max 10 args
static const int MAX_LINE_LEN = 50;

//=============================================================================
//  Console commands
//=============================================================================
//--------------------------------------------------
//  Console commands in external files
//
//  Refer to stub when not implemented
//  Using `extern "C"` to prevent C++ name mangling
//--------------------------------------------------
extern "C" ConsoleCommand *getStubConsole(void) {
    return (nullptr);
}

extern "C" ConsoleCommand *getLoggerConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getSystemConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getDebugVarConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getStatusLEDConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getStatusDisplayConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getNeopixelConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getDotmatrixConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getWifiConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getNTPConsole() __attribute__((weak, alias("getStubConsole")));
extern "C" ConsoleCommand *getFilesConsole() __attribute__((weak, alias("getStubConsole")));

//--------------------------------------------------
//  Standard console commands
//
//  Will be listed and processed in this order
//--------------------------------------------------
static ConsoleCommand *consoleCommands[] = {
    getLoggerConsole(),        // Logger
    getSystemConsole(),        // System
    getDebugVarConsole(),      // Debug Variables
    getStatusLEDConsole(),     // Status LED
    getStatusDisplayConsole(), // Status Display
    getNeopixelConsole(),      // Neopixel
    getDotmatrixConsole(),     // Dotmatrix
    getWifiConsole(),          // WiFi
    getNTPConsole(),           // NTP
    getFilesConsole(),         // Files
};

//=============================================================================
//  Do the console command
//=============================================================================
static void listStandardCommands(void) {
    LOG("Console commands [options|?]:\n");
    for (auto cmd : consoleCommands) {
        if (cmd != nullptr) {
            LOG("\t%s\n", cmd->getKeyword());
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

//=============================================================================
//  Parse arguments from received line
//  and do the Console command
//=============================================================================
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
            LOG("\nWARNING: ignored extra input=`%s`\n", endPtr);
        }
    }

    if (argc) {
        doCommand(argc, argv);
    }
}

//=============================================================================
//  Call frequently
//=============================================================================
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
            LOG("%c", ch); // echo to Terminal(s) (preventing need for local echo in Terminal)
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
                LOG("\b \b"); // erase previous char from Terminal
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
                LOG("%c", ch);      // echo to Terminal(s) (preventing need for local echo in Terminal)
                line[linePos] = ch; // add to line
                linePos++;
            } // else: line is full, ignore additional chars
            break;
        }
    }
    loopSingleCharCommands(currentMillis); //@@@TODO: remove once all single commands have been ported to standard commands
}
