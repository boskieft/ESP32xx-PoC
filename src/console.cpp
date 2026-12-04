/*
***********************************************************************************************************************
    ESP-IDF based logging to the console

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <Arduino.h>
#include <stdarg.h>
#include <stdio.h>

#include "console.h"
#include "console_driver.h"
#include "system.h" // to show memory info ASAP at startup

#define TAG "CONSOL"

Console console;

//=============================================================================
//  Console output functions
//=============================================================================
//---------------------------------------------------------
//  Formatted write to the consoleDriver
//---------------------------------------------------------
void Console::formattedWrite(const char *format, va_list args) {
    if (format == nullptr) {
        return;
    }

    char buffer[384];
    int len = vsnprintf(buffer, sizeof(buffer), format, args);
    if (len <= 0) { // format error or empty output
        return;
    }

    if (len >= sizeof(buffer)) { // buffer too small, output truncated
        len = sizeof(buffer) - 1;
    }
    consoleDriver.writeBuffer(buffer, len);
}

//---------------------------------------------------------
//  Static wrapper used by esp_log_set_vprintf()
//---------------------------------------------------------
inline static int consoleFormattedWrite(const char *format, va_list args) {
    console.formattedWrite(format, args);
    return (0); // esp_log_set_vprintf() expects an int return value
}

//---------------------------------------------------------
//  Printf to the console
//---------------------------------------------------------
void Console::logPrintf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    console.formattedWrite(format, args);
    va_end(args);
}

//=============================================================================
//  Log level functions
//=============================================================================
//---------------------------------------------------------
//  Show the log level for the 'tag' module
//---------------------------------------------------------
void Console::showLogLevel(const char *tag) {
    if (tag == NULL) {
        ESP_LOGE(TAG, "ERROR: tag is NULL, cannot show log level");
        return;
    }
    esp_log_level_t level = esp_log_level_get(tag);

    if (isValidLogLevel(level)) {
        console.logPrintf("Log level=%d(%c) for tag=`%s`\n", level, levelToChar(level), tag);
    } else {
        console.logPrintf("ERROR: Invalid log level=%d for tag=`%s`\n", level, tag);
    }

    console.logPrintf("------------------------------------\n");
    ESP_LOGE(tag, "ERROR test message");
    ESP_LOGW(tag, "WARNING test message");
    ESP_LOGI(tag, "INFO test message");
    ESP_LOGD(tag, "DEBUG test message");
    ESP_LOGV(tag, "VERBOSE test message");
    console.logPrintf("------------------------------------\n");
}

//---------------------------------------------------------
//  Set the log level for the 'tag' module
//  using ESP_LOG_* numeric value
//---------------------------------------------------------
void Console::setLogLevel(const char *tag, const esp_log_level_t level) { // ESP_LOG_* numeric value
    if (tag == NULL) {
        ESP_LOGE(TAG, "ERROR: tag is NULL, cannot set log level");
        return;
    }
    if (isValidLogLevel(level)) {
        esp_log_level_t maxLevel = getMaxLogLevel();
        if (level > maxLevel) {
            ESP_LOGW(TAG, "WARNING: Log level=%d(%c) for tag=`%s` is higher than limit=%d(%c) in platformio.ini",
                     level, levelToChar(level),
                     tag,
                     maxLevel, levelToChar(maxLevel));
        }
        esp_log_level_set(tag, level); // for this module
    } else {
        ESP_LOGE(TAG, "ERROR: Invalid log level=%d for tag=`%s`, using DEBUG instead", level, tag);
        esp_log_level_set(tag, ESP_LOG_DEBUG); // for this module
    }
}

//---------------------------------------------------------
//  Set the log level for the 'tag' module
//  using single char representing ESP_LOG_* value
//---------------------------------------------------------
void Console::setLogLevel(const char *tag, const char level) { // single char representing ESP_LOG_* value, e.g. 'E' for ESP_LOG_ERROR
    if (tag == NULL) {
        ESP_LOGE(TAG, "ERROR: tag is NULL, cannot set log level");
        return;
    }
    for (int i = 0; i < strlen(logLevelChars); i++) {
        if (logLevelChars[i] == level) {
            setLogLevel(tag, (esp_log_level_t)i);
            return;
        }
    }
    ESP_LOGE(TAG, "ERROR: Invalid log level=`%c` for tag=`%s`, using DEBUG instead", level, tag);
    esp_log_level_set(tag, ESP_LOG_DEBUG); // for the named module
}

//=============================================================================
//  Start the console
//
//  Specify the default log level for all modules, e.g. ESP_LOG_DEBUG
//  Can be overruled per module with setLogLevel(TAG, ...)
//=============================================================================
void Console::start(esp_log_level_t defaultLevel) {
    esp_log_level_set("*", ESP_LOG_DEBUG); // start with DEBUG, set to defaultLevel later
    consoleDriver.init();
    delay(5000); // wait for monitor to open

    // Replace default ESP_LOG sink to prevent blocking when consoleDriver transport is disconnected/full
    esp_log_set_vprintf(consoleFormattedWrite);

    logPrintf("\n\n####################################\n"); // to clearly see where new logging starts
    logPrintf("Started ESP-IDF logger version=%d\n", CONFIG_LOG_VERSION);
    esp_log_level_t maxLevel = console.getMaxLogLevel();
    logPrintf("Configured maximum log level=%d(%c)\n", maxLevel, console.levelToChar(maxLevel));
    logResetReason();
    showMemoryInfo();

    logPrintf("Setting default: "); // no "\n" here, so log line about setting the level continues on the same line
    setLogLevel("*", defaultLevel); // set default log level for all modules
    showLogLevel("*");              // show the default log level for all modules
}

//=============================================================================
//  Console commands for console itself
//=============================================================================
class ConsoleConsole : public ConsoleCommand {
  public:
    ConsoleConsole() : ConsoleCommand("log") {} // constructor to set keyword

    void usage(void) const {
        console.logPrintf("---Usage---");
        console.logPrintf("%s \t\t\tShow info", getKeyword());
        console.logPrintf("%s <TAG> <n|e|w|i|d|v>\tSet log level for <TAG> module", getKeyword());
    }

    virtual void doCommand(uint8_t argc, char *argv[]) const {
        console.logPrintf(""); // always start on new line
        if (argc == 1) {
            // Log the diagnostics of the driver, the Console itself does not have any
            consoleDriver.logDiagnostics();
        } else {
            // Other commands
            if ((argc == 2) && (strcmp(argv[1], "?") == 0)) {
                usage();
            } else if (argc == 3) {
                console.setLogLevel(argv[1], toupper(argv[2][0]));
            } else {
                console.logPrintf("ERROR: Invalid argument, use `%s ?` for usage", argv[0]);
            }
        }
    }
};

extern "C" ConsoleCommand *getConsoleConsole() {
    static ConsoleConsole instance; // instantiate as static object
    return &instance;
}
