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

extern ConsoleDriver consoleDriver;
