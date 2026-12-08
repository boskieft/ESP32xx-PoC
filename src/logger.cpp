/*
***********************************************************************************************************************
    Logger

    ESP-IDF based logging to the console

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>

#include "logger.h"
#include "console.h"
#include "console_driver.h"
#include "system.h" // to show memory info ASAP at startup

#define TAG "LOG_"

Logger logger;

//=============================================================================
//  Logger output functions
//=============================================================================
//---------------------------------------------------------
//  Formatted write to the consoleDriver
//---------------------------------------------------------
void Logger::formattedWrite(const char *format, va_list args) {
    if (format == nullptr) {
        return;
    }

    // USB-JTAG will NOT write anything when buffer is bigger than CONDRV_TX_BUFFER_SIZE
    // (UART backend does handle bigger buffers properly)
    // +1 for 0x00 termination by formatter, so full CONDRV_TX_BUFFER_SIZE is available for actual content
    char buffer[CONDRV_TX_BUFFER_SIZE + 1];

    int len = vsnprintf(buffer, sizeof(buffer), format, args); // returned len = intended output length, excl 0x00
    if (len <= 0) {
        return; // format error or empty output
    }

    if (len > CONDRV_TX_BUFFER_SIZE) {           // buffer too small for the formatted output
        len = CONDRV_TX_BUFFER_SIZE;             // truncate to max buffer size, to avoid USB-JTAG will show nothing
        buffer[CONDRV_TX_BUFFER_SIZE - 1] = '#'; // funny char at the end, to indicate truncation
    }
    consoleDriver.writeBuffer(buffer, len);
}

//---------------------------------------------------------
//  Static wrapper used by esp_log_set_vprintf()
//---------------------------------------------------------
inline static int consoleFormattedWrite(const char *format, va_list args) {
    logger.formattedWrite(format, args);
    return (0); // esp_log_set_vprintf() expects an int return value
}

//---------------------------------------------------------
//  Printf to the console
//
//  Note that the normal printf() also works independently.
//  However, that may cause truncation or out-of-order output
//  because it uses a different output mechanism.
//---------------------------------------------------------
void Logger::logPrintf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    formattedWrite(format, args);
    va_end(args);
}

//=============================================================================
//  Log level functions
//=============================================================================
//---------------------------------------------------------
//  Show the log level for the 'tag' module
//---------------------------------------------------------
void Logger::showLevel(const char *tag) {
    if (tag == nullptr) {
        ESP_LOGE(TAG, "ERROR: no tag, cannot show log level");
        return;
    }
    esp_log_level_t level = esp_log_level_get(tag);

    if (isValidLevel(level)) {
        logPrintf("Log level=%d(%c) for tag=`%s`\n", level, levelToChar(level), tag);
    } else {
        logPrintf("ERROR: Invalid log level=%d for tag=`%s`\n", level, tag);
    }

    logPrintf("------------------------------------\n");
    ESP_LOGE(tag, "ERROR test message");
    ESP_LOGW(tag, "WARNING test message");
    ESP_LOGI(tag, "INFO test message");
    ESP_LOGD(tag, "DEBUG test message");
    ESP_LOGV(tag, "VERBOSE test message");
    logPrintf("------------------------------------\n");
}

//---------------------------------------------------------
//  Set the log level for the 'tag' module
//  using ESP_LOG_* numeric value
//
//  NOTE: pioarduino has default tag caching enabled
//  (CONFIG_LOG_TAG_LEVEL_IMPL_CACHE_AND_LINKED_LIST)
//  that is based on the TAG pointer i/o contents.
//  As a result, changing log level on one module level
//  may affect other modules unexpectedly.
//---------------------------------------------------------
void Logger::setLevel(const char *tag, const esp_log_level_t level) { // ESP_LOG_* numeric value
    if (tag == nullptr) {
        logPrintf("ERROR: No tag, cannot set log level\n");
        return;
    }
    if (isValidLevel(level)) {
        esp_log_level_t maxLevel = getMaxLevel();
        if (level > maxLevel) {
            logPrintf("WARNING: Log level=%d(%c) for tag=`%s` is higher than limit=%d(%c) in platformio.ini\n",
                      level, levelToChar(level),
                      tag,
                      maxLevel, levelToChar(maxLevel));
        }
        esp_log_level_set(tag, level); // for this module
    } else {
        logPrintf("ERROR: Invalid log level=%d for tag=`%s`, using DEBUG instead\n", level, tag);
        esp_log_level_set(tag, ESP_LOG_DEBUG); // for this module
    }
}

//---------------------------------------------------------
//  Set the log level for the 'tag' module
//  using single char representing ESP_LOG_* value
//---------------------------------------------------------
void Logger::setLevel(const char *tag, const char level) { // single char representing ESP_LOG_* value, e.g. 'E' for ESP_LOG_ERROR
    if (tag == nullptr) {
        logPrintf("ERROR: No tag, cannot set log level\n");
        return;
    }
    for (int i = 0; i < strlen(logLevelChars); i++) {
        if (logLevelChars[i] == level) {
            setLevel(tag, (esp_log_level_t)i);
            return;
        }
    }
    logPrintf("ERROR: Invalid log level=`%c` for tag=`%s`, using DEBUG instead\n", level, tag);
    esp_log_level_set(tag, ESP_LOG_DEBUG); // for the named module
}

//=============================================================================
//  Start the logger
//
//  Specify the default log level for all modules, e.g. ESP_LOG_DEBUG
//  Can be overruled per module with setLevel(TAG, ...)
//=============================================================================
void Logger::start(esp_log_level_t defaultLevel) {
    // Start logging with DEBUG level, set to defaultLevel later
    esp_log_level_set("*", ESP_LOG_DEBUG);

    // Replace default ESP_LOG sink to prevent blocking when consoleDriver transport is disconnected/full
    esp_log_set_vprintf(consoleFormattedWrite);

    logPrintf("\n\n#######################################\n"); // to clearly see where new logging starts
    logPrintf("Started ESP-IDF logger version=%d\n", CONFIG_LOG_VERSION);
    esp_log_level_t maxLevel = getMaxLevel();
    logPrintf("Configured maximum log level=%d(%c)\n", maxLevel, levelToChar(maxLevel));

    logPrintf("Setting default: "); // no "\n" here, so log line about setting the level continues on the same line
    setLevel("*", defaultLevel);    // set default log level for all modules
    showLevel("*");                 // show the default log level for all modules
}

//-----------------------------------------------------------------------------
//  Log a test pattern and measure logging throughput
//  Typically: UART=11.5 kbytes/sec, USB-JTAG=350-450 kbytes/sec
//-----------------------------------------------------------------------------
static void logPattern(void) {
    int64_t startMicros = esp_timer_get_time();
    for (int i = 0; i < 100; i += 5) {
        // Max text length=256, here using length=250: 5 lines of 50 chars (incl \n) per iteration: "nnn |<   ...   >|\n"
        LOG("%03d |<%41s>|\n%03d |<%41s>|\n%03d |<%41s>|\n%03d |<%41s>|\n%03d |<%41s>|\n", i, " ", i + 1, " ", i + 2, " ", i + 3, " ", i + 4, " ");
    }
    consoleDriver.flush();
    int64_t durationMicros = esp_timer_get_time() - startMicros;
    if (durationMicros == 0) {
        durationMicros = 1; // prevent division by zero
    }
    int64_t charsPerSec = (/*lines=*/100 * /*chars=*/50 * 1000000LL) / durationMicros;
    LOG("Pattern logging took %lld microseconds, chars/sec=%lld\n", durationMicros, charsPerSec);
}

