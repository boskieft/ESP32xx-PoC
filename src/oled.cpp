/*
***********************************************************************************************************************
    OLED display

    Driver for graphical OLED display

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <Wire.h>

#include "hal.h"
#include "logger.h"
#include "console.h"
#include "oled.h"

#define TAG "OLED"

//-----------------------------------------------
//  Globals
//-----------------------------------------------
Oled oled;

//-----------------------------------------------
//  Helper: check if display is reachable on I2C
//-----------------------------------------------
bool Oled::_probeI2cSlave(uint8_t slaveAddress) {
    Wire.beginTransmission(slaveAddress);
    return (Wire.endTransmission() == 0); // true if slave acknowledged, false otherwise
}

//-----------------------------------------------
//  Helper: Log display is not reachable
//-----------------------------------------------
void Oled::_logDisplayIsNotReachable(void) {
    ESP_LOGW(TAG, "WARNING: OLED display not reachable at I2C address=0x%x (display not mounted?)", i2cAddress);
    ESP_LOGW(TAG, "No further attempts will be made until the OLED Display is restarted");
}

//-----------------------------------------------
//  Helper: Draw the display black,
//  erase message buffer
//-----------------------------------------------
void Oled::_drawBlack(void) {
    memset(cyclicMessageBuffer, 0, bufferSize);
    bufferIndex = 0;
    lineIndex = 0;
    isScrolling = false;
    clearBuffer(); // buffer of Driver
}

//-----------------------------------------------
//  Helper: Draw message buffer
//  (previously drawn lines)
//-----------------------------------------------
void Oled::_drawMessageBuffer(void) {
    int j;
    if (isScrolling) {
        j = bufferIndex;
    } else {
        j = 0;
    }

    for (int i = 0; i < linesPerPage; i++) {
        drawStr(0, (charHeightPixels + (i * totalLineHeight)), &cyclicMessageBuffer[j]);
        j += (charsPerLine + 1);
        if (j >= bufferSize) {
            j = 0;
        }
    }
}

//-----------------------------------------------
//  Helper: Show buffer on display
//-----------------------------------------------
void Oled::_show(uint32_t offTimeout) {
    if (oledStatus != OLED_OK) {
        ESP_LOGD(TAG, "OLED not OK, cannot show buffer");
        return;
    }
    if (!_probeI2cSlave(i2cAddress)) {
        _logDisplayIsNotReachable();
        oledStatus = OLED_ERROR;
        return;
    }
    sendBuffer();
    setVisible(true, offTimeout); // switch On the display with auto switch Off timeout
}

//-----------------------------------------------
//  Helper: Switch off the display
//-----------------------------------------------
void Oled::_offNow_cb(void *arg) {
    Oled *obj = (Oled *)arg;
    obj->setVisible(false);
}

void Oled::_setOffTimer(
    uint32_t delayMillis) { // delay [ms] until display switches off, 0=never

    if (delayMillis == 0) {
        if (_offTimer) {
            esp_timer_stop(_offTimer); // make sure timer is stopped
        } // else: no timer yet
        return; // do not (re)start timer
    }

    if (_offTimer) {
        // Use existing timer, make sure it is stopped
        esp_timer_stop(_offTimer);
    } else {
        // Create the timer once
        const esp_timer_create_args_t args = {
            .callback = _offNow_cb,
            .arg = this, // Oled context for callback
            .name = "oledOffTimer"};

        if (esp_timer_create(&args, &_offTimer) != ESP_OK) {
            ESP_LOGE(TAG, "ERROR: Failed to create Off timer");
            return;
        }
    }

    if (esp_timer_start_once(_offTimer, delayMillis * 1000) != ESP_OK) {
        ESP_LOGE(TAG, "ERROR: Failed to start new Off timer");
        return;
    }
}

//===============================================
//  Start the OLED display
//===============================================
esp_err_t Oled::start(void) {
    ESP_LOGI(TAG, "Starting OLED display on %s I2C address=0x%x", (i2cAddress == 0x3c ? "Primary" : "Secondary"), i2cAddress);

    //---------------------------------
    //  Start I2C bus (Arduino Wire)
    //---------------------------------
    ESP_LOGI(TAG, "Starting I2C bus: SDA pin=%d, SCL pin=%d", hal.i2c_SDA_gpio, hal.i2c_SCL_gpio);
    if ((hal.i2c_SDA_gpio == GPIO_NUM_NC) || (hal.i2c_SCL_gpio == GPIO_NUM_NC)) {
        ESP_LOGE(TAG, "ERROR: SDA/SCL pins not defined");
        return ESP_ERR_INVALID_ARG;
    }

    if (!Wire.begin(hal.i2c_SDA_gpio, hal.i2c_SCL_gpio)) {
        ESP_LOGE(TAG, "ERROR: Cannot start Wire");
        return ESP_FAIL;
    }

    // Check if display is actually reachable (connected to I2C bus and correct I2C address)
    if (!_probeI2cSlave(i2cAddress)) {
        ESP_LOGE(TAG, "ERROR: Cannot reach display on I2C bus");
        _logDisplayIsNotReachable();
        return ESP_ERR_NOT_FOUND;
    }

    setI2CAddress(i2cAddress << 1); // shift 1 bit left, because bit0 is for R/W indication (0=Write)
    if (!begin()) {
        ESP_LOGE(TAG, "ERROR: Cannot start display driver");
        return ESP_ERR_INVALID_STATE;
    }

    _setFont();
    oledStatus = OLED_OK;
    ESP_LOGI(TAG, "OLED display started");

    // Only relevant for restart: show previously buffered messages
    clearBuffer();        // clear the driver buffer
    _drawMessageBuffer(); // draw previously buffered messages (useful after restarting the display)
    sendBuffer();         // send to driver
    setVisible(true);     // ensure visibility, and auto turn off
    return ESP_OK;
}

//===============================================
//  Visibility On/Off, auto switch Off again
//===============================================
void Oled::setVisible(bool isVisible, uint32_t offTimeout) { // auto switch Off timeout [ms], 0=never
    if (oledStatus != OLED_OK) {
        ESP_LOGD(TAG, "OLED not OK, cannot change visibility");
        return;
    }
    if (!_probeI2cSlave(i2cAddress)) {
        _logDisplayIsNotReachable();
        oledStatus = OLED_ERROR;
        return;
    }
    setPowerSave(!isVisible);
    if (isVisible) {
        _setOffTimer(offTimeout); // auto switch Off after timout [ms]
    } else {
        _setOffTimer(0); // display is Off now, cancel auto switch Off timer
    }
}

//===============================================
//  Clear display to all black
//===============================================
void Oled::clearScreen(void) {
    _drawBlack(); // fill buffer with black pixels
    _show(0);
    setVisible(false); // switch Off the display
}

//===============================================
//  Show message line on OLED
//
//  Scroll lines if needed
//===============================================
void Oled::showLine(const char *line, uint32_t offTimeout) {
    if (oledStatus == OLED_INIT) {
        ESP_LOGD(TAG, "Display failed to initialize, cannot show line=`%s`", line);
        return;
    }

    if ((isScrolling) || (linesPerPage <= 1)) {
        // Erase previous lines
        clearBuffer();
    }

    // Draw new line in Driver buffer (will be truncated when too long)
    drawStr(0, (charHeightPixels + (lineIndex * totalLineHeight)), line);

    if (linesPerPage > 1) {
        // Handle scrolling text
        if (isScrolling) {
            _drawMessageBuffer();
        } else {
            // Still fits on display, don't read from message buffer yet
            if (lineIndex < linesPerPage)
                lineIndex++;
            else
                isScrolling = true;
        }

        // Save new line in message buffer
        strlcpy(&cyclicMessageBuffer[bufferIndex], line, charsPerLine);
        bufferIndex += (charsPerLine + 1);
        if (bufferIndex >= bufferSize) {
            bufferIndex = 0;
        }
    }

    // Show it all
    _show(offTimeout);
}

//===============================================
//  Show invite for connecting WiFi
//  (using the captive portal)
//===============================================
void Oled::showWifiInvite(const char *wifiName, uint32_t offTimeout) {
    const u8g2_uint_t yPos = 12;

    // Erase previous contents
    _drawBlack();

    // Draw Wifi symbol
    drawBox(/*topLeftX=*/0, /*topLeftY=*/yPos - 1, /*width=*/2, /*height=*/2); // the dot
    drawCircle(/*midX=*/0, /*midY=*/yPos, /*rad=*/5, /*opt=*/U8G2_DRAW_UPPER_RIGHT);
    drawCircle(/*midX=*/0, /*midY=*/yPos, /*rad=*/5 + 3, /*opt=*/U8G2_DRAW_UPPER_RIGHT);
    drawCircle(/*midX=*/0, /*midY=*/yPos, /*rad=*/5 + 3 + 3, /*opt=*/U8G2_DRAW_UPPER_RIGHT);

    // Draw WiFi name (SSID name of captive portal)
    drawStr(15, yPos, wifiName);

    // Textual invite
    drawStr(0, yPos + totalLineHeight, "-> Please");
    drawStr(0, yPos + 2 * totalLineHeight, "connect to wifi");

    // Show it all
    _show(offTimeout);

    // Next lines from here
    lineIndex = 4;
}

