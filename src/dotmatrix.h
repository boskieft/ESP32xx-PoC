#pragma once
/*
***********************************************************************************************************************
    Dotmatrix

    Driver for display of 8x8 dotmatrix modules

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <MD_MAX72xx.h> // https://github.com/MajicDesigns/MD_MAX72XX
#include <MD_Parola.h>  // https://github.com/MajicDesigns/MD_Parola
#define DOTMATRIX_H     // indicate compiler that the Dotmatrix display is available

//---------------------------------------
//  Dotmatrix class
//---------------------------------------
class DotMatrix : public MD_Parola {
  private:
    MD_MAX72XX *myGraphics; // For animations on the dotmatrix
    bool timeMode = true;   // To switch between text and graphics mode

    // More elegant font, decimals are 4 pixel wide
    static constexpr auto myFontChars = std::to_array<uint8_t> //
        ({':', 1, 36,
          '.', 1, 64,
          '0', 4, 62, 65, 65, 62,
          '1', 2, 2, 127,
          '2', 4, 98, 81, 73, 70,
          '3', 4, 65, 77, 75, 49,
          '4', 4, 24, 20, 18, 127,
          '5', 4, 79, 73, 73, 49,
          '6', 4, 60, 74, 73, 49,
          '7', 4, 1, 121, 5, 3,
          '8', 4, 54, 73, 73, 54,
          '9', 4, 70, 73, 41, 30,
          '@', 7, 101, 101, 9, 18, 100, 8, 112, // use @ to show WiFi symbol
          0x00});

  public:
    // 4 dotmatrix units of 8x8 pixels each
    static constexpr uint8_t NR_DOTMATRIX_UNITS = 4;  // number of dotmatrix units (square 8x8 pixel modules) in the display
    static constexpr uint8_t NR_ROWS_PER_UNIT = 8;    // vertical
    static constexpr uint8_t NR_COLUMNS_PER_UNIT = 8; // horizontal

    DotMatrix(uint8_t CS_gpio) // constructor (will use the default MOSI and SCK pins for this ESP32xx device)
        : MD_Parola(MD_MAX72XX::FC16_HW, CS_gpio, NR_DOTMATRIX_UNITS) {}

    DotMatrix(uint8_t MOSI_gpio, uint8_t SCK_gpio, uint8_t CS_gpio) // constructor (all SPI pins explicitly)
        : MD_Parola(MD_MAX72XX::FC16_HW, MOSI_gpio, SCK_gpio, CS_gpio, NR_DOTMATRIX_UNITS) {}

    bool start(void);                          // in cpp, call once during setup
    void loop(time_t timeNow, bool newMinute); // in cpp,call frequently
    void showMessage(const char *msg);         // show steady message
    void logInfo(void);                        // log info on the dotmatrix display

    inline void setIntensity(uint8_t intensity) { // [0,15], just a 1:1 wrapper to advertise this function

        MD_Parola::setIntensity(intensity);
    }

    inline void setMirror(bool doMirror) {
        setZoneEffect(0, doMirror, PA_FLIP_LR);
    }

    //--------------------------------------------------
    //  Pass thru some standard graphics functions
    //--------------------------------------------------
    inline void setTimeMode(bool doTime) {
        timeMode = doTime;
    }

    inline bool getTimeMode(void) {
        return (timeMode);
    }

    inline void clearGraphics(void) {
        myGraphics->clear();
    }

    inline bool setPoint(uint8_t row, uint16_t column, bool state) {
        return (myGraphics->setPoint(row, column, state));
    }
};

extern DotMatrix dmx;

//---------------------------------------
//  Function prototypes
//---------------------------------------
void loopDotmatrix(unsigned long currentMillis, time_t clockTime, bool newMinute);
