#pragma once

#include <stdbool.h>
#include <stddef.h>

void hwConsoleInit(void);
bool hwConsoleReadChar(char *outChar);
void hwConsoleFlush(void);
size_t hwConsoleWrite(const char *buffer, size_t length);
void logConsoleTxStatistics(void);