/*
***********************************************************************************************************************
    System

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <cstdio>              // for sscanf
#include <ctime>               // for time functions (timespec, tm, clock_gettime, etc.)
#include <cerrno>              // for errno
#include <esp_system.h>        // for esp_restart, esp_reset_reason, etc.
#include <freertos/FreeRTOS.h> // for uxTaskGetNumberOfTasks
#include <esp_heap_caps.h>     // for heap_caps_* functions
#include "esp_chip_info.h"

#include "hal.h" // for getChipModel and getChipModelName
#include "system.h"
#include "console.h"
#include "logger.h"

#define TAG "SYS_"

MySystem mySystem;

void MySystem::_restartNow_cb(void *arg) {
#if (0 == 1)
    //@@@TODO: implement later
    MySystem *obj = (MySystem *)arg;
    unmountFS(); // always unmount the file system first, just to be sure
    if (obj->_forgetWifiRequest) {
        wifiForgetSSID();
    }
#endif
    LOG("Restarting now\n");
    esp_restart();
    // Should not get here
    for (;;) {
        taskYIELD();
    }
}

void MySystem::restartRequest(
    uint32_t delayMillis, // delay [ms] until restart
    bool forgetWifi) {    // whether to forget the WiFi (SSID, password) settings just before restarting

    LOG("Restart after delayMillis=%d\n", delayMillis);
    _forgetWifiRequest = forgetWifi;

    // Start timer to perform the delayed restart
    const esp_timer_create_args_t args = {
        .callback = _restartNow_cb,
        .arg = this, // MySystem context for callback
        .name = "systemRestartTimer"};

    esp_timer_create(&args, &_restartTimer);
    esp_timer_start_once(_restartTimer, delayMillis * 1000);
}

inline void MySystem::increaseUptime(uint8_t deltaSeconds) {
    uptimeSeconds += deltaSeconds;
    if (uptimeSeconds >= (60 * 60 * 24)) {
        uptimeSeconds = 0;
        uptimeDays++;
    }
}

void MySystem::determineMaxLoopInterval(unsigned long currentMillis) {
    static unsigned long previousMillis = 0;
    if (previousMillis != 0) {
        unsigned int deltaMillis = currentMillis - previousMillis;
        if (deltaMillis > mySystem.maxLoopIntervalMillis) {
            mySystem.maxLoopIntervalMillis = deltaMillis;
        }
    }
    previousMillis = currentMillis;
}

//--------------------------------------------------
//  Show the reason why the system was restarted
//--------------------------------------------------
void MySystem::showResetReason(void) {
    auto reason = esp_reset_reason();
    LOG("Reset reason=%d: ", (int)reason);
    switch (reason) {
    case ESP_RST_POWERON:
        LOG("Power On\n");
        break;
    case ESP_RST_EXT:
        LOG("External reset\n");
        break;
    case ESP_RST_SW:
        LOG("Software reset\n");
        break;
    case ESP_RST_PANIC:
        LOG("Panic or Exception\n");
        break;
    case ESP_RST_INT_WDT:
        LOG("Interrupt watchdog\n");
        break;
    case ESP_RST_TASK_WDT:
        LOG("Task watchdog\n");
        break;
    case ESP_RST_WDT:
        LOG("Other watchdog\n");
        break;
    case ESP_RST_DEEPSLEEP:
        LOG("Wake-up\n");
        break;
    case ESP_RST_BROWNOUT:
        LOG("Brownout\n");
        break;
    case ESP_RST_SDIO:
        LOG("SDIO\n");
        break;
    case ESP_RST_USB:
        LOG("USB\n");
        break;
    case ESP_RST_JTAG:
        LOG("JTAG\n");
        break;
    case ESP_RST_EFUSE:
        LOG("eFuse error\n");
        break;
    case ESP_RST_PWR_GLITCH:
        LOG("Power glitch\n");
        break;
    case ESP_RST_CPU_LOCKUP:
        LOG("Double exception\n");
        break;
    default:
        LOG("Unknown\n");
        break;
    }
}

void MySystem::showSpeed(void) {
    LOG("Max loop interval=%u ms\n", maxLoopIntervalMillis);
    LOG("Loops/sec=%u\n", loopsPerSecond);
}

//--------------------------------------------------
//  Show (log) the system info
//--------------------------------------------------
void MySystem::showSystemInfo(void) {
    showResetReason();
    LOG("ESP-IDF version=`%s`\n", esp_get_idf_version());
#ifdef ESP_ARDUINO_VERSION_STR
    //@@@TODO: remove once fully native ESP-IDF
    LOG("Arduino version=`%s`\n", ESP_ARDUINO_VERSION_STR);
#else
    LOG("Arduino version=?\n");
#endif
    LOG("App build timestamp=`%s`\n", __DATE__ ", " __TIME__);

    // ESP32xx chip info
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    esp_chip_model_t model = getChipModel(chip_info);
    LOG("Chip model=`%s` v%u.%02u\n",
        getChipModelName(model),
        (unsigned)(chip_info.revision / 100), (unsigned)(chip_info.revision % 100));
    LOG("Number of cores=%u\n", chip_info.cores);

    // I2S has different hardware versions depending on the ESP32xx chip
#if (SOC_I2S_HW_VERSION_1)
    LOG("I2S hardware version=1\n");
#elif (SOC_I2S_HW_VERSION_2)
    LOG("I2S hardware version=2\n");
#else
    LOG("I2S hardware version=??\n");
#endif
    LOG("RTOS tasks=%u\n", (unsigned)uxTaskGetNumberOfTasks());
    showSpeed();
}

//--------------------------------------------------
//  Show (log) the memory info
//--------------------------------------------------
void MySystem::showMemoryInfo(void) {
    LOG("Free heap=%" PRIu32 "\n", heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    LOG("Largest free block=%" PRIu32 "\n", heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    LOG("Min free heap=%" PRIu32 "\n", heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
    LOG("Free PSRAM=%" PRIu32 "\n", heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
}

//--------------------------------------------------
//  Show (log) the system date and time
//--------------------------------------------------
void MySystem::showSystemTime(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
        tm tmNow;
        localtime_r(&ts.tv_sec, &tmNow);
        LOG("%02d-%02d-%d, %02d:%02d:%02d, DST=%s\n", tmNow.tm_mday, (tmNow.tm_mon + 1), (tmNow.tm_year + 1900), tmNow.tm_hour, tmNow.tm_min, tmNow.tm_sec, ((tmNow.tm_isdst == 0) ? "Winter" : ((tmNow.tm_isdst > 0) ? "Summer" : "?")));
    } else {
        LOG("ERROR in `%s`, errno=%d\n", __func__, errno);
    }
}

//--------------------------------------------------
//  Set the system time
//--------------------------------------------------
void MySystem::setSystemTime(struct timespec *ts) {
    if (clock_settime(CLOCK_REALTIME, ts) == 0) {
        showSystemTime();
    } else {
        LOG("ERROR in `%s`, errno=%d\n", __func__, errno);
    }
}

//--------------------------------------------------
//  Reset the system time to beginning of epoch
//  (ie 1970-01-01)
//--------------------------------------------------
void MySystem::resetSystemTime(void) {
    struct timespec ts;
    LOG("Reset the system time to beginning of epoch\n");
    ts.tv_sec = 0;
    ts.tv_nsec = 0;
    setSystemTime(&ts);
}

//---------------------------------------
//  Console commands
//---------------------------------------
class SystemConsole : public ConsoleCommand {
  private:
    static void doCrash(void) {
        // In separate function for easy identification
        LOG("Simulating system crash...\n");
        *((volatile uint32_t *)0) = 0; // dereference null pointer to cause crash
    }

    static void doEndlessLoop(void) {
        // Also in separate function, but Watchdog event cannot identify this
        LOG("Entering endless loop (watchdog should reset the system)...\n");
        for (;;) {
        }
    }

  public:
    SystemConsole() : ConsoleCommand("system") {} // constructor to set keyword

    void usage(void) const {
        LOG("---Usage---\n");
        LOG("%s\t\t\tShow info\n", getKeyword());
        LOG("%s mem\t\tMemory usage\n", getKeyword());
        LOG("%s speed\t\tRunning speed\n", getKeyword());
        LOG("%s restart [<ms>]\tRestart the system [after ms]\n", getKeyword());
        LOG("%s crash\t\tSimulate system crash\n", getKeyword());
        LOG("%s loop\t\tEnter endless loop (watchdog should reset the system)\n", getKeyword());
        LOG("\n");
        LOG("%s time <delta>\tAdjust system time by <delta> seconds\n", getKeyword());
        LOG("%s time summer\tSet system time to 1 minute before DST start\n", getKeyword());
        LOG("%s time winter\tSet system time to 1 minute before DST end\n", getKeyword());
    }

    virtual void doCommand(uint8_t argc, char *argv[]) const {
        if (argc == 1) {
            LOG("---System---\n");
            mySystem.showSystemInfo();
        } else {
            // Other commands, start on new line
            LOG("\n");

            if (strcmp(argv[1], "?") == 0) {
                usage();
            } else if (strcmp(argv[1], "mem") == 0) {
                LOG("---Memory---\n");
                mySystem.showMemoryInfo();
            } else if (strcmp(argv[1], "speed") == 0) {
                LOG("---Speed---\n");
                mySystem.showSpeed();
            } else if (strcmp(argv[1], "restart") == 0) {
                unsigned int delayMillis = 0; // default no delay
                if (argc == 3) {
                    sscanf(argv[2], "%u", &delayMillis); // ignore argument when scan fails
                }
                mySystem.restartRequest(delayMillis, /*forgetWifi=*/false);
            } else if (strcmp(argv[1], "crash") == 0) {
                doCrash();
            } else if (strcmp(argv[1], "loop") == 0) {
                doEndlessLoop();
            } else if (strcmp(argv[1], "time") == 0) {
                //-----------------------------
                // Microprocessor system time
                //-----------------------------
                if (argc == 2) {
                    // system time
                    mySystem.showSystemTime();
                } else if (argc >= 3) {
                    int deltaSeconds = 0;
                    if (sscanf(argv[2], "%d", &deltaSeconds) == 1) {
                        // system time <deltaSeconds>
                        struct timespec ts;
                        LOG("\nChange system time with %d seconds\n", deltaSeconds);
                        if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
                            ts.tv_sec += deltaSeconds;
                            mySystem.setSystemTime(&ts);
                        } else {
                            LOG("ERROR clock_gettime(), errno=%d\n", errno);
                        }
                    } else if (strcmp(argv[2], "summer") == 0) {
                        // system time summer
                        tm tmSummer;
                        struct timespec ts;
                        LOG("\nSet system time to 1 minute before DST start\n");
                        tmSummer.tm_mday = 29; // 29-mar-26
                        tmSummer.tm_mon = (3 - 1);
                        tmSummer.tm_year = (2026 - 1900);
                        tmSummer.tm_hour = 1;
                        tmSummer.tm_min = 59;
                        tmSummer.tm_sec = 0;
                        tmSummer.tm_isdst = -1; // DST is clear, no need to specify

                        ts.tv_sec = mktime(&tmSummer);
                        ts.tv_nsec = 0;
                        mySystem.setSystemTime(&ts);
                    } else if (strcmp(argv[2], "winter") == 0) {
                        // system time winter
                        tm tmWinter;
                        struct timespec ts;
                        LOG("\nSet system time to 1 minute before DST end\n");
                        tmWinter.tm_mday = 25; // 25-oct-26
                        tmWinter.tm_mon = (10 - 1);
                        tmWinter.tm_year = (2026 - 1900);
                        tmWinter.tm_hour = 2;
                        tmWinter.tm_min = 59;
                        tmWinter.tm_sec = 0;
                        tmWinter.tm_isdst = 1; // DST is ambiguous, specify Summer time

                        ts.tv_sec = mktime(&tmWinter);
                        ts.tv_nsec = 0;
                        mySystem.setSystemTime(&ts);
                    } else {
                        LOG("ERROR: Invalid time argument, use `%s ?` for usage\n", argv[0]);
                    }

                } else {
                    mySystem.showSystemTime();
                }
            } else {
                LOG("ERROR: Invalid argument, use `%s ?` for usage\n", argv[0]);
            }
        }
    }
};

extern "C" ConsoleCommand *getSystemConsole() {
    static SystemConsole instance; // instantiate as static object
    return &instance;
}