//=============================================================================
//  Console commands
//=============================================================================
class LoggerConsole : public ConsoleCommand {
  public:
    LoggerConsole() : ConsoleCommand("log") {} // constructor to set keyword

    void usage(void) const {
        LOG("---Usage---\n");
        LOG("%s \t\t\tShow current log level\n", getKeyword());
        LOG("%s <n|e|w|i|d|v>\tSet log level\n", getKeyword());
        LOG("%s pattern\t\tLog a long test pattern\n", getKeyword());
    }

    virtual void doCommand(uint8_t argc, char *argv[]) const {
        LOG("\n"); // always start on new line
        if (argc == 1) {
            // Log the diagnostics of the driver, the Console itself does not have any
            LOG("---Logger---\n");
            consoleDriver.logDiagnostics();
            logger.showLevel("*");
        } else {
            // Other commands
            if (argc == 2) {
                if (strcmp(argv[1], "?") == 0) {
                    usage();
                } else if (strcmp(argv[1], "pattern") == 0) {
                    logPattern();
                    consoleDriver.logDiagnostics();
                } else {
                    // Set log level for all modules
                    // Cannot do for individual modules because of caching:
                    // pioarduino uses CONFIG_LOG_TAG_LEVEL_IMPL_CACHE_AND_LINKED_LIST
                    if (isdigit(argv[1][0])) {
                        logger.setLevel("*", (esp_log_level_t)atoi(argv[1]));
                    } else {
                        logger.setLevel("*", toupper(argv[1][0]));
                    }
                }
            } else {
                LOG("ERROR: Invalid argument, use `%s ?` for usage\n", argv[0]);
            }
        }
    }
};

extern "C" ConsoleCommand *getLoggerConsole() {
    static LoggerConsole instance; // instantiate as static object
    return &instance;
}