//===============================================
//  Show test pattern:
//      abcdefg...
//      bcdefgh...
//      cdefghi...
//  and max frame around it
//  (frame may overwrite the chars)
//===========================================
void Oled::showTestPattern(uint32_t offTimeout) {
    clearScreen();
    for (int i = 0; i < linesPerPage; i++) {
        char line[charsPerLine + 1];
        for (int j = 0; j < charsPerLine; j++) {
            line[j] = 'a' + ((i + j) % 26);
        }
        line[charsPerLine] = 0x00;
        showLine(line, offTimeout);
    }
    drawFrame(/*topLeftX=*/0, /*topLeftY=*/0, /*width=*/getDisplayWidth(), /*height=*/getDisplayHeight());
    _show(offTimeout);
}

//===============================================
//  Log diagnostics of this display
//===========================================
void Oled::logDiagnostics(void) {
    if (oledStatus != OLED_INIT) {
        LOG("OLED status=`%s`\n", (oledStatus == OLED_OK ? "OK" : "ERROR"));
        LOG("OLED type, %s display (I2C address=0x%x)\n", i2cAddress == 0x3c ? "1st" : "2nd", i2cAddress);
        LOG("HxW=%dx%d pixels\n", getDisplayHeight(), getDisplayWidth());
        LOG("%d lines of approx %d chars\n", linesPerPage, charsPerLine);
        LOG("Bus frequency=%u [Hz]\n", getBusClock());
    } else {
        LOG("(inactive)\n");
    }
}

