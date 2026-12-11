/*
***********************************************************************************************************************
    Analog

    Read one (1) analog input

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include "esp_log.h"

#include "analog.h"
#define TAG "ANALOG"

//=============================================================================
//  Init the analog input for a given GPIO pin
//=============================================================================
esp_err_t AnalogInputHandler::init(int gpio) {
    esp_err_t err;
    adc_unit_t unit;

    ESP_LOGD(TAG, "Init analog input handler for GPIO=%d", gpio);
    //-----------------------------------------------------
    //  Determine ADC unit and channel from GPIO number
    //-----------------------------------------------------
    err = adc_oneshot_io_to_channel(
        gpio,
        &unit,
        &_channel);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Cannot determine ADC unit/channel, err=%d", err);
        return err;
    }
    //-----------------------------------------------------
    //  Initialize ADC unit
    //-----------------------------------------------------
    ESP_LOGI(TAG, "Init ADC unit=%d, channel=%d", unit, _channel);
    adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = unit,
    };

    err = adc_oneshot_new_unit(
        &unit_config,
        &_adc_handle);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Cannot initialize ADC unit, err=%d", err);
        return err;
    }

    //-----------------------------------------------------
    //  Configure ADC channel.
    //-----------------------------------------------------
    adc_oneshot_chan_cfg_t channel_config = {
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    err = adc_oneshot_config_channel(
        _adc_handle,
        _channel,
        &channel_config);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Cannot configure ADC channel, err=%d", err);
        return err;
    }

    //-----------------------------------------------------
    // Initialize ADC calibration
    //-----------------------------------------------------
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    adc_cali_curve_fitting_config_t cali_config = {
        .unit_id = unit,
        .chan = _channel,
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    err = adc_cali_create_scheme_curve_fitting(
        &cali_config,
        &_cali_handle);

#elif ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    adc_cali_line_fitting_config_t cali_config = {
        .unit_id = unit,
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    err = adc_cali_create_scheme_line_fitting(
        &cali_config,
        &_cali_handle);

#else
    err = ESP_ERR_NOT_SUPPORTED;
#endif

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Cannot initialize ADC calibration, err=%d", err);
        return err;
    }

    _initialized = true;

    return ESP_OK;
}

//=============================================================================
//  Read the one single analog input (not averaged)
//  Return as 0...3300 [mV]
//
//  NOTE: this value is noisy, better use readAveraged()
//=============================================================================
int AnalogInputHandler::readSingle(void) {
    if (!_initialized) {
        return (-1);
    }

    int raw = 0;
    int calibrated = 0;

    esp_err_t err = adc_oneshot_read(
        _adc_handle,
        _channel,
        &raw);

    if (err != ESP_OK) {
        return (-1);
    }

    err = adc_cali_raw_to_voltage(
        _cali_handle,
        raw,
        &calibrated);

    if (err != ESP_OK) {
        return (-1);
    }

    return (calibrated);
}

//=============================================================================
//  Read the averaged analog input (using exponential moving average)
//  Return as 0...3300 [mV]
//
//  NOTE: call regulary to maintain the moving average accuracy
//=============================================================================
int AnalogInputHandler::readAveraged(void) {
    int singleValue = 0;

    singleValue = readSingle(); // 0...3300 (mV)
    if (singleValue < 0) {
        return (-1);
    }

    // 32 bit unsigned is easily large enough to max 3300 (12 bits) + 4x shift (_averagedValue << 4)
    _averagedValue = ((_averagedValue << 4) - _averagedValue + singleValue) >> 4;

    return (_averagedValue);
}
