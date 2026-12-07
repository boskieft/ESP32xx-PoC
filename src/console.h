#pragma once
/*
***********************************************************************************************************************
    Console

    Handle commands from the console input

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <stdint.h> // for uint8_t

//=============================================================================
//  Console command base class
//
//  To be used for Module specific commands,
//  like WiFi, NTP, Master, etc.
//=============================================================================
class ConsoleCommand {
  private:
    const char *keyword;

  public:
    ConsoleCommand(const char *arg_keyword) : keyword(arg_keyword) {}

    const char *getKeyword(void) const {
        return (keyword);
    }

    // Module specific usage info, to be shown when using `?` argument
    virtual void usage(void) const = 0;

    // Module specific command handling
    virtual void doCommand(uint8_t argc, char *argv[]) const = 0;
};

// Function prototypes
void loopConsoleHandler(unsigned long currentMillis);
