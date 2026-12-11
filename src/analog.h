
#pragma once
/*
***********************************************************************************************************************
    Analog

    Read one (1) analog input

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

class AnalogInputHandler {
  private:
    bool _initialized = false;
    uint32_t _averagedValue = 0;

    adc_channel_t _channel;                          // ADC channel on unit, corresponding to the GPIO pin number used in init()
    adc_oneshot_unit_handle_t _adc_handle = nullptr; // handle to read an ADC value
    adc_cali_handle_t _cali_handle = nullptr;        // handle to convert raw ADC to calibrated voltage

    static constexpr adc_atten_t ADC_ATTEN = ADC_ATTEN_DB_12;

  public:
    AnalogInputHandler() = default;

    esp_err_t init(int gpio);
    int readSingle();
    int readAveraged();
};
