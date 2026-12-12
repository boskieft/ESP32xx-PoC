/*
***********************************************************************************************************************
    Dotmatrix

    Driver for display of 8x8 dotmatrix modules

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include "hal.h"
#include "logger.h"
#include "console.h"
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
    // displayClear();
    showMessage("");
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
        if ((scrollDone) && (!timeMode)) {
            // Just stopped showing time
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
            ESP_LOGD(TAG, "time=`%s`", msg);
            displayClear();
            displayText(msg, PA_CENTER, 50, 0, PA_SCROLL_UP, PA_NO_EFFECT);
            displayReset();
            dotmatrixState = 0;
        }
        break;

    case 2: // Showing graphics or text (not time)
        if (timeMode) {
            // Show the time again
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

//=======================================================================================
//  Animate Dotmatrix with test pattern
//
//  Show snake pattern on each display unit, to check the health of its (8x8) LEDs
//=======================================================================================
static void dotmatrixPattern(unsigned long currentMillis) {
    static unsigned long timeoutMillis = 0;
    static uint8_t patternState = 0;
    static uint8_t currentUnit = 0;                             // leftmost display unit is 3, rightmost unit is 0
    static int8_t r, c;                                         // current row, column on single display, upper right is (0,0) lower left is (7,7)
    static uint8_t on_offset_c, off_offset_c;                   // offset towards column in the unit of the whole display
    static int8_t min_r, max_r, min_c, max_c, delta_r, delta_c; // all in single display, excluding offset for display unit

    if ((long)(currentMillis - timeoutMillis) < 0) {
        return;
    }

    switch (patternState) {
    case 0:
        //------------------------------------------------
        //  Init
        //------------------------------------------------
        on_offset_c = (dmx.NR_DOTMATRIX_UNITS - 1) * dmx.NR_COLUMNS_PER_UNIT; // as if previous unit drawn was the last unit
        currentUnit = 0;
        patternState = 1;
        break;

    case 1:
        //------------------------------------------------
        //  New display unit
        //------------------------------------------------
        max_r = dmx.NR_ROWS_PER_UNIT - 1;
        min_r = 0;
        r = 0;
        delta_r = 1; // start with incrementing rows (i.e. moving down)

        max_c = dmx.NR_COLUMNS_PER_UNIT - 1;
        min_c = 1;
        c = 0;
        delta_c = -1; // once done with this row, column direction will be inverted, be prepared for that

        off_offset_c = on_offset_c;
        on_offset_c = currentUnit * dmx.NR_COLUMNS_PER_UNIT;

        // Draw new pixel in current unit, erase it in previous unit
        dmx.setPoint(r, c + on_offset_c, true);
        dmx.setPoint(r, c + off_offset_c, false);

        patternState = 2;
        timeoutMillis = currentMillis + 100;
        break;

    case 2:
        //------------------------------------------------
        //  Draw snake Row in current display unit
        //------------------------------------------------
        {
            int8_t new_r = r + delta_r;
            if (new_r > max_r) {
                // New Row index is too high, change column instead
                if (max_r > min_r) {
                    max_r--;
                } else {
                    // Cannot move Row anymore NEXT time
                    delta_r = 0;
                }
                delta_c = 0 - delta_c; // invert previous column direction
                patternState = 3;
            } else if (new_r < min_r) {
                // New Row index is too low, change column instead
                if (min_r < max_r) {
                    min_r++;
                } else {
                    // Cannot move Row anymore NEXT time
                    delta_r = 0;
                }
                delta_c = 0 - delta_c; // invert previous column direction
                patternState = 3;
            } else {
                // New row still in range, draw pixel
                r = new_r;
                dmx.setPoint(r, c + on_offset_c, true);
                dmx.setPoint(r, c + off_offset_c, false);
            }

            if ((delta_r == 0) && (delta_c == 0)) {
                // All done for this display unit
                patternState = 4;
            }
            timeoutMillis = currentMillis + 10;
            break;
        }

    case 3:
        //------------------------------------------------
        //  Draw snake Column in current display unit
        //------------------------------------------------
        {
            int8_t new_c = c + delta_c;
            if (new_c > max_c) {
                // New column index is too high, change row instead
                if (max_c > min_c) {
                    max_c--;
                } else {
                    // Cannot move column anymore NEXT time
                    delta_c = 0;
                }
                delta_r = 0 - delta_r; // invert previous row direction
                patternState = 2;
            } else if (new_c < min_c) {
                // New column index is too low, change row instead
                if (min_c < max_c) {
                    min_c++;
                } else {
                    // Cannot move column anymore NEXT time
                    delta_c = 0;
                }
                delta_r = 0 - delta_r; // invert previous row direction
                patternState = 2;
            } else {
                // New column still in range, draw pixel
                c = new_c;
                dmx.setPoint(r, c + on_offset_c, true);
                dmx.setPoint(r, c + off_offset_c, false);
            }

            if ((delta_c == 0) && (delta_r == 0)) {
                // All done for this display unit
                patternState = 4;
            }
            timeoutMillis = currentMillis + 10;
            break;
        }

    case 4:
        //------------------------------------------------
        //  This display unit has been drawn,
        //  allow time to check health of its (8x8) LEDs
        //------------------------------------------------
        timeoutMillis = currentMillis + 3000;
        patternState = 5;
        break;

    case 5:
        //------------------------------------------------
        //  Select next display unit
        //------------------------------------------------
        currentUnit++;
        if (currentUnit > (dmx.NR_DOTMATRIX_UNITS - 1)) {
            currentUnit = 0;
        }
        patternState = 1;
        break;

    default:
        //------------------------------------------------
        //  Should not come here
        //------------------------------------------------
        ESP_LOGE(TAG, "ERROR: Invalid patternState=%u", patternState);
        patternState = 0;
        break;
    }
    return;
}

//=======================================================================================
//  Dotmatrix loop, call frequently for animations
//=======================================================================================
static bool isPatternActive = false;

void loopDotmatrix(unsigned long currentMillis, time_t clockTime, bool newMinute) {
    if (dmx.getTimeMode()) {
        dmx.loop(clockTime, newMinute);
    } else {
        if (isPatternActive) {
            dotmatrixPattern(currentMillis);
        }
    }
}

//=======================================================================================
//  Log info
//=======================================================================================
void DotMatrix::logInfo(void) {
    LOG("units=%u, per unit pixels=%ux%u\n", NR_DOTMATRIX_UNITS, NR_ROWS_PER_UNIT, NR_COLUMNS_PER_UNIT);
    LOG("timeMode=%s\n", timeMode ? "Active" : "Inactive");
    LOG("Pattern=%s\n", isPatternActive ? "Active" : "Inactive");
}

//=======================================================================================
//  Console commands
//=======================================================================================
class DotmatrixConsole : public ConsoleCommand {
  private:
  public:
    DotmatrixConsole() : ConsoleCommand("dotmatrix") {} // constructor to set keyword

    void usage(void) const {
        LOG("---Usage---\n");
        LOG("%s\t\tShow info\n", getKeyword());
        LOG("%s clear\t\tClear display\n", getKeyword());
        LOG("%s echo <text>\tEcho given text (single word) to display\n", getKeyword());
        LOG("%s pattern <on|off>\tSwitch On|Off the test pattern\n", getKeyword());
        LOG("%s time <on|off>\t\tSwitch On|Off the time mode\n", getKeyword());
        LOG("%s <row> <col> <on|off>\tSet On|Off an individual point: row[0,%u], col[0,%u]\n", getKeyword(), dmx.NR_ROWS_PER_UNIT - 1, (dmx.NR_COLUMNS_PER_UNIT * dmx.NR_DOTMATRIX_UNITS) - 1);
    }

    virtual void doCommand(uint8_t argc, char *argv[]) const {
        if (argc == 1) {
            LOG("---Dotmatrix---\n");
            dmx.logInfo();
            return;
        }
        // Other commands, start on new line
        LOG("\n");

        if (strcmp(argv[1], "?") == 0) {
            usage();
            return;
        }

        if (strcmp(argv[1], "clear") == 0) {
            // clear (also clears text)
            dmx.clearGraphics();
            return;
        }

        if ((argc == 3) && (strcmp(argv[1], "echo") == 0)) {
            // echo <text>, single word (no spaces allowed)
            dmx.showMessage(argv[2]);
            return;
        }

        if ((argc == 3) && (strcmp(argv[1], "time") == 0)) {
            // time <on|off>
            strlwr(argv[2]);
            if ((strcmp(argv[2], "on") == 0) || (argv[2][0] == '1')) {
                dmx.setTimeMode(true);
                isPatternActive = false; // pattern cannot be active now
            } else {
                dmx.setTimeMode(false);
            }
            return;
        }

        if ((argc == 3) && (strcmp(argv[1], "pattern") == 0)) {
            // pattern <on|off>
            strlwr(argv[2]);
            if ((strcmp(argv[2], "on") == 0) || (argv[2][0] == '1')) {
                isPatternActive = true;
                dmx.setTimeMode(false); // time mode cannot be active now
            } else {
                isPatternActive = false;
            }
            return;
        }

        int row, column;
        if ((argc == 4) && (sscanf(argv[1], "%d", &row) == 1) && (sscanf(argv[2], "%d", &column) == 1)) {
            // <row> <column> <on|off>
            // Check ranges, because input error is easily made
            // (not using unsigned with sscanf("%u"), because it interprets negative numbers as large unsigned values, and error message would be strange)
            if ((unsigned)row >= dmx.NR_ROWS_PER_UNIT) {
                LOG("ERROR: Invalid row: %d\n", row);
                return;
            }
            if ((unsigned)column >= dmx.NR_COLUMNS_PER_UNIT * dmx.NR_DOTMATRIX_UNITS) {
                LOG("ERROR: Invalid column: %d\n", column);
                return;
            }
            strlwr(argv[3]);
            if ((strcmp(argv[3], "on") == 0) || (argv[3][0] == '1')) {
                dmx.setPoint(row, column, true);
                return;
            }
            dmx.setPoint(row, column, false);
            return;
        }

        usage();
    }
};

extern "C" ConsoleCommand *
getDotmatrixConsole() {
    static DotmatrixConsole instance; // instantiate as static object
    return &instance;
}
