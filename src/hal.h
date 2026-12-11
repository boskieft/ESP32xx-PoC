#pragma once
/*
***********************************************************************************************************************
    Hardware Abstraction Layer (HAL)

    Hardware-specific GPIO pin assignments and basic initialization.

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include "driver/gpio.h"
#include "esp_chip_info.h"

#include "analog.h" // for AnalogInputHandler class

//-------------------------------------
//  Same for each EPS32xx board
//-------------------------------------
static const bool neopixel_enable_is_active_high = true; // output set High to enable the Neopixel level shifter
static const bool button_is_active_high = false;         // input set Low(!) when button is pressed

#if (CONFIG_IDF_TARGET_ESP32)
//-----------------------------------------------------------
// "ESP32 D1 Mini" breakout board
//
// ESP32-D0WD-V3 chip, dual core, PCB antenna
// Has 4 pin rows, only the 2 inner rows are used
//-----------------------------------------------------------
static const bool statusLed_is_active_high = true;          // output set High to switch On the Status LED
static const gpio_num_t statusLed_gpio = GPIO_NUM_16;       // onboard (blue) LED is GPIO_2 and can be used, however: use GPIO_16 for external (yellow) LED on big PCB, to be consistent with ESP32-S3 board
static const gpio_num_t button_gpio = GPIO_NUM_17;          // input pin for the push button
static const gpio_num_t neopixel_enable_gpio = GPIO_NUM_26; // output pin to enable the 74HCT126 level shifter
static const gpio_num_t neopixel_data_gpio = GPIO_NUM_19;   // output data pin to DI of the Neopixels (via 74HCT126 level shifter)
static const gpio_num_t spi_SCK_gpio = GPIO_NUM_18;         // SPI clock (SCK) pin
static const gpio_num_t spi_MOSI_gpio = GPIO_NUM_23;        // SPI output (MOSI) pin
static const gpio_num_t spi_CS_gpio = GPIO_NUM_5;           // SPI chip select (CS) pin
static const gpio_num_t i2c_SCL_gpio = GPIO_NUM_22;         // I2C clock (SCL) pin
static const gpio_num_t i2c_SDA_gpio = GPIO_NUM_21;         // I2C data (SDA) pin
static const gpio_num_t analogInput_gpio = GPIO_NUM_36;     // analog input pin (ADC1_CH0)

#elif (CONFIG_IDF_TARGET_ESP32S3)
//-----------------------------------------------------------
// "Lilygo T7 S3", breakout board
//
// ESP32-S3 chip, dual core, PCB antenna
// Has 4 pin rows, only the 2 inner rows are used
//-----------------------------------------------------------
static const bool statusLed_is_active_high = true;
static const gpio_num_t statusLed_gpio = GPIO_NUM_12; // onboard (green) LED is GPIO_17 but in use for NeoPixel Data, so use GPIO_12 for external (yellow) LED on big PCB
static const gpio_num_t button_gpio = GPIO_NUM_3;
static const gpio_num_t neopixel_enable_gpio = GPIO_NUM_16;
static const gpio_num_t neopixel_data_gpio = GPIO_NUM_17;
static const gpio_num_t spi_SCK_gpio = GPIO_NUM_18;
static const gpio_num_t spi_MOSI_gpio = GPIO_NUM_8;
static const gpio_num_t spi_CS_gpio = GPIO_NUM_5;
static const gpio_num_t i2c_SCL_gpio = GPIO_NUM_14;
static const gpio_num_t i2c_SDA_gpio = GPIO_NUM_13;
static const gpio_num_t analogInput_gpio = GPIO_NUM_15; // ADC2_CH4

#elif (CONFIG_IDF_TARGET_ESP32C3)
//-----------------------------------------------------------
// "ESP32-C3 Mini Pro" breakout board
//
// Big ceramic antenna
// U.FL connector for external antenna (requires soldering)
//-----------------------------------------------------------
static const bool statusLed_is_active_high = false;  // active Low(!)
static const gpio_num_t statusLed_gpio = GPIO_NUM_8; // onboard (blue) LED
static const gpio_num_t button_gpio = GPIO_NUM_2;
static const gpio_num_t neopixel_enable_gpio = GPIO_NUM_10;
static const gpio_num_t neopixel_data_gpio = GPIO_NUM_5;
static const gpio_num_t spi_SCK_gpio = GPIO_NUM_1;
static const gpio_num_t spi_MOSI_gpio = GPIO_NUM_3;
static const gpio_num_t spi_CS_gpio = GPIO_NUM_4;
static const gpio_num_t i2c_SCL_gpio = GPIO_NUM_6;
static const gpio_num_t i2c_SDA_gpio = GPIO_NUM_7;
static const gpio_num_t analogInput_gpio = GPIO_NUM_0; // ADC1_CH0

#elif (CONFIG_IDF_TARGET_ESP32C6)
//-----------------------------------------------------------
// "Seeed ESP32-C6" breakout board
//
// Very small with 2x7 pins, metal shielding, ceramic antenna
// U.FL connector for external antenna (software selectable)
//-----------------------------------------------------------
static const bool statusLed_is_active_high = true;
static const gpio_num_t statusLed_gpio = GPIO_NUM_15; // onboard orange LED
static const gpio_num_t button_gpio = GPIO_NUM_1;
static const gpio_num_t neopixel_enable_gpio = GPIO_NUM_21;
static const gpio_num_t neopixel_data_gpio = GPIO_NUM_2;
static const gpio_num_t spi_SCK_gpio = GPIO_NUM_19;
static const gpio_num_t spi_MOSI_gpio = GPIO_NUM_18;
static const gpio_num_t spi_CS_gpio = GPIO_NUM_20;
static const gpio_num_t i2c_SCL_gpio = GPIO_NUM_23;
static const gpio_num_t i2c_SDA_gpio = GPIO_NUM_22;
static const gpio_num_t analogInput_gpio = GPIO_NUM_0; // ADC1_CH0

#else
#error "The used ESP-IDF Target Device is unknown here"
#endif

class Hal {
  private:
    AnalogInputHandler _analogInput;

  public:
    void init(bool isRoundDisplay);

    bool isButtonPressed(void);
    void setStatusLed(bool isActive);
    void toggleStatusLed(void);
    int readAnalog(void);
    void setNeoPixelEnable(bool isActive);
};

extern Hal hal; // global instance of HAL, to be used in other modules

// Function prototypes
extern const char *getChipModelName(esp_chip_model_t model);
extern esp_chip_model_t getChipModel(esp_chip_info_t chip_info);
