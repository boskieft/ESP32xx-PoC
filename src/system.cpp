#include <cstdio>              // for sscanf
#include <ctime>               // for time functions (timespec, tm, clock_gettime, etc.)
#include <cerrno>              // for errno
#include <esp_system.h>        // for esp_restart, esp_reset_reason, etc.
#include <esp_timer.h>         // for esp_timer functions
#include <freertos/FreeRTOS.h> // for uxTaskGetNumberOfTasks
#include <esp_heap_caps.h>     // for heap_caps_* functions
#include "esp_chip_info.h"

#include "hal.h" // for getChipModel and getChipModelName
#include "system.h"
#include "console.h"

#define TAG "SYS_"

MySystem mySystem;

void MySystem::_restartNow(void *arg) {
#if (0 == 1)
    //@@@TODO: implement later
    MySystem *obj = (MySystem *)arg;
    unmountFS(); // always unmount the file system first, just to be sure
    if (obj->_forgetWifiRequest) {
        wifiForgetSSID();
    }
#endif
    console.logPrintf("Restarting now\n");
    esp_restart();
    // Should not get here
    for (;;) {
        taskYIELD();
    }
}

void MySystem::restartRequest(
    uint32_t delayMillis, // delay [ms] until restart
    bool forgetWifi) {    // whether to forget the WiFi (SSID, password) settings just before restarting

    console.logPrintf("Restart after delayMillis=%d\n", delayMillis);
    _forgetWifiRequest = forgetWifi;

    // Start timer to perform the delayed restart
    const esp_timer_create_args_t args = {
        .callback = _restartNow,
        .arg = this, // MySystem context for callback
        .name = "_restartNowTimer"};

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
    console.logPrintf("Reset reason=%d: ", (int)reason);
    switch (reason) {
    case ESP_RST_POWERON:
        console.logPrintf("Power On\n");
        break;
    case ESP_RST_EXT:
        console.logPrintf("External reset\n");
        break;
    case ESP_RST_SW:
        console.logPrintf("Software reset\n");
        break;
    case ESP_RST_PANIC:
        console.logPrintf("Panic or Exception\n");
        break;
    case ESP_RST_INT_WDT:
        console.logPrintf("Interrupt watchdog\n");
        break;
    case ESP_RST_TASK_WDT:
        console.logPrintf("Task watchdog\n");
        break;
    case ESP_RST_WDT:
        console.logPrintf("Other watchdog\n");
        break;
    case ESP_RST_DEEPSLEEP:
        console.logPrintf("Wake-up\n");
        break;
    case ESP_RST_BROWNOUT:
        console.logPrintf("Brownout\n");
        break;
    case ESP_RST_SDIO:
        console.logPrintf("SDIO\n");
        break;
    case ESP_RST_USB:
        console.logPrintf("USB\n");
        break;
    case ESP_RST_JTAG:
        console.logPrintf("JTAG\n");
        break;
    case ESP_RST_EFUSE:
        console.logPrintf("eFuse error\n");
        break;
    case ESP_RST_PWR_GLITCH:
        console.logPrintf("Power glitch\n");
        break;
    case ESP_RST_CPU_LOCKUP:
        console.logPrintf("Double exception\n");
        break;
    default:
        console.logPrintf("Unknown\n");
        break;
    }
}

void MySystem::showSpeed(void) {
    console.logPrintf("Max loop interval=%u ms\n", maxLoopIntervalMillis);
    console.logPrintf("Loops/sec=%u\n", loopsPerSecond);
}

//--------------------------------------------------
//  Show (log) the system info
//--------------------------------------------------
void MySystem::showSystemInfo(void) {
    showResetReason();
    console.logPrintf("ESP-IDF version=`%s`\n", esp_get_idf_version());
#ifdef ESP_ARDUINO_VERSION_STR
    //@@@TODO: remove once fully native ESP-IDF
    console.logPrintf("Arduino version=`%s`\n", ESP_ARDUINO_VERSION_STR);
#else
    console.logPrintf("Arduino version=?");
#endif
    console.logPrintf("App build timestamp=`%s`\n", __DATE__ ", " __TIME__);

    // ESP32xx chip info
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    esp_chip_model_t model = getChipModel(chip_info);
    console.logPrintf("Chip model=`%s` v%u.%02u\n",
                      getChipModelName(model),
                      (unsigned)(chip_info.revision / 100), (unsigned)(chip_info.revision % 100));
    console.logPrintf("Number of cores=%u\n", chip_info.cores);

    // I2S has different hardware versions depending on the ESP32xx chip
#if (SOC_I2S_HW_VERSION_1)
    console.logPrintf("I2S hardware version=1\n");
#elif (SOC_I2S_HW_VERSION_2)
    console.logPrintf("I2S hardware version=2\n");
#else
    console.logPrintf("I2S hardware version=??\n");
#endif
    console.logPrintf("RTOS tasks=%u\n", (unsigned)uxTaskGetNumberOfTasks());
    showSpeed();
}

