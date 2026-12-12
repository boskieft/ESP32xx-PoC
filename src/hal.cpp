/*
***********************************************************************************************************************
    Hardware Abstraction Layer (HAL)

    Hardware-specific GPIO pin assignments and basic initialization.

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include "esp_log.h"

#include "digital.h"
#include "analog.h"
#include "hal.h"

#define TAG "HAL"
Hal hal; // instance of the HAL

//=============================================================================
//  Init the GPIO pins for the HAL
//=============================================================================
void Hal::init(bool isRoundDisplay) {
    // Input button: active Low, so needs pullup
    if (button_gpio != GPIO_NUM_NC) {
        ESP_LOGI(TAG, "Button pin=%d (active %s)", button_gpio, button_isActiveHigh ? "High" : "Low");
        initDigitalInput(button_gpio, /* pullUp=*/true);
    }

    // Status LED
    if (statusLed_gpio != GPIO_NUM_NC) {
        ESP_LOGI(TAG, "Status LED pin=%d (active %s)", statusLed_gpio, statusLed_isActiveHigh ? "High" : "Low");
        initDigitalOutput(statusLed_gpio);
        setStatusLed(false);
    }

    // Analog input
    if (analogInput_gpio != GPIO_NUM_NC) {
        ESP_LOGI(TAG, "Analog input pin=%d", analogInput_gpio);
        _analogInput.init(analogInput_gpio);
    }

    // SPI (info only, no init here)
    ESP_LOGI(TAG, "SPI pins: SCK=%d, MOSI=%d, CS=%d", spi_SCK_gpio, spi_MOSI_gpio, spi_CS_gpio);

    if (isRoundDisplay) {
        // The round LCD display uses a libray driver with fixed #defined GPIO pins
        // so cannot use the HAL for that
    } else {
        // Neopixel
        if (neopixel_enable_gpio != GPIO_NUM_NC) {
            ESP_LOGI(TAG, "Neopixel data pin=%d, enable pin=%d (active %s)", neopixel_data_gpio, neopixel_enable_gpio, neopixel_enable_isActiveHigh ? "High" : "Low");
            initDigitalOutput(neopixel_enable_gpio);
            setNeopixelEnable(false); // default to disabled
        } else {
            ESP_LOGI(TAG, "Neopixel data pin=%d, no enable pin defined", neopixel_data_gpio);
        }
    }
}

//=============================================================================
//  Digital and Analog I/O helper functions
//  Mainly an interface to the underlying GPIO drivers
//=============================================================================
//--------------------------------------------------
// Button input function, returns true if button is pressed
//--------------------------------------------------
bool Hal::isButtonPressed(void) {
    if (button_gpio != GPIO_NUM_NC) {
        return (readDigitalInput(button_gpio) == (button_isActiveHigh ? true : false)); // active LOW
    } else {
        return (false); // not configured, always false
    }
}

//--------------------------------------------------
//  Status LED control functions
//--------------------------------------------------
void Hal::setStatusLed(bool isActive) {
    if (statusLed_gpio != GPIO_NUM_NC) {
        writeDigitalOutput(statusLed_gpio, isActive ? statusLed_isActiveHigh : !statusLed_isActiveHigh);
    }
}

void Hal::toggleStatusLed(void) {
    if (statusLed_gpio != GPIO_NUM_NC) {
        setStatusLed(!readDigitalInput(statusLed_gpio));
    }
}

//--------------------------------------------------
//  Analog input functions
//--------------------------------------------------
int Hal::readAnalog(void) {
    return (_analogInput.readAveraged()); // 0....3300 mV, <0=error
}

//--------------------------------------------------
//  Neopixel control functions
//--------------------------------------------------
void Hal::setNeopixelEnable(bool isActive) {
    if (neopixel_enable_gpio != GPIO_NUM_NC) {
        ESP_LOGI(TAG, "Neopixel enable=%s", (isActive ? "Active" : "Inactive"));
        writeDigitalOutput(neopixel_enable_gpio, isActive ? neopixel_enable_isActiveHigh : !neopixel_enable_isActiveHigh);
    }
}

//=============================================================================
//  ESP32xx chip information functions
//=============================================================================
//--------------------------------------------------
//  Get the human-readable chip model string.
//  Simplified version of Arduino ESP.getChipModel()
//--------------------------------------------------
const char *getChipModelName(esp_chip_model_t model) {
    switch (model) {
    case CHIP_ESP32:
        return "ESP32";
    case CHIP_ESP32S3:
        return "ESP32-S3";
    case CHIP_ESP32C3:
        return "ESP32-C3";
    case CHIP_ESP32C2:
        return "ESP32-C2";
    case CHIP_ESP32C6:
        return "ESP32-C6";
    case CHIP_ESP32H2:
        return "ESP32-H2";
    case CHIP_ESP32P4:
        return "ESP32-P4";
    case CHIP_ESP32C5:
        return "ESP32-C5";
    case CHIP_ESP32C61:
        return "ESP32-C61";
    case CHIP_ESP32H21:
        return "ESP32-H21";
    default:
        return "=UNKNOWN=";
    }
}

//--------------------------------------------------
//  Get the ESP32xx chip model
//--------------------------------------------------
esp_chip_model_t getChipModel(esp_chip_info_t chip_info) {
    esp_chip_model_t model = chip_info.model;
#if CONFIG_IDF_TARGET_ESP32
    // For some reason not set by esp_chip_info()
    model = CHIP_ESP32;
#endif
    return (model);
}
