/*
***********************************************************************************************************************
    NeoPixel Ring

    Animate rotating pixel on NeoPixel ring

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <esp_log.h>
#include <driver/gpio.h>

#include "hal.h"
#include "logger.h"
#include "console.h"
#include "neopixel.h"
#include "neopixel_ring.h"

#define TAG "RING"

#if (1)
//-----------------
//  9x RGBW ring
//-----------------
NeopixelDriver<PixelType::GRBW_SEQ3> npx;
// NeopixelDriver<PixelType::GRBW_SEQ4> npx;
// NeopixelDriver<static_cast<PixelType>(666)> npx;

#define PIXEL_COUNT (1 + 8 + 12 + 16 + 24 + 32 + 40 + 48 + 60) // 1 assembly 9 rings in total
//   #define PIXEL_COUNT (1 + 8 + 12 + 16 + 24 + 32 + 40 + 48 + 60 - 1) // test: 1 pixel less
// #define PIXEL_COUNT (2)
#else
//-----------------
//  3x RGB ring
//-----------------
NeopixelDriver<PixelType::GRB_SEQ3> npx;

// #define PIXEL_COUNT (60 + 24 + 1 + 8 + 12 + 16 + 24 + 32) // 1 ring of 60, 1 ring of 24, 1 assembly of 6 rings
#define PIXEL_COUNT (60 + 24 + 1 + 8 + 12 + 16 + 24 + 32 - 1) // test: 1 pixel less
// #define PIXEL_COUNT (60 + 24 + 1 + 8 + 12 + 16 + 24 + 32 + 1) // test: 1 pixel more
// #define PIXEL_COUNT 61
#endif

static PixelColor neopixelColored = neopixelCyan; // color to use to set a pixel

//=======================================================================================
//  Start
//=======================================================================================
bool startNeopixelRing(void) {
    logger.setLevel("NPIX", ESP_LOG_DEBUG);
    logger.setLevel("I2S_", ESP_LOG_DEBUG);
    logger.setLevel("RING", ESP_LOG_DEBUG);

    gpio_num_t dataPin = hal.get_neopixel_data_pin();

    if (dataPin == GPIO_NUM_NC) {
        ESP_LOGE(TAG, "Neopixel data pin is not configured");
        return (false);
    }

    ESP_LOGI(TAG, "Initializing Neopixel ring on pin=%d with %d pixels", dataPin, PIXEL_COUNT);
    if (!npx.begin(PIXEL_COUNT, dataPin)) {
        ESP_LOGE(TAG, "Failed to initialize Neopixel ring");
        return (false);
    }

    if (npx.isRotatable()) {
        ESP_LOGI(TAG, "Neopixel ring is rotatable");
    } else {
        ESP_LOGI(TAG, "Neopixel ring is NOT rotatable");
    }

    npx.setAllPixels(neopixelBlack); // set all pixels to black
    npx.show();                      // send the data to the Neopixel ring
    return (true);
}

//=======================================================================================
//  Rainbow animation
//=======================================================================================
//---------------------------------------------------------
//  Convert hue value to PixelColor
//---------------------------------------------------------
static PixelColor hueToPixelColor(
    uint8_t hue) { // hue color value [0...255], 0=red, goes via orange, yellow... to magenta and back to red

    PixelColor pixel;
    hue = 255 - hue; // invert to [255...0] for easy calculation here

    if (hue < 85) {
        pixel.color.r = static_cast<uint8_t>(255 - hue * 3);
        pixel.color.g = 0;
        pixel.color.b = static_cast<uint8_t>(hue * 3);
        return pixel;
    }

    if (hue < 170) {
        hue -= 85;
        pixel.color.r = 0;
        pixel.color.g = static_cast<uint8_t>(hue * 3);
        pixel.color.b = static_cast<uint8_t>(255 - hue * 3);
        return pixel;
    }

    hue -= 170;
    pixel.color.r = static_cast<uint8_t>(hue * 3);
    pixel.color.g = static_cast<uint8_t>(255 - hue * 3);
    pixel.color.b = 0;
    return pixel;
}

//---------------------------------------------------------
//  Draw rainbow colors with an offset on the Neopixels
//---------------------------------------------------------
static void animateRainbow(unsigned long currentMillis) {
    static uint8_t colorOffset = 0; // Offset for the color cycling
    for (size_t i = 0; i < PIXEL_COUNT; ++i) {
        uint8_t hue = static_cast<uint8_t>((colorOffset + (i * 256) / PIXEL_COUNT) & 0xff); // colors distributed across the Neopixels, shifted by offset
        npx.setPixel(i, hueToPixelColor(hue));
    }
    npx.show(); // send the updated rainbow colors to the Neopixels
    colorOffset++;
}

//=======================================================================================
//  Chaser animation
//=======================================================================================
static void animateChaser(unsigned long currentMillis) {
    static int coloredIndex = 0;
    static int blackIndex = PIXEL_COUNT - 1;

    npx.setPixel(blackIndex, neopixelBlack);     // erase previously colored pixel
    npx.setPixel(coloredIndex, neopixelColored); // set new colored pixel
    npx.show();

    // Update the pixel indexes for the next iteration
    blackIndex = coloredIndex;
    if (++coloredIndex >= PIXEL_COUNT) {
        // New loop
        coloredIndex = 0;
    }
}

//=======================================================================================
//  Loop
//=======================================================================================
static uint16_t readPoti(void) {
    static uint32_t avg = 0; // 32 bit integer is easily large enough to max 3300 (12 bits) + 4x shift (avg << 4)

    avg = ((avg << 4) - avg + hal.readAnalog()) >> 4; // 0...3300 (mV)

    return (avg);
}

static bool doChaser = false;
static bool doRainbow = false;
static int nrPendingRotates = 0;

void loopNeopixelRing(unsigned long currentMillis) {
    //---------------------------------------------------------------
    //  Adjust brightness based on potentiometer reading
    //---------------------------------------------------------------
    static unsigned long readPotiTimeoutMillis = 0;

    if ((long)(currentMillis - readPotiTimeoutMillis) >= 0) {
        static uint16_t potiValue = 0;
        uint16_t newPotiValue = readPoti();
        if (newPotiValue != potiValue) {
            npx.brightness = ((unsigned)potiValue * 255) / 3300; // scale 0...3300 to 0...64
            ESP_LOGD(TAG, "Poti=%u, brightness=%u", potiValue, npx.brightness);
            potiValue = newPotiValue;
        }
        readPotiTimeoutMillis = currentMillis + 10;
    }

    //---------------------------------------------------------------
    //  Throttle the ring updates for better visibility
    //---------------------------------------------------------------
    static unsigned long timeoutMillis = 0;
    if ((long)(currentMillis - timeoutMillis) < 0) {
        return; // too fast, skip
    }
    timeoutMillis = currentMillis + 20;

    //---------------------------------------------------------------
    //  Perform rotates
    //---------------------------------------------------------------
    if (nrPendingRotates != 0) {
        if (nrPendingRotates > 0) {
            npx.rotateAllRight();
            npx.show();
            nrPendingRotates--;
        } else if (nrPendingRotates < 0) {
            npx.rotateAllLeft();
            npx.show();
            nrPendingRotates++;
        }
        return;
    }

    //---------------------------------------------------------------
    //  Animate the Neopixel ring
    //---------------------------------------------------------------
    if (doChaser) {
        if (PIXEL_COUNT == 1) {
            // Cannot do chaser with only 1 pixel, fallback to rainbow
            animateRainbow(currentMillis);
        } else {
            animateChaser(currentMillis);
        }
    } else if (doRainbow) {
        animateRainbow(currentMillis);
    }
}

//=======================================================================================
//  Show Neopixel statistics
//=======================================================================================
static void logNeopixelStatistics(void) {
#if (ENABLE_I2S_TASK_VERSION)
    LOG("minimumFreeStack=%u\n", npx.stats.minimumFreeStack);
#endif
    LOG("maxNrChunksSent=%u, maxSendMicros=%lld\n", npx.stats.maxNrChunksSent, npx.stats.maxSendMicros);
    LOG("nrTimeouts=%u, nrPreloadDataErrors=%u, nrChannelErrors=%u\n", npx.stats.nrTimeouts, npx.stats.nrPreloadDataErrors, npx.stats.nrChannelErrors);
}

//=======================================================================================
//  Console commands
//=======================================================================================
class NeopixelConsole : public ConsoleCommand {
  private:
  public:
    NeopixelConsole() : ConsoleCommand("neopixel") {} // constructor to set keyword

    void usage(void) const {
        LOG("---Usage---\n");
        LOG("%s\t\t\tShow info\n", getKeyword());
        LOG("%s clear\t\t\tClear all neopixels (set to black)\n", getKeyword());
        LOG("%s color [red|green|blue]\tPreset color to use\n", getKeyword());
        LOG("%s <nr> [on|off]\t\tSwitch neopixel <nr> On (to preset color) or Off (to black)\n", getKeyword());
        LOG("%s rotate [-]<step>\trotate the neopixels by <step> positions, negative is counter-clockwise (or left)\n", getKeyword());
        LOG("%s chaser [on|off]\tSwitch On|Off the chaser animation (with preset color)\n", getKeyword());
        LOG("%s rainbow [on|off]\tSwitch On|Off the rainbow animation\n", getKeyword());
    }

    virtual void doCommand(uint8_t argc, char *argv[]) const {
        int tmpInt;
        size_t tmpUnsigned;

        if (argc == 1) {
            LOG("---Neopixel---\n");
            logNeopixelStatistics();
            return;
        }
        // Other commands, start on new line
        LOG("\n");

        if (strcmp(argv[1], "?") == 0) {
            usage();
            return;
        }

        if (strcmp(argv[1], "clear") == 0) {
            // clear
            nrPendingRotates = 0;
            npx.setAllPixels(neopixelBlack);
            npx.show();
            return;
        }

        if ((argc == 3) && (strcmp(argv[1], "color") == 0)) {
            // color <color>
            strlwr(argv[2]);
            if (strcmp(argv[2], "red") == 0) {
                neopixelColored = neopixelRed;
            } else if (strcmp(argv[2], "green") == 0) {
                neopixelColored = neopixelGreen;
            } else if (strcmp(argv[2], "blue") == 0) {
                neopixelColored = neopixelBlue;
            } else {
                LOG("WARNING: Invalid color=`%s`, using yellow instead\n", argv[2]);
                neopixelColored = neopixelYellow;
            }
            return;
        }

        if ((argc == 3) && (sscanf(argv[1], "%u", &tmpUnsigned) == 1)) {
            // <index> [on|off]
            strlwr(argv[2]);
            if ((strcmp(argv[2], "on") == 0) || (argv[2][0] == '1')) {
                npx.setPixel(tmpUnsigned, neopixelColored);
                npx.show();
                return;
            }
            npx.setPixel(tmpUnsigned, neopixelBlack);
            npx.show();
            return;
        }

        if ((argc == 3) && (strcmp(argv[1], "rotate") == 0) && (sscanf(argv[2], "%d", &tmpInt) == 1)) {
            // rotate [-]<steps>
            nrPendingRotates = tmpInt; // perform rotates step-by-step in loopNeopixelRing(), to prevent watchdog reset
            return;
        }

        if ((argc == 3) && (strcmp(argv[1], "chaser") == 0)) {
            // chaser [on|off]
            strlwr(argv[2]);
            if ((strcmp(argv[2], "on") == 0) || (argv[2][0] == '1')) {
                doChaser = true;
                doRainbow = false;
            } else {
                doChaser = false;
            }
            return;
        }

        if ((argc == 3) && (strcmp(argv[1], "rainbow") == 0)) {
            // rainbow [on|off]
            strlwr(argv[2]);
            if ((strcmp(argv[2], "on") == 0) || (argv[2][0] == '1')) {
                doRainbow = true;
                doChaser = false;
            } else {
                doRainbow = false;
            }
            return;
        }

        usage();
    }
};

extern "C" ConsoleCommand *
getNeopixelConsole() {
    static NeopixelConsole instance; // instantiate as static object
    return &instance;
}
