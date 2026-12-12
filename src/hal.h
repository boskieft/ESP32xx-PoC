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

class Hal {
  private:
    AnalogInputHandler _analogInput;

  public:
    // Same for each EPS32xx board
    // Using "static constexpr" ensures that these values are compile-time constants
    static constexpr bool neopixel_enable_isActiveHigh = true; // output set High to enable the Neopixel level shifter
    static constexpr bool button_isActiveHigh = false;         // input set Low(!) when button is pressed
#if (CONFIG_IDF_TARGET_ESP32)
    //-----------------------------------------------------------
    // "ESP32 D1 Mini" breakout board
    //
    // ESP32-D0WD-V3 chip, dual core, PCB antenna
    // Has 4 pin rows, only the 2 inner rows are used
    //-----------------------------------------------------------
    static constexpr bool statusLed_isActiveHigh = true;            // output set High to switch On the Status LED
    static constexpr gpio_num_t statusLed_gpio = GPIO_NUM_16;       // onboard (blue) LED is GPIO_2 and can be used, however: use GPIO_16 for external (yellow) LED on big PCB, to be consistent with ESP32-S3 board
    static constexpr gpio_num_t button_gpio = GPIO_NUM_17;          // input pin for the push button
    static constexpr gpio_num_t neopixel_enable_gpio = GPIO_NUM_26; // output pin to enable the 74HCT126 level shifter
    static constexpr gpio_num_t neopixel_data_gpio = GPIO_NUM_19;   // output data pin to DI of the Neopixels (via 74HCT126 level shifter)
    static constexpr gpio_num_t spi_SCK_gpio = GPIO_NUM_18;         // SPI clock (SCK) pin
    static constexpr gpio_num_t spi_MOSI_gpio = GPIO_NUM_23;        // SPI output (MOSI) pin
    static constexpr gpio_num_t spi_CS_gpio = GPIO_NUM_5;           // SPI chip select (CS) pin
    static constexpr gpio_num_t i2c_SCL_gpio = GPIO_NUM_22;         // I2C clock (SCL) pin
    static constexpr gpio_num_t i2c_SDA_gpio = GPIO_NUM_21;         // I2C data (SDA) pin
    static constexpr gpio_num_t analogInput_gpio = GPIO_NUM_36;     // analog input pin (ADC1_CH0)

#elif (CONFIG_IDF_TARGET_ESP32S3)
    //-----------------------------------------------------------
    // "Lilygo T7 S3", breakout board
    //
    // ESP32-S3 chip, dual core, PCB antenna
    // Has 4 pin rows, only the 2 inner rows are used
    //-----------------------------------------------------------
    static constexpr bool statusLed_isActiveHigh = true;
    static constexpr gpio_num_t statusLed_gpio = GPIO_NUM_12; // onboard (green) LED is GPIO_17 but in use for Neopixel Data, so use GPIO_12 for external (yellow) LED on big PCB
    static constexpr gpio_num_t button_gpio = GPIO_NUM_3;
    static constexpr gpio_num_t neopixel_enable_gpio = GPIO_NUM_16;
    static constexpr gpio_num_t neopixel_data_gpio = GPIO_NUM_17;
    static constexpr gpio_num_t spi_SCK_gpio = GPIO_NUM_18;
    static constexpr gpio_num_t spi_MOSI_gpio = GPIO_NUM_8;
    static constexpr gpio_num_t spi_CS_gpio = GPIO_NUM_5;
    static constexpr gpio_num_t i2c_SCL_gpio = GPIO_NUM_14;
    static constexpr gpio_num_t i2c_SDA_gpio = GPIO_NUM_13;
    static constexpr gpio_num_t analogInput_gpio = GPIO_NUM_15; // ADC2_CH4

#elif (CONFIG_IDF_TARGET_ESP32C3)
    //-----------------------------------------------------------
    // "ESP32-C3 Mini Pro" breakout board
    //
    // Big ceramic antenna
    // U.FL connector for external antenna (requires soldering)
    //-----------------------------------------------------------
    static constexpr bool statusLed_isActiveHigh = false;    // active Low(!)
    static constexpr gpio_num_t statusLed_gpio = GPIO_NUM_8; // onboard (blue) LED
    static constexpr gpio_num_t button_gpio = GPIO_NUM_2;
    static constexpr gpio_num_t neopixel_enable_gpio = GPIO_NUM_10;
    static constexpr gpio_num_t neopixel_data_gpio = GPIO_NUM_5;
    static constexpr gpio_num_t spi_SCK_gpio = GPIO_NUM_1;
    static constexpr gpio_num_t spi_MOSI_gpio = GPIO_NUM_3;
    static constexpr gpio_num_t spi_CS_gpio = GPIO_NUM_4;
    static constexpr gpio_num_t i2c_SCL_gpio = GPIO_NUM_6;
    static constexpr gpio_num_t i2c_SDA_gpio = GPIO_NUM_7;
    static constexpr gpio_num_t analogInput_gpio = GPIO_NUM_0; // ADC1_CH0

#elif (CONFIG_IDF_TARGET_ESP32C6)
    //-----------------------------------------------------------
    // "Seeed ESP32-C6" breakout board
    //
    // Very small with 2x7 pins, metal shielding, ceramic antenna
    // U.FL connector for external antenna (software selectable)
    //-----------------------------------------------------------
    static constexpr bool statusLed_isActiveHigh = true;
    static constexpr gpio_num_t statusLed_gpio = GPIO_NUM_15; // onboard (orange) LED
    static constexpr gpio_num_t button_gpio = GPIO_NUM_1;
    static constexpr gpio_num_t neopixel_enable_gpio = GPIO_NUM_21;
    static constexpr gpio_num_t neopixel_data_gpio = GPIO_NUM_2;
    static constexpr gpio_num_t spi_SCK_gpio = GPIO_NUM_19;
    static constexpr gpio_num_t spi_MOSI_gpio = GPIO_NUM_18;
    static constexpr gpio_num_t spi_CS_gpio = GPIO_NUM_20;
    static constexpr gpio_num_t i2c_SCL_gpio = GPIO_NUM_23;
    static constexpr gpio_num_t i2c_SDA_gpio = GPIO_NUM_22;
    static constexpr gpio_num_t analogInput_gpio = GPIO_NUM_0; // ADC1_CH0

#else
#error "The used ESP-IDF Target Device is unknown here"
#endif
    //-----------------------------------------------------------
    //  HAL functions
    //-----------------------------------------------------------
    void init(bool isRoundDisplay);

    bool isButtonPressed(void);
    void setStatusLed(bool isActive);
    void toggleStatusLed(void);
    int readAnalog(void);
    void setNeopixelEnable(bool isActive);
};

extern Hal hal; // global instance of HAL, to be used in other modules

// Other functions (not in Hal class)
extern const char *getChipModelName(esp_chip_model_t model);
extern esp_chip_model_t getChipModel(esp_chip_info_t chip_info);
