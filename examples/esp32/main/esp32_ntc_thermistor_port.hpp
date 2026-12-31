// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file esp32_ntc_thermistor_port.hpp
 * @brief ESP-IDF port for the NTC thermistor driver: the one-shot ADC with curve-fitting
 * calibration, an optional GPIO that powers the divider, and esp_rom delays.
 */
#ifndef NTC_THERMISTOR_ESP32_NTC_THERMISTOR_PORT_HPP
#define NTC_THERMISTOR_ESP32_NTC_THERMISTOR_PORT_HPP

#include <cstdint>

#include "driver/gpio.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_rom_sys.h"

#include "ntc_thermistor.hpp"

/// Pins of the ESP-IDF port.
struct Esp32NtcThermistorPins {
  adc_unit_t unit = ADC_UNIT_1;
  int bias_gpio = -1; ///< A GPIO that powers the divider (it drives the supply
                      ///< side); -1 when it is always powered.
};

/**
 * @brief The ADC port: the divider node in calibrated millivolts, one code per millivolt.
 *
 * The ESP32 ADC is not ratiometric against the 3.3 V supply, and the scale of its raw count differs
 * from chip to chip. So the port returns the millivolts of the chip's own calibration as the code,
 * and `Describe()` tells the driver so. There is no fallback to a guessed scale: without a
 * calibration the read fails.
 *
 * Without a bias GPIO `SetBias()` does nothing and succeeds, so `settle_us` only adds a wait. A
 * failed `EnsureInitialized()` can be called again.
 */
class Esp32NtcThermistorPort : public ntc_thermistor::AdcInterface<Esp32NtcThermistorPort> {
public:
  /// One code is one millivolt: 12 bits over 4096 mV. The pin itself never exceeds the supply.
  static constexpr uint8_t kCodeBits = 12;
  static constexpr uint32_t kFullScaleMv = 4096;
  /// ESP32-C6 datasheet v1.6, Table 5-6: total error after calibration at 12 dB.
  static constexpr uint32_t kAdcErrorMv = 40;
  /// The supply rail counts as reached 100 mV below it: 40 mV of ADC error and 60 mV (1.8 % of
  /// 3.3 V) for a supply below the declared one. With less, an open thermistor can read as very
  /// cold.
  static constexpr uint32_t kSupplyMarginMv = 100;
  /// Ground counts as reached at 50 mV: more than the ADC's error, and below the node of a hot
  /// 10 kOhm part (about 115 mV at 125 degC).
  static constexpr uint32_t kGroundMarginMv = 50;

  explicit Esp32NtcThermistorPort(const Esp32NtcThermistorPins& pins = {}) noexcept : pins_(pins) {}

  /**
   * @brief `config` with the ADC fields and the fault margins this port needs.
   * @param config The thermistor, the divider and the sampling.
   * @param supply_mv The divider's supply. Measure it: an error of 1 % is about 0.5 degC at 25 degC
   * and more towards the ends.
   */
  static constexpr ntc_thermistor::Config Describe(ntc_thermistor::Config config,
                                                   uint32_t supply_mv) noexcept {
    const bool low_side = config.topology == ntc_thermistor::Topology::NtcLowSide;
    config.adc_bits = kCodeBits;
    config.adc_vref_mv = kFullScaleMv;
    config.divider_supply_mv = supply_mv;
    config.open_margin_codes = low_side ? kSupplyMarginMv : kGroundMarginMv;
    config.short_margin_codes = low_side ? kGroundMarginMv : kSupplyMarginMv;
    return config;
  }

  bool EnsureInitialized() noexcept {
    if (ready_) {
      return true;
    }
    if (adc_ == nullptr) {
      adc_oneshot_unit_init_cfg_t unit{};
      unit.unit_id = pins_.unit;
      if (adc_oneshot_new_unit(&unit, &adc_) != ESP_OK) {
        adc_ = nullptr;
        return false;
      }
    }
    if ((pins_.bias_gpio >= 0) && !configureBias()) {
      return false; // not ready: the next call configures the pin again
    }
    ready_ = true;
    return true;
  }

  bool ReadRaw(uint8_t channel, uint32_t& code) noexcept {
    const auto ch = static_cast<adc_channel_t>(channel);
    if (configured_ != static_cast<int>(channel) && !selectChannel(ch)) {
      return false;
    }
    int raw = 0;
    int mv = 0;
    if (adc_oneshot_read(adc_, ch, &raw) != ESP_OK ||
        adc_cali_raw_to_voltage(cali_, raw, &mv) != ESP_OK || mv < 0) {
      return false;
    }
    code = static_cast<uint32_t>(mv);
    return true;
  }

  void DelayUs(uint32_t us) noexcept {
    esp_rom_delay_us(us);
  }

  bool SetBias(bool on) noexcept {
    if (pins_.bias_gpio < 0) {
      return true; // no switch fitted: the divider is always powered, so on and
                   // off are no-ops
    }
    return gpio_set_level(static_cast<gpio_num_t>(pins_.bias_gpio), on ? 1U : 0U) == ESP_OK;
  }

private:
  /// The divider starts off: the level is set before the output is enabled.
  bool configureBias() noexcept {
    gpio_config_t io{};
    io.pin_bit_mask = 1ULL << static_cast<unsigned>(pins_.bias_gpio);
    io.mode = GPIO_MODE_OUTPUT;
    return (gpio_set_level(static_cast<gpio_num_t>(pins_.bias_gpio), 0) == ESP_OK) &&
           (gpio_config(&io) == ESP_OK);
  }

  /// Configure the channel and make its calibration (the ESP32-C6 corrects each channel on its
  /// own).
  bool selectChannel(adc_channel_t channel) noexcept {
    configured_ = -1;
    adc_oneshot_chan_cfg_t cfg{};
    cfg.atten = ADC_ATTEN_DB_12;
    cfg.bitwidth = ADC_BITWIDTH_12;
    if (adc_oneshot_config_channel(adc_, channel, &cfg) != ESP_OK) {
      return false;
    }
    if (cali_ != nullptr && adc_cali_delete_scheme_curve_fitting(cali_) != ESP_OK) {
      return false;
    }
    cali_ = nullptr;
    adc_cali_curve_fitting_config_t cali{};
    cali.unit_id = pins_.unit;
    cali.chan = channel;
    cali.atten = ADC_ATTEN_DB_12;
    cali.bitwidth = ADC_BITWIDTH_12;
    if (adc_cali_create_scheme_curve_fitting(&cali, &cali_) != ESP_OK) {
      cali_ = nullptr;
      return false;
    }
    configured_ = static_cast<int>(channel);
    return true;
  }

  Esp32NtcThermistorPins pins_;
  bool ready_ = false;
  adc_oneshot_unit_handle_t adc_ = nullptr;
  adc_cali_handle_t cali_ = nullptr;
  int configured_ = -1;
};

#endif // NTC_THERMISTOR_ESP32_NTC_THERMISTOR_PORT_HPP
