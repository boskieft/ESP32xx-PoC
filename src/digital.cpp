/*
***********************************************************************************************************************
    Digital

    Read and write digital signals, based on GPIO pin numbers

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include "digital.h"
#include "esp_log.h"

static const char *TAG = "DIGITAL";

//=======================================================================================
//  Digital input
//=======================================================================================
esp_err_t initDigitalInput(gpio_num_t gpio, bool pullUp) {
    gpio_config_t config = {};
    ESP_LOGD(TAG, "Init digital input for GPIO=%d", gpio);

    config.pin_bit_mask = (1ULL << gpio);
    config.mode = GPIO_MODE_INPUT;
    config.pull_up_en = (pullUp ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE);
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;

    esp_err_t err = gpio_config(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize digital input on GPIO=%d", gpio);
    }
    return (err);
}

bool readDigitalInput(gpio_num_t gpio) {
    return (gpio_get_level(gpio));
}

//=======================================================================================
//  Digital output
//=======================================================================================
esp_err_t initDigitalOutput(gpio_num_t gpio) {
    gpio_config_t config = {};
    ESP_LOGD(TAG, "Init digital output for GPIO=%d", gpio);

    config.pin_bit_mask = (1ULL << gpio);
    config.mode = GPIO_MODE_INPUT_OUTPUT;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;

    esp_err_t err = gpio_config(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize digital output on GPIO=%d", gpio);
    }
    return (err);
}

esp_err_t writeDigitalOutput(gpio_num_t gpio, bool state) {
    esp_err_t err = gpio_set_level(gpio, state);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to write digital output on GPIO=%d", gpio);
    }
    return err;
}

esp_err_t toggleDigitalOutput(gpio_num_t gpio) {
    return (writeDigitalOutput(gpio, !gpio_get_level(gpio)));
}
