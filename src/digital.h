#pragma once
/*
***********************************************************************************************************************
    Digital

    Read and write digital signals, based on GPIO pin numbers

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include "driver/gpio.h"
#include "esp_err.h"

esp_err_t initDigitalInput(gpio_num_t gpio, bool pullUp);
bool readDigitalInput(gpio_num_t gpio);

esp_err_t initDigitalOutput(gpio_num_t gpio);
esp_err_t writeDigitalOutput(gpio_num_t gpio, bool state);
esp_err_t toggleDigitalOutput(gpio_num_t gpio);
