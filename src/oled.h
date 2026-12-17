#pragma once
/*
***********************************************************************************************************************
    OLED display

    Driver for graphical OLED display

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
-----------------------------------------------------------------------------------------------------------------------
    Using graphical mode, which allows for proportional fonts

    Can start up without display connected, and handle I2C errors gracefully.
    Supports disconnecting the display after startup, and reconnecting it later again.
    Has restart command to (re)establish communication to the display.

    Has timer to switch Off the display automatically.
-----------------------------------------------------------------------------------------------------------------------
    All user relevant configs are hardcoded in this file,
    except for the I2C pins, which are defined in the HAL.
***********************************************************************************************************************
*/
#include <U8g2lib.h>

// Graphical SSD1306 OLED display, 128x64 pixels via I2C
#define BASE_OLEDCLASS U8G2_SSD1306_128X64_NONAME_F_HW_I2C

class Oled : public BASE_OLEDCLASS {
  private:
    static constexpr uint8_t i2cAddress = 0x3c; // I2C address: primary=0x3c, secondary=0x3d

    // Set font
    void _setFont() {
        setContrast(32);               // brightness 0...255
        setFont(u8g2_font_helvB08_tr); // 8 pixel heigh, proportional, sans serive, rather bold, ASCII 32...127, https://github.com/olikraus/u8g2/wiki/fntgrpadobex11#helvb08
    }

    // Font size related constants
    static constexpr u8g2_uint_t charHeightPixels = 8; // should match selected font height
    static constexpr u8g2_uint_t lineSpacingPixels = 2;
    static constexpr u8g2_uint_t charsPerLine = 26; // buffered (unbuffered can be more but will be lost after scrolling or restart of display)
    static constexpr u8g2_uint_t linesPerPage = 6;  // 64/(8+2)

    // Derived constants
    static constexpr size_t bufferSize = linesPerPage * (charsPerLine + 1); // +1 for '\n'
    static constexpr size_t totalLineHeight = charHeightPixels + lineSpacingPixels;

    // Runtime variables
    char cyclicMessageBuffer[bufferSize] = {0};
    int bufferIndex = 0;
    int lineIndex = 0;
    bool isScrolling = false;

    enum OledStatus {
        OLED_INIT,
        OLED_OK,
        OLED_ERROR,
    } oledStatus = OLED_INIT;

    //---------------------------------------------------------
    //  Timer to switch Off the display
    //---------------------------------------------------------
    esp_timer_handle_t _offTimer;
    static void _offNow_cb(void *arg);
    void _setOffTimer(uint32_t delayMillis); // delay [ms] until Oled switches off

    //---------------------------------------------------------
    //  Helpers
    //---------------------------------------------------------
    bool _probeI2cSlave(uint8_t slaveAddress);
    void _logDisplayIsNotReachable(void);

    void _drawBlack(void);
    void _drawMessageBuffer(void);
    void _show(uint32_t offTimeout);

  public:
    //===========================================
    //  Constructor
    //===========================================
    Oled() : BASE_OLEDCLASS(/*rotate=*/U8G2_R0, /*reset=*/U8X8_PIN_NONE) {} // I2C pins defined at Wire.begin()

    //===========================================
    //  OLED display functions
    //===========================================
    esp_err_t start(void);

    void setVisible(bool isVisible, uint32_t offTimeout = (60 * 1000));
    void clearScreen(void);
    void showLine(const char *line, uint32_t offTimeout = (60 * 1000));
    void showWifiInvite(const char *wifiName, uint32_t offTimeout = (5 * 60 * 1000));
    void showTestPattern(uint32_t offTimeout = (60 * 1000));
    void logDiagnostics(void);
};

extern Oled oled;
