#pragma once
/*
***********************************************************************************************************************
    Console driver to handle low-level console I/O

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <stddef.h>

class ConsoleDriver {
  private:
    unsigned int txFailures = 0;
    unsigned int txMaxRetries = 0;
    bool isInstalled = false;

  public:
    void init(void);
    char readChar(void); // returns 0x00 when nothing read
    void writeBuffer(const char *buffer, size_t length);
    void flush(void);

    void logDiagnostics(void);
};

// Max buffer sizes for console driver
// NOTE: these are the usable content sizes, without 0x00 string termination
const int CONDRV_TX_BUFFER_SIZE = 256; // smaller will cause transmission failures due to overflow at intense logging
const int CONDRV_RX_BUFFER_SIZE = 256; // don't need it this big here, but 128 causes runtime error: uart_driver_install(1942): uart rx buffer length error

// Function prototypes
extern ConsoleDriver consoleDriver;
