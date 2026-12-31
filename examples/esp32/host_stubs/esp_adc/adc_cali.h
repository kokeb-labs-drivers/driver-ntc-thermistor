// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
#ifndef HOST_STUB_ESP_ADC_ADC_CALI_H
#define HOST_STUB_ESP_ADC_ADC_CALI_H

#include "driver/gpio.h"

/// A calibration, valid for the one channel it was made for.
struct StubCalibration {
  int channel = -1;
};
using adc_cali_handle_t = StubCalibration*;

/// The channel of the last conversion, and how often a count was converted with the calibration of
/// another channel.
inline int g_stub_read_channel = -1;
inline int g_stub_wrong_calibrations = 0;
/// Makes the calibration of a channel fail, as on a chip without calibration data.
inline bool g_stub_no_calibration = false;

/// The stub chip reads 1.25 counts per millivolt, so a raw count taken for millivolts is noticed.
inline esp_err_t adc_cali_raw_to_voltage(adc_cali_handle_t handle, int raw, int* voltage_mv) {
  if (handle == nullptr) {
    return ESP_FAIL;
  }
  g_stub_wrong_calibrations += (handle->channel == g_stub_read_channel) ? 0 : 1;
  *voltage_mv = (raw * 4) / 5;
  return ESP_OK;
}

#endif // HOST_STUB_ESP_ADC_ADC_CALI_H