//--------------------------------------------------
//  Show (log) the memory info
//--------------------------------------------------
void MySystem::showMemoryInfo(void) {
    console.logPrintf("Free heap=%" PRIu32 "\n", heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    console.logPrintf("Largest free block=%" PRIu32 "\n", heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    console.logPrintf("Min free heap=%" PRIu32 "\n", heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
    console.logPrintf("Free PSRAM=%" PRIu32 "\n", heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
}

//--------------------------------------------------
//  Show (log) the system date and time
//--------------------------------------------------
void MySystem::showSystemTime(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
        tm tmNow;
        localtime_r(&ts.tv_sec, &tmNow);
        console.logPrintf("%02d-%02d-%d, %02d:%02d:%02d, DST=%s\n", tmNow.tm_mday, (tmNow.tm_mon + 1), (tmNow.tm_year + 1900), tmNow.tm_hour, tmNow.tm_min, tmNow.tm_sec, ((tmNow.tm_isdst == 0) ? "Winter" : ((tmNow.tm_isdst > 0) ? "Summer" : "?")));
    } else {
        console.logPrintf("ERROR in `%s`, errno=%d\n", __func__, errno);
    }
}

//--------------------------------------------------
//  Set the system time
//--------------------------------------------------
void MySystem::setSystemTime(struct timespec *ts) {
    if (clock_settime(CLOCK_REALTIME, ts) == 0) {
        showSystemTime();
    } else {
        console.logPrintf("ERROR in `%s`, errno=%d\n", __func__, errno);
    }
}

//--------------------------------------------------
//  Reset the system time to beginning of epoch
//  (ie 1970-01-01)
//--------------------------------------------------
void MySystem::resetSystemTime(void) {
    struct timespec ts;
    console.logPrintf("Reset the system time to beginning of epoch\n");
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
        console.logPrintf("Simulating system crash...\n");
        *((volatile uint32_t *)0) = 0; // dereference null pointer to cause crash
    }

    static void doEndlessLoop(void) {
        // Also in separate function, but Watchdog event cannot identify this
        console.logPrintf("Entering endless loop (watchdog should reset the system)...\n");
        for (;;) {
        }
    }

  public:
    SystemConsole() : ConsoleCommand("system") {} // constructor to set keyword

    void usage(void) const {
        console.logPrintf("---Usage---\n");
        console.logPrintf("%s\t\t\tShow info\n", getKeyword());
        console.logPrintf("%s mem\t\tMemory usage\n", getKeyword());
        console.logPrintf("%s speed\t\tRunning speed\n", getKeyword());
        console.logPrintf("%s restart [<ms>]\tRestart the system [after ms]\n", getKeyword());
        console.logPrintf("%s crash\t\tSimulate system crash\n", getKeyword());
        console.logPrintf("%s loop\t\tEnter endless loop (watchdog should reset the system)\n", getKeyword());
        console.logPrintf("\n");
        console.logPrintf("%s time <delta>\t\tAdjust system time by <delta> seconds\n", getKeyword());
        console.logPrintf("%s time summer\t\tSet system time to 1 minute before DST start\n", getKeyword());
        console.logPrintf("%s time winter\t\tSet system time to 1 minute before DST end\n", getKeyword());
    }

    virtual void doCommand(uint8_t argc, char *argv[]) const {
        if (argc == 1) {
            console.logPrintf("---System---\n");
            mySystem.showSystemInfo();
        } else {
            // Other commands, start on new line
            console.logPrintf("\n");

            if (strcmp(argv[1], "?") == 0) {
                usage();
            } else if (strcmp(argv[1], "mem") == 0) {
                console.logPrintf("---Memory---\n");
                mySystem.showMemoryInfo();
            } else if (strcmp(argv[1], "speed") == 0) {
                console.logPrintf("---Speed---\n");
                mySystem.showSpeed();
            } else if (strcmp(argv[1], "restart") == 0) {
                int delayMillis = 0; // default no delay
                if (argc == 3) {
                    delayMillis = atoi(argv[2]); //@@@TODO: use sscanf, like for deltaSeconds below?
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
                        console.logPrintf("\nChange system time with %d seconds\n", deltaSeconds);
                        if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
                            ts.tv_sec += deltaSeconds;
                            mySystem.setSystemTime(&ts);
                        } else {
                            console.logPrintf("ERROR clock_gettime(), errno=%d\n", errno);
                        }
                    } else if (strcmp(argv[2], "summer") == 0) {
                        // system time summer
                        tm tmSummer;
                        struct timespec ts;
                        console.logPrintf("\nSet system time to 1 minute before DST start\n");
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
                        console.logPrintf("\nSet system time to 1 minute before DST end\n");
                        tmWinter.tm_mday = 25; // 26-oct-25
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
                        console.logPrintf("ERROR: Invalid time argument, use `%s ?` for usage\n", argv[0]);
                    }

                } else {
                    mySystem.showSystemTime();
                }
            } else {
                console.logPrintf("ERROR: Invalid argument, use `%s ?` for usage\n", argv[0]);
            }
        }
    }
};

extern "C" ConsoleCommand *getSystemConsole() {
    static SystemConsole instance; // instantiate as static object
    return &instance;
}
