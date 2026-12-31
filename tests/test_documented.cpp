// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_documented.cpp
 * @brief The ends of each configuration range, the sampling waits and spread limit, the rail of a
 * reference above the supply, and the saturating integer helpers.
 */
#include <cstdint>
#include <limits>

#include "mock_ntc_thermistor.hpp"
#include "ntc_thermistor.hpp"
#include "ntc_thermistor_presets.hpp"
#include "test_harness.hpp"

using ntc_thermistor::Config;
using ntc_thermistor::Error;
using ntc_thermistor::Validate;
using ntc_thermistor_test::DelayPort;
using ntc_thermistor_test::Op;
namespace detail = ntc_thermistor::detail;

namespace {

Config Table() {
  Config c{};
  c.curve = ntc_thermistor::presets::kTdkNtcg163jf103ft1s;
  return c;
}

/// `Table()` changed by `change` is accepted.
bool Accepts(void (*change)(Config&)) {
  Config c = Table();
  change(c);
  return Validate(c) == Error::Ok;
}

/// A separate reference and divider supply, both `mv`.
Config Separate(uint32_t vref_mv, uint32_t supply_mv) {
  Config c = Table();
  c.adc_vref_mv = vref_mv;
  c.divider_supply_mv = supply_mv;
  return c;
}

} // namespace

// Verifies: REQ-NTC-034
TEST_CASE("documented: divider and tolerance ranges include their ends") {
  CHECK(Accepts([](Config& c) { c.series_ohm = 1; }));
  CHECK(Accepts([](Config& c) { c.series_ohm = ntc_thermistor::kMaxSeriesOhm; }));
  CHECK(!Accepts([](Config& c) { c.series_ohm = 0; }));
  CHECK(!Accepts([](Config& c) { c.series_ohm = ntc_thermistor::kMaxSeriesOhm + 1U; }));
  CHECK(Accepts([](Config& c) { c.series_tol_ppm = ntc_thermistor::kMaxTolerancePpm; }));
  CHECK(!Accepts([](Config& c) { c.series_tol_ppm = ntc_thermistor::kMaxTolerancePpm + 1U; }));
  CHECK(Accepts([](Config& c) { c.curve.r_tol_ppm = ntc_thermistor::kMaxTolerancePpm; }));
  CHECK(Accepts([](Config& c) { c.curve.b_tol_ppm = ntc_thermistor::kMaxTolerancePpm; }));
  CHECK(Accepts([](Config& c) { c.curve.curve_error_mc = ntc_thermistor::kMaxCurveErrorMc; }));
  CHECK(
      !Accepts([](Config& c) { c.curve.curve_error_mc = ntc_thermistor::kMaxCurveErrorMc + 1U; }));
}

// Verifies: REQ-NTC-034
TEST_CASE("documented: a separate reference and supply are 1 to 20000 mV each") {
  CHECK(Validate(Separate(1, 1)) == Error::Ok);
  CHECK(Validate(Separate(ntc_thermistor::kMaxSupplyMv, ntc_thermistor::kMaxSupplyMv)) ==
        Error::Ok);
  CHECK(Validate(Separate(3300, 0)) == Error::InvalidArgument);
  CHECK(Validate(Separate(0, 3300)) == Error::InvalidArgument);
  CHECK(Validate(Separate(ntc_thermistor::kMaxSupplyMv + 1U, 3300)) == Error::InvalidArgument);
  CHECK(Validate(Separate(3300, ntc_thermistor::kMaxSupplyMv + 1U)) == Error::InvalidArgument);
}

// Verifies: REQ-NTC-020
TEST_CASE("documented: a reference above the supply lowers the highest reachable code") {
  // 3.3 V reference over a 1.65 V divider: the node cannot read above half scale.
  CHECK_EQ(detail::RailTop(Separate(3300, 1650)), 2047U);
  CHECK_EQ(detail::RailTop(Separate(1650, 3300)), 4095U);
  CHECK_EQ(detail::RailTop(Table()), 4095U);
}

// Verifies: REQ-NTC-009, REQ-NTC-023
TEST_CASE("documented: the spread limit is the largest accepted difference of the samples") {
  Config c = Table();
  c.sample_count = 3;
  c.sample_delay_us = 50;
  c.max_spread_codes = 4;
  DelayPort port;
  port.state.codes = {2000, 2004, 2002};
  ntc_thermistor::NtcThermistor<DelayPort> sensor(port, c);
  REQUIRE(sensor.EnsureInitialized().ok());
  CHECK(sensor.Read().ok());
  CHECK_EQ(port.state.Count(Op::Delay), 2); // between the samples, not after the last
  CHECK_EQ(port.state.WaitedUs(), 100U);
  port.state.codes = {2000, 2005, 2002};
  port.state.next = 0;
  CHECK(sensor.Read().error == Error::Unstable);
}

// Verifies: REQ-NTC-047
TEST_CASE("documented: signed and unsigned division round to the nearest") {
  CHECK_EQ(detail::DivRound(5, 2), 3);
  CHECK_EQ(detail::DivRound(-5, 2), -3); // halves go away from zero
  CHECK_EQ(detail::DivRound(4, 3), 1);
  CHECK_EQ(detail::DivRound(0, 3), 0);
  CHECK_EQ(detail::DivRoundU(5U, 2U), 3U);
  CHECK_EQ(detail::DivRoundU(4U, 3U), 1U);
  CHECK_EQ(detail::Ln16(0U), 0U);
  CHECK_EQ(detail::Ln16(1U), 0U);
}

// Verifies: REQ-NTC-047
TEST_CASE("documented: products, sums and differences saturate instead of wrapping") {
  constexpr uint64_t kMax = std::numeric_limits<uint64_t>::max();
  CHECK_EQ(detail::SatMul(kMax, 1U), kMax);
  CHECK_EQ(detail::SatMul(uint64_t{1} << 32U, uint64_t{1} << 32U), kMax);
  CHECK_EQ(detail::SatMul(0U, kMax), 0U);
  CHECK_EQ(detail::SatAdd(kMax - 1U, 1U), kMax);
  CHECK_EQ(detail::SatAdd(kMax, 1U), kMax);
  CHECK_EQ(detail::AbsDiff(-3, 4), 7U);
  CHECK_EQ(detail::AbsDiff(4, -3), 7U);
  CHECK_EQ(detail::ClampToInt32(int64_t{std::numeric_limits<int32_t>::max()} + 1),
           std::numeric_limits<int32_t>::max());
  CHECK_EQ(detail::ClampToInt32(int64_t{std::numeric_limits<int32_t>::min()} - 1),
           std::numeric_limits<int32_t>::min());
  CHECK_EQ(detail::ClampToInt32(-7), -7);
}
