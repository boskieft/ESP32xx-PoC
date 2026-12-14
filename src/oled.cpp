/*
***********************************************************************************************************************
    OLED Display

    Show text lines on a small OLED display

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include "hal.h"
#include "logger.h"
#include "console.h"
#include "oled.h"

#define TAG "OLED"

//---------------------------------------------------------
//  u8g2 settings for OLED display
//---------------------------------------------------------
static constexpr uint8_t OLED_CHARS_WIDTH = 16;
static constexpr uint8_t OLED_LINES_HEIGHT = 8;

// SSD1306 OLED display, I2C, 128x64 pixels
static U8X8_SSD1306_128X64_NONAME_HW_I2C u8x8(/*reset=*/U8X8_PIN_NONE, hal.i2c_SCL_gpio, hal.i2c_SDA_gpio);
static uint8_t u8log_buffer[OLED_CHARS_WIDTH * OLED_LINES_HEIGHT];
static U8X8LOG oledLog;

//=======================================================================================
//  Start the OLED display
//=======================================================================================
void startOled(void) {
    ESP_LOGI(TAG, "Initializing OLED display HxW=%ux%u on I2C (SCL=%d, SDA=%d)", OLED_LINES_HEIGHT, OLED_CHARS_WIDTH, hal.i2c_SCL_gpio, hal.i2c_SDA_gpio);
    (void)u8x8.begin();
    u8x8.setFont(u8x8_font_chroma48medium8_r);
    (void)oledLog.begin(u8x8, OLED_CHARS_WIDTH, OLED_LINES_HEIGHT, u8log_buffer);
    oledLog.setRedrawMode(/*update screen on every char=*/0);
}

//=======================================================================================
//  Interface to the specific u8g2 library functions
//=======================================================================================
void oledSetVisible(bool isVisible) {
    u8x8.setPowerSave(!isVisible);
}

void oledShowLine(const char *line) {
#if (1)
    // auto terminate with newline, therefore last line is always blank due to auto scrolling
    //@@@TODO: bug in driver? when writing lines 1,2,...8 only line 1...7 are displayed. Only after writing line 9 you see both lines 8 and 9 are displayed
    // https://github.com/olikraus/u8g2/issues/2829#issue-7010670745
    oledLog.println(line);
#else
    //@@@TODO: this does not work, last line is not shown until scrolling to next (refressh is NOT a redraw)
    oledLog.print('\n');   // auto terminate previous line
    oledLog.print(line);   // without newline
    u8x8.refreshDisplay(); // force redraw after printing the line (do not wait for newline)
#endif
}

void oledClearDisplay(void) {
    oledLog.writeChar('\f'); // clear old log lines from memory
    u8x8.clearDisplay();
}

//-----------------------------------------------
//  Log diagnostics of this display
//-----------------------------------------------
static void logDiagnostics(void) {
    LOG("Lines x Chars = %d x %d\n", u8x8.getRows(), u8x8.getCols());
    LOG("I2C speed = %u [Hz]\n", u8x8.getBusClock());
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
    }

    virtual void doCommand(uint8_t argc, char *argv[]) const {
        if (argc == 1) {
            // Status display info (continue on same line as the console command)
            LOG("---OLED---\n");
            logDiagnostics();
        } else {
            // Other commands, start on new line
            LOG("");

            if (strcmp(argv[1], "?") == 0) {
                usage();
                return;
            }
            if ((argc == 2) && ((strcmp(strlwr(argv[1]), "on") == 0) || (argv[1][0] == '1'))) {
                oledSetVisible(true);
                return;
            }
            if ((argc == 2) && ((strcmp(strlwr(argv[1]), "off") == 0) || (argv[1][0] == '0'))) {
                oledSetVisible(false);
                return;
            }
            if ((argc == 2) && (strcmp(strlwr(argv[1]), "clear") == 0)) {
                oledClearDisplay();
                return;
            }
            if ((argc == 2) && (strcmp(strlwr(argv[1]), "restart") == 0)) {
                startOled(); // restart is same as start
                return;
            }
            if ((argc == 2) && (strcmp(strlwr(argv[1]), "pattern") == 0)) {
                //-----------------------------------------
                //  Fill display with test pattern:
                //  abcd...
                //  bcde...
                //  cdef...
                //-----------------------------------------
                oledSetVisible(true);
                oledClearDisplay();
                for (int i = 0; i < (OLED_LINES_HEIGHT - 1); i++) { // 1 line less available because of auto scrolling
                    char line[OLED_CHARS_WIDTH + 1];
                    for (int j = 0; j < OLED_CHARS_WIDTH; j++) {
                        line[j] = 'a' + ((i + j) % 26);
                    }
                    line[OLED_CHARS_WIDTH] = 0x00;
                    oledShowLine(line);
                }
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
                oledSetVisible(true);
                oledShowLine(line);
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
