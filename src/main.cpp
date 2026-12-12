/*
***********************************************************************************************************************
    Main

    Program entry point for the ESP32xx Proof-of-Concept (PoC)

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include "hal.h"
#include "console_driver.h" // for init() of consoleDriver (also used by logger)
#include "console.h"        // for loop() console commands
#include "logger.h"
#include "system.h" // for loop() statistics
#include "oled.h"
#include "dotmatrix.h"
#include "neopixel_ring.h"
#include "mynetwork.h"
#include "httpserver.h"

#define ENABLE_DOTMATRIX 1 //@@@TODO: remove, only to test Neopixel ring #2

static const char *TAG = "MAIN";

void setup() {
    consoleDriver.init();            // start the console driver
    vTaskDelay(pdMS_TO_TICKS(5000)); // wait for monitor to open, and allow time to overwrite (reflash) a program that crashes immediately
    logger.start(ESP_LOG_DEBUG);     // start the console with default log level

    mySystem.showResetReason();
    mySystem.showMemoryInfo();

    hal.init(/*isRoundDisplay=*/false); // initialize the GPIO pins, based on the used ESP32xx model
    hal.setStatusLed(true);             // LED=On: setup() is running

    startOledLog(); // initialize the OLED display, if present

    hal.setNeopixelEnable(true); // enable the data outputs for Neopixel ring and dotmatrix display

    dmx.start();

    startWifi();
    startHttpServer();

    startNeopixelRing(); // initialize the Neopixel ring, if present
    enableLoopWDT();     // enable the Watchdog for this task

    hal.setStatusLed(false); // LED=Off: setup() is complete

    ESP_LOGI(TAG, "Setup complete");
    logger.setLevel("*", ESP_LOG_INFO);

    LOG("Starting console (`?` for menu)\n\n");
}

void loop() {
    static int loopCounter = 0;
    static time_t previousTime = 0;

    const unsigned long currentMillis = millis();
    mySystem.determineMaxLoopInterval(currentMillis);

    //--------------------------------------------------
    // Every new microprocessor second
    //--------------------------------------------------
    time_t timeNow;
    bool newMinute = false;

    time(&timeNow);
    if (timeNow != previousTime) {
        hal.toggleStatusLed(); // LED=Blinking: loop() is running

        if (previousTime) {
            mySystem.loopsPerSecond = loopCounter; // execution speed, in loops per second
        }
        previousTime = timeNow;
        loopCounter = 0;

        if (timeNow % 10 == 0) { // every 10 seconds, for easy testing
            newMinute = true;
        }
    }

    loopCounter++;

    // Console input
    loopConsoleHandler(currentMillis);

    // Animations
    loopNeopixelRing(currentMillis);
    loopDotmatrix(currentMillis, timeNow, newMinute);
}
