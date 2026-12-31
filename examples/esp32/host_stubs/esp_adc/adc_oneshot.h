// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
#ifndef HOST_STUB_ESP_ADC_ADC_ONESHOT_H
#define HOST_STUB_ESP_ADC_ADC_ONESHOT_H

#include "adc_cali.h"
#include "driver/gpio.h"

enum adc_unit_t { ADC_UNIT_1 };
enum adc_atten_t { ADC_ATTEN_DB_12 };
enum adc_bitwidth_t { ADC_BITWIDTH_12 = 12 };
using adc_channel_t = int;
using adc_oneshot_unit_handle_t = void*;

struct adc_oneshot_unit_init_cfg_t {
  adc_unit_t unit_id;
};
struct adc_oneshot_chan_cfg_t {
  adc_atten_t atten;
  adc_bitwidth_t bitwidth;
};

/// The raw count of every read, in `kStubRawCount` when a test changes nothing.
inline constexpr int kStubRawCount = 750;
inline int g_stub_raw = kStubRawCount;
/// How many times a unit was created: a retried start-up must not create a second one.
inline int g_stub_units_created = 0;

inline esp_err_t adc_oneshot_new_unit(const adc_oneshot_unit_init_cfg_t* /*config*/,
                                      adc_oneshot_unit_handle_t* handle) {
  static int unit = 0;
  ++g_stub_units_created;
  *handle = &unit;
  return ESP_OK;
}
inline esp_err_t adc_oneshot_config_channel(adc_oneshot_unit_handle_t /*handle*/,
                                            adc_channel_t /*channel*/,
                                            const adc_oneshot_chan_cfg_t* /*config*/) {
  return ESP_OK;
}
inline esp_err_t adc_oneshot_read(adc_oneshot_unit_handle_t /*handle*/, adc_channel_t channel,
                                  int* raw) {
  g_stub_read_channel = channel;
  *raw = g_stub_raw;
  return ESP_OK;
}

#endif // HOST_STUB_ESP_ADC_ADC_ONESHOT_H