//=======================================================================================
//  Console commands for OLED display
//=======================================================================================
class OledConsole : public ConsoleCommand {
  public:
    OledConsole() : ConsoleCommand("oled") {} // constructor to set keyword

    void usage(void) const {
        LOG("---Usage---\n");
        LOG("%s\t\t\tShow info\n", getKeyword());
        LOG("%s <on|off>\t\tSwitch On|Off the display\n", getKeyword());
        LOG("%s clear\t\tClear the screen contents\n", getKeyword());
        LOG("%s restart\t\tRestart the display (eg after being disconnected)\n", getKeyword());
        LOG("%s echo <text>\tEcho text (multiple words) on display\n", getKeyword());
        LOG("%s pattern\t\tShow test pattern\n", getKeyword());
        LOG("%s wifi <name>\tShow WiFi symbol with <name>\n", getKeyword());
    }

    virtual void doCommand(uint8_t argc, char *argv[]) const {
        if (argc == 1) {
            // Status display info (continue on same line as the console command)
            LOG("---OLED---\n");
            oled.logDiagnostics();
        } else {
            // Other commands, start on new line
            LOG("");

            if (strcmp(argv[1], "?") == 0) {
                usage();
                return;
            }
            if ((argc == 2) && ((strcmp(strlwr(argv[1]), "on") == 0) || (argv[1][0] == '1'))) {
                oled.setVisible(true);
                return;
            }
            if ((argc == 2) && ((strcmp(strlwr(argv[1]), "off") == 0) || (argv[1][0] == '0'))) {
                oled.setVisible(false);
                return;
            }
            if ((argc == 2) && (strcmp(strlwr(argv[1]), "clear") == 0)) {
                oled.clearScreen();
                return;
            }
            if ((argc == 2) && (strcmp(strlwr(argv[1]), "restart") == 0)) {
                oled.start(); // restart is same as start
                return;
            }
            if ((argc == 2) && (strcmp(strlwr(argv[1]), "pattern") == 0)) {
                //-----------------------------------------
                //  Fill display with test pattern:
                //  abcd...
                //  bcde...
                //  cdef...
                //-----------------------------------------
                oled.showTestPattern();
                return;
            }
            if ((argc == 3) && (strcmp(strlwr(argv[1]), "wifi") == 0)) {
                oled.showWifiInvite(argv[2]);
                return;
            }
            if ((argc >= 3) && (strcmp(strlwr(argv[1]), "echo") == 0)) {
                //-----------------------------------------
                //  Echo text to display
                //-----------------------------------------
                // Assemble line from arguments (or words) into one line, separated by spaces
                // NOTE: quotes are NOT supported, and the number of words is limited by MAX_TOKENS of Console
                char line[61]; // max line length to echo
                size_t pos = 0;
                for (int i = 2; i < argc; i++) {
                    size_t argLen = strlen(argv[i]);
                    if ((pos + argLen + 1) < sizeof(line)) { // +1 for space after the word, and null terminator
                        strcpy(&line[pos], argv[i]);
                        pos += argLen;
                        line[pos++] = ' '; // separate words with space
                    } else {
                        LOG("ERROR: text is too long");
                        // No harm in showing partial text, so just break here
                        break;
                    }
                }
                line[pos] = 0x00; // null terminate the assembled line
                oled.showLine(line);
            } else {
                LOG("ERROR: Invalid argument, use `%s ?` for usage", argv[0]);
            }
        }
    }
};

extern "C" ConsoleCommand *getOledConsole() {
    static OledConsole instance; // instantiate as static object
    return &instance;
}
