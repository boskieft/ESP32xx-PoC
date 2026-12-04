#include <Arduino.h>

#include "console.h"

#define TAG "SYS_"

unsigned int maxLoopIntervalMillis = 0;
unsigned int loopsPerSecond = 0;

//--------------------------------------------------
//  Show the reason why the system was restarted
//--------------------------------------------------
void logResetReason(void) {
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

//--------------------------------------------------
//  Show (log) the system info
//--------------------------------------------------
void showSystemInfo(void) {
    console.logPrintf("---System---\n");
    logResetReason();
    console.logPrintf("ESP-IDF version=`%s`\n", ESP.getSdkVersion());
    console.logPrintf("Arduino version=`%s`\n", ESP.getCoreVersion());
    console.logPrintf("App build timestamp=`%s`\n", __DATE__ ", " __TIME__);
    console.logPrintf("Chip model=`%s`\n", ESP.getChipModel());
    console.logPrintf("Chip revision=%u\n", (unsigned)ESP.getChipRevision());
#if (SOC_I2S_HW_VERSION_1)
    console.logPrintf("I2S hardware version=1\n");
#elif (SOC_I2S_HW_VERSION_2)
    console.logPrintf("I2S hardware version=2\n");
#else
    console.logPrintf("I2S hardware version=??\n");
#endif
    console.logPrintf("Number of cores=%u\n", (unsigned)ESP.getChipCores());
    console.logPrintf("RTOS tasks=%u\n", (unsigned)uxTaskGetNumberOfTasks());
    console.logPrintf("Max loop interval=%u ms\n", maxLoopIntervalMillis);
    console.logPrintf("Loops/sec=%u\n", loopsPerSecond);
}

//--------------------------------------------------
//  Show (log) the memory info
//--------------------------------------------------
void showMemoryInfo(void) {
    console.logPrintf("---Memory---\n");
    console.logPrintf("Free heap=%" PRIu32 "\n", ESP.getFreeHeap());
    console.logPrintf("Largest free block=%" PRIu32 "\n", ESP.getMaxAllocHeap());
    console.logPrintf("Min free heap=%" PRIu32 "\n", ESP.getMinFreeHeap());
    console.logPrintf("Free PSRAM=%" PRIu32 "\n", ESP.getFreePsram());
}
