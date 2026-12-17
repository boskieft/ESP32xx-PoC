#pragma once
/*
***********************************************************************************************************************
    System

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <esp_timer.h> // for esp_timer functions

//--------------------------------------------------
//  System info and operations
//--------------------------------------------------
class MySystem {
  private:
    bool _forgetWifiRequest = false; // flag: forget WiFi (SSID, password) when doing system restart
    esp_timer_handle_t _restartTimer;

    static void _restartNow_cb(void *arg); // method must be static, to be called by timer

  public:
    unsigned int loopsPerSecond = 0;        // actual speed of the main loop()
    unsigned int maxLoopIntervalMillis = 0; // maximum time [ms] between 2 loop() calls
    unsigned long uptimeSeconds = 0;        // max 24h
    unsigned int uptimeDays = 0;            // 0...

    void increaseUptime(uint8_t deltaSeconds);
    void determineMaxLoopInterval(unsigned long currentMillis);

    void restartRequest(uint32_t delayMillis, bool forgetWifi);

    void showResetReason(void);
    void showSpeed(void);
    void showSystemInfo(void);
    void showMemoryInfo(void);

    void showSystemTime(void);
    void setSystemTime(struct timespec *ts);
    void resetSystemTime(void);
};

extern MySystem mySystem;
