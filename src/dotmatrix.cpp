/*
***********************************************************************************************************************
    Dotmatrix

    Driver for display of 8x8 dotmatrix modules

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include "hal.h"
#include "dotmatrix.h"
#define TAG "DOTM"

//---------------------------------------
//  Globals
//---------------------------------------
DotMatrix dmx = DotMatrix(hal.spi_MOSI_gpio, hal.spi_SCK_gpio, hal.spi_CS_gpio);

//---------------------------------------
//  Call once during setup
//---------------------------------------
bool DotMatrix::start(void) {
    ESP_LOGI(TAG, "Starting dotmatrix display");
    begin(); // init MD_Parola

    setIntensity(1);                 // initial dotmatrix intensity [0,15]
    myGraphics = getGraphicObject(); // for animations on the dotmatrix

    // Redefine some font characters for better UX
    int i = 0;
    while (myFontChars[i] != 0x00) {
        addChar(myFontChars[i], &myFontChars[i + 1]);
        i += 2 + myFontChars[i + 1];
    }
    return (true);
}

//--------------------------------------------------
// Show a steady message on dotmatrix display
//--------------------------------------------------
void DotMatrix::showMessage(const char *msg) {
    displayClear();
    displayText(msg, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    displayReset();
    displayAnimate(); // steady text needs to be animated too
}

//--------------------------------------------------
//  Call frequently to animate the display
//--------------------------------------------------
void DotMatrix::loop(time_t clockTime, bool newMinute) {
    static char msg[20]; // must be static, because dotmatrix library does not make a copy
    static int dotmatrixState = 0;

    bool scrollDone = displayAnimate();

    switch (dotmatrixState) {
    case 0: // Showing current time
        if ((scrollDone) && (graphicsMode)) {
            // Dotmatrix graphics just started, do not show time anymore
            myGraphics->clear();
            dotmatrixState = 2;
        } else {
            if (newMinute) {
                // Scroll out old text (whatever it was)
                setSpeed(50);
                setTextEffect(PA_PRINT, PA_SCROLL_UP);
                displayReset();
                dotmatrixState = 1;
            }
        }
        break;

    case 1: // Scrolling out old time
        if (scrollDone) {
            // Scroll in new time
            tm *tmClock = localtime(&clockTime);
            sprintf(msg, "%02d:%02d", tmClock->tm_hour, tmClock->tm_min);
            ESP_LOGI(TAG, "time=`%s`", msg);
            displayClear();
            displayText(msg, PA_CENTER, 50, 0, PA_SCROLL_UP, PA_NO_EFFECT);
            displayReset();
            dotmatrixState = 0;
        }
        break;

    case 2: // Showing graphics
        if (!graphicsMode) {
            // End of dotmatrix graphics, show time again
            myGraphics->clear();
            dotmatrixState = 0;
        }
        break;

    default:
        ESP_LOGE(TAG, "ERROR: Invalid dotmatrixState=%d", dotmatrixState);
        dotmatrixState = 0;
        break;
    }
}
