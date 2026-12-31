// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file esp32_port_check.cpp
 * @brief The ESP32 example port compiled on the host against stub ESP-IDF headers: it starts
 * without a bias pin, a failed start-up can be retried and configures the pin then, the divider is
 * powered only while it is read, and with the scale and margins of the example an open or shorted
 * thermistor is never a temperature.
 *
 * It guards the logic of the example (the bug it prevents: a retry that reports success without
 * having configured the pin). It does not test ESP-IDF.
 */
#include "esp32_ntc_thermistor_port.hpp"
#include "ntc_thermistor.hpp"
#include "ntc_thermistor_presets.hpp"
#include "test_harness.hpp"

using ntc_thermistor::Error;
using ntc_thermistor::Topology;

namespace {

/// What the stub ADC's count is in calibrated millivolts.
constexpr uint32_t kStubMv = 600;

ntc_thermistor::Config ExampleConfig() {
  ntc_thermistor::Config c;
  c.curve = ntc_thermistor::presets::kGeneric10kB3950;
  c.min_temperature_mc = -40'000;
  c.max_temperature_mc = 125'000;
  return c;
}

void ResetStubs() {
  g_stub_gpio_level = 0U;
  g_stub_gpio_configured = 0;
  g_stub_gpio_config_fails = false;
  g_stub_delay_us = 0U;
  g_stub_units_created = 0;
  g_stub_wrong_calibrations = 0;
  g_stub_no_calibration = false;
}

TEST_CASE("The ESP32 port with the default pins starts, reads, and settle_us only adds a wait") {
  ResetStubs();
  Esp32NtcThermistorPort port;
  ntc_thermistor::Config c = ExampleConfig();
  c.settle_us = 300;
  ntc_thermistor::NtcThermistor<Esp32NtcThermistorPort> sensor(port, c);
  REQUIRE(sensor.EnsureInitialized().ok());
  const auto r = sensor.Read();
  REQUIRE(r.ok());
  CHECK_EQ(r.value.code, kStubMv);
  CHECK_EQ(g_stub_delay_us, 300U);
  CHECK_EQ(g_stub_gpio_configured, 0);
}

TEST_CASE("With a bias pin the divider is configured off, powered while read, and off again") {
  ResetStubs();
  Esp32NtcThermistorPins pins;
  pins.bias_gpio = 4;
  Esp32NtcThermistorPort port(pins);
  ntc_thermistor::NtcThermistor<Esp32NtcThermistorPort> sensor(port, ExampleConfig());
  REQUIRE(sensor.EnsureInitialized().ok());
  CHECK_EQ(g_stub_gpio_configured, 1);
  CHECK_EQ(g_stub_gpio_level, 0U);
  REQUIRE(sensor.Read().ok());
  CHECK_EQ(g_stub_gpio_level, 0U); // off after the read
}

TEST_CASE("A failed start-up is retried: the pin is configured on the second call, not skipped") {
  ResetStubs();
  Esp32NtcThermistorPins pins;
  pins.bias_gpio = 4;
  Esp32NtcThermistorPort port(pins);
  ntc_thermistor::NtcThermistor<Esp32NtcThermistorPort> sensor(port, ExampleConfig());
  g_stub_gpio_config_fails = true;
  CHECK_EQ(sensor.EnsureInitialized().error, Error::Bus);
  CHECK_EQ(g_stub_gpio_configured, 0);
  g_stub_gpio_config_fails = false;
  REQUIRE(sensor.EnsureInitialized().ok());
  CHECK_EQ(g_stub_gpio_configured, 1); // configured now
  CHECK_EQ(g_stub_units_created, 1);   // the ADC unit of the first attempt is reused
  REQUIRE(sensor.Read().ok());
}

TEST_CASE("A code is one calibrated millivolt, and each channel uses its own calibration") {
  ResetStubs();
  Esp32NtcThermistorPort port;
  REQUIRE(port.EnsureInitialized());
  uint32_t code = 0;
  for (const uint8_t channel : {uint8_t{0}, uint8_t{2}, uint8_t{0}}) {
    REQUIRE(port.ReadRaw(channel, code));
    CHECK_EQ(code, kStubMv);
  }
  CHECK_EQ(g_stub_wrong_calibrations, 0);
}

TEST_CASE("Without a calibration the read fails; the scale is never guessed") {
  ResetStubs();
  g_stub_no_calibration = true;
  Esp32NtcThermistorPort port;
  ntc_thermistor::NtcThermistor<Esp32NtcThermistorPort> sensor(port, ExampleConfig());
  REQUIRE(sensor.EnsureInitialized().ok());
  CHECK_EQ(sensor.Read().error, Error::Bus);
  g_stub_no_calibration = false;
  CHECK(sensor.Read().ok());
}

/// The example's own configuration for each preset and side of the divider, supply `supply_mv`.
template <typename Check>
void ForEachExample(uint32_t supply_mv, Check check) {
  for (const ntc_thermistor::Curve& curve :
       {ntc_thermistor::presets::kGeneric10kB3950, ntc_thermistor::presets::kTdkNtcg163jf103ft1s}) {
    for (const Topology topology : {Topology::NtcLowSide, Topology::NtcHighSide}) {
      ntc_thermistor::Config c = ExampleConfig();
      c.curve = curve;
      c.topology = topology;
      check(Esp32NtcThermistorPort::Describe(c, supply_mv));
    }
  }
}

TEST_CASE("The example never reads an open or shorted thermistor as a temperature, whatever the "
          "ADC's 40 mV error and a supply 1.8 % low") {
  constexpr uint32_t kSupply = 3300;
  constexpr uint32_t kError = Esp32NtcThermistorPort::kAdcErrorMv;
  ForEachExample(kSupply, [](const ntc_thermistor::Config& c) {
    REQUIRE(ntc_thermistor::Validate(c) == Error::Ok);
    const bool low = c.topology == Topology::NtcLowSide;
    for (uint32_t mv = 0; mv <= kError; ++mv) { // the node at ground
      CHECK_EQ(ntc_thermistor::Convert(c, mv).error,
               low ? Error::ShortCircuit : Error::OpenCircuit);
    }
    for (uint32_t mv = kSupply - 60U - kError; mv <= kSupply + kError; ++mv) { // at the supply
      CHECK_EQ(ntc_thermistor::Convert(c, mv).error,
               low ? Error::OpenCircuit : Error::ShortCircuit);
    }
  });
}

TEST_CASE("The example reads 25 degC at half the supply, and -35 and 125 degC are inside its "
          "margins") {
  ForEachExample(3300, [](const ntc_thermistor::Config& c) {
    CHECK_EQ(ntc_thermistor::Convert(c, 1650).value.temperature_mc, 25'000);
    const auto low_side = [&c](uint32_t mv) {
      return ntc_thermistor::Convert(c, (c.topology == Topology::NtcLowSide) ? mv : (3300U - mv));
    };
    if (c.curve.table.empty()) {
      CHECK(low_side(3190).value.temperature_mc < -35'000);
      CHECK(low_side(116).value.temperature_mc > 124'000);
    } else {
      CHECK(low_side(3133).value.temperature_mc < -39'000); // the whole table
      CHECK(low_side(168).value.temperature_mc > 124'000);
    }
  });
}

} // namespace
