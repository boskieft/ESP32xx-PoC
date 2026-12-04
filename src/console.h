#pragma once
/*
***********************************************************************************************************************
    ESP-IDF based logging to the console

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
-----------------------------------------------------------------------------------------------------------------------
    Typical platformio.ini settings:

    framework = arduino
    platform = https://github.com/pioarduino/platform-espressif32/releases/download/55.03.39/platform-espressif32.zip
    build_flags =
        [...]
        ; Next line enables ESP-IDF logging, instead of (more bloated) Arduino based logging
        -D USE_ESP_IDF_LOG=1
        -D CONFIG_LOG_COLORS=1
        ; Maximum log level for whole application (can be overruled for src files with LOG_LOCAL_LEVEL in build_src_flags)
        -D CORE_DEBUG_LEVEL=ESP_LOG_INFO
        [...]

    ; Extend the default build flags (also for used libs) with additional flags for the src directory only
    build_src_flags =
        ; Maximum log level for src files, can be higher (or lower, equal) than CORE_DEBUG_LEVEL
        -D LOG_LOCAL_LEVEL=ESP_LOG_VERBOSE
***********************************************************************************************************************
*/
#include <esp_log.h>

//=============================================================================
//  Console class for logging functions
//=============================================================================
class Console {
  private:
    // Single chars representing ESP_LOG_* values, same order as in esp_log_level_t
    static constexpr char logLevelChars[] = "NEWIDV";

    // Test if numeric log level is within valid range
    bool isValidLogLevel(esp_log_level_t level) {
        return ((level >= 0) && (level < strlen(logLevelChars)));
    }

    // Convert numeric log level to corresponding single char
    char levelToChar(esp_log_level_t level) {
        if (!isValidLogLevel(level)) {
            return '?';
        }
        return logLevelChars[level];
    }

    // Get the maximum log level allowed by the configuration
    esp_log_level_t getMaxLogLevel(void) {
        esp_log_level_t maxLevel = (esp_log_level_t)CONFIG_LOG_MAXIMUM_LEVEL;
#ifdef LOG_LOCAL_LEVEL
        // In platformio.ini the CORE_DEBUG_LEVEL is overwritten by LOG_LOCAL_LEVEL, use it instead
        maxLevel = (esp_log_level_t)LOG_LOCAL_LEVEL;
#endif
        return (maxLevel);
    }

  public:
    void start(esp_log_level_t defaultLevel);

    // ESP_LOGx() related functions
    void showLogLevel(const char *tag);
    void setLogLevel(const char *tag, const esp_log_level_t level); // ESP_LOG_* value
    void setLogLevel(const char *tag, const char level);            // single char representing ESP_LOG_* value, e.g. 'E' for ESP_LOG_ERROR

    // Formatted output functions for the console
    void formattedWrite(const char *format, va_list args);
    void logPrintf(const char *format, ...);
};

extern Console console;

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
