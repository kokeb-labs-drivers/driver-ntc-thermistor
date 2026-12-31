// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_kconfig.cpp
 * @brief KconfigDefaults(): Config{} without Kconfig, the menuconfig values
 * with it (KCONFIG_SET).
 */
#include "ntc_thermistor_kconfig.hpp"
#include "test_harness.hpp"

#ifdef KCONFIG_SET
// Verifies: REQ-NTC-039
TEST_CASE("Kconfig values reach the Config") {
  constexpr ntc_thermistor::Config kCfg = ntc_thermistor::KconfigDefaults();
  CHECK_EQ(kCfg.adc_channel, 2);
  CHECK_EQ(kCfg.adc_bits, 10);
  CHECK_EQ(kCfg.series_ohm, 4700U);
  CHECK_EQ(kCfg.sample_count, 8);
  CHECK(kCfg.topology == ntc_thermistor::Topology::NtcHighSide);
  CHECK_EQ(kCfg.min_temperature_mc, -30'000);
  CHECK_EQ(kCfg.max_temperature_mc, 100'000);
  CHECK_EQ(kCfg.curve.r0_ohm, 4700U);
  CHECK_EQ(kCfg.curve.b_kelvin, 3977U);
  CHECK(kCfg.curve.table.empty());
  static_assert(ntc_thermistor::Validate(kCfg) == ntc_thermistor::Error::Ok);
}
#elif defined(KCONFIG_PRESET)
// Verifies: REQ-NTC-039
TEST_CASE("The menuconfig curve choice selects a preset") {
  constexpr ntc_thermistor::Config kCfg = ntc_thermistor::KconfigDefaults();
  CHECK_EQ(kCfg.curve.table.size(), 39U);
  CHECK_EQ(kCfg.adc_bits, 12);
  CHECK(ntc_thermistor::Validate(kCfg) == ntc_thermistor::Error::Ok);
}
#elif defined(KCONFIG_GENERIC)
// Verifies: REQ-NTC-039
TEST_CASE("The menuconfig default curve is the generic preset; it needs the window of the menu") {
  ntc_thermistor::Config cfg = ntc_thermistor::KconfigDefaults();
  CHECK_EQ(cfg.curve.r0_ohm, 10'000U);
  CHECK_EQ(cfg.curve.b_kelvin, 3'950U);
  CHECK(cfg.curve.table.empty());
  CHECK(ntc_thermistor::Validate(cfg) == ntc_thermistor::Error::InvalidArgument); // no window
  cfg.min_temperature_mc = -40'000;
  cfg.max_temperature_mc = 125'000;
  CHECK(ntc_thermistor::Validate(cfg) == ntc_thermistor::Error::Ok);
}
#else
// Verifies: REQ-NTC-039, REQ-NTC-040
TEST_CASE("Without Kconfig, KconfigDefaults() equals Config{}: no part, so it "
          "is refused") {
  constexpr ntc_thermistor::Config kCfg = ntc_thermistor::KconfigDefaults();
  constexpr ntc_thermistor::Config kDefault{};
  CHECK_EQ(kCfg.adc_channel, kDefault.adc_channel);
  CHECK_EQ(kCfg.adc_bits, kDefault.adc_bits);
  CHECK_EQ(kCfg.series_ohm, kDefault.series_ohm);
  CHECK_EQ(kCfg.sample_count, kDefault.sample_count);
  CHECK(kCfg.topology == kDefault.topology);
  CHECK_EQ(kCfg.min_temperature_mc, kDefault.min_temperature_mc);
  CHECK_EQ(kCfg.max_temperature_mc, kDefault.max_temperature_mc);
  CHECK(kCfg.curve.table.empty());
  CHECK(ntc_thermistor::Validate(kCfg) == ntc_thermistor::Error::InvalidArgument);
}
#endif
