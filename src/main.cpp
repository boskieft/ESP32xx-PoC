#include <Arduino.h>
#include "hal.h"
#include "oled.h"
#include "mynetwork.h"
#include "console.h"         // for init() of consoleDriver
#include "console_handler.h" // for loop() console commands
#include "httpserver.h"
#include "system.h" // for loop() statistics
#include "dotmatrix.h"
#include "neopixel_ring.h"

#define ENABLE_DOTMATRIX 1 //@@@TODO: remove, only to test Neopixel ring #2

static const char *TAG = "MAIN";

void setup() {
    console.start(ESP_LOG_DEBUG); // start the console with default log level

    hal.begin(/*isRoundDisplay=*/false); // initialize the GPIO pins, based on the used ESP32xx model
    hal.setStatusLed(true);              // LED=On: setup() is running

    startOledLog(); // initialize the OLED display, if present

    hal.setNeoPixelEnable(true); // enable the data outputs for Neopixel ring and dotmatrix display

    // Instantiate the dotmatrix display only AFTER starting the HAL (to have the gpio pin numbers set)
    // Keep it in (heap) memory and set a global pointer to it
#if (ENABLE_DOTMATRIX)
    dmx.start();
#endif

    startWifi();
    startHttpServer();
    startNeopixelRing(); // initialize the Neopixel ring, if present
    enableLoopWDT();     // enable the Watchdog for this task

    ESP_LOGI(TAG, "Setup complete");
    console.logPrintf("Starting console (`?` for menu)\n");

    hal.setStatusLed(false); // LED=Off: setup() is complete
}

void loop() {
    static int loopCounter = 0;
    static time_t previousTime = 0;
    static unsigned long previousMillis = 0;

    const unsigned long currentMillis = millis();
    time_t timeNow;

    //--------------------------------------------------
    // Determine maximum time between loop calls
    //--------------------------------------------------
    if (previousMillis != 0) {
        unsigned int deltaMillis = currentMillis - previousMillis;
        if (deltaMillis > maxLoopIntervalMillis) {
            maxLoopIntervalMillis = deltaMillis;
        }
    }
    previousMillis = currentMillis;

    //--------------------------------------------------
    // Handle console input
    //--------------------------------------------------
    consoleInputHandler(currentMillis);

    //--------------------------------------------------
    // Every new microprocessor second
    //--------------------------------------------------
    time(&timeNow);
    if (timeNow != previousTime) {
        hal.toggleStatusLed(); // LED=Blinking: loop() is running

        if (previousTime) {
            loopsPerSecond = loopCounter; // execution speed, in loops per second
        }
        previousTime = timeNow;
        loopCounter = 0;
    }

    loopCounter++;
}