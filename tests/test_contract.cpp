// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_contract.cpp
 * @brief Promises about every call at once: the order of errors, the zero value of a failed call,
 * the life after a failure, the defaults, `noexcept` and no heap, and the equations checked in
 * ohms and in degrees without an ADC step in between.
 */
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

#include "mock_ntc_thermistor.hpp"
#include "ntc_thermistor.hpp"
#include "ntc_thermistor_presets.hpp"
#include "test_harness.hpp"

namespace {

using ntc_thermistor::Config;
using ntc_thermistor::Error;
using ntc_thermistor::TablePoint;
using ntc_thermistor::Topology;
using ntc_thermistor_test::BiasPort;
using ntc_thermistor_test::Divider;
using ntc_thermistor_test::HeapCalls;
using ntc_thermistor_test::Op;
using ntc_thermistor_test::Part;
using ntc_thermistor_test::Real;
using Sensor = ntc_thermistor::NtcThermistor<BiasPort>;

/// Two samples, 10 us apart, 100 us after the switch-on, at most 50 codes apart.
Config TwoSamples() {
  Config c{};
  c.curve = ntc_thermistor::presets::kGeneric10kB3950;
  c.min_temperature_mc = -40'000;
  c.max_temperature_mc = 125'000;
  c.sample_count = 2;
  c.sample_delay_us = 10;
  c.settle_us = 100;
  c.max_spread_codes = 50;
  return c;
}

/// Set what the port returns from the next conversion on.
void Play(BiasPort& port, const std::vector<uint32_t>& codes) {
  port.state.codes = codes;
  port.state.next = 0;
}

/// `Read()` on `codes` returns `expected`; a failed one has a zero in every field.
void CheckRead(Sensor& sensor, BiasPort& port, const std::vector<uint32_t>& codes, Error expected) {
  Play(port, codes);
  const auto r = sensor.Read();
  CHECK_EQ(r.error, expected);
  if (expected != Error::Ok) {
    CHECK_EQ(r.value.temperature_mc, 0);
    CHECK_EQ(r.value.resistance_ohm, 0U);
    CHECK_EQ(r.value.code, 0U);
    CHECK_EQ(r.value.uncertainty_mc, 0U);
  }
}

/// `ReadResistance()` on `codes` returns `expected`, with a zero when it failed.
void CheckResistance(Sensor& sensor, BiasPort& port, const std::vector<uint32_t>& codes,
                     Error expected) {
  Play(port, codes);
  const auto r = sensor.ReadResistance();
  CHECK_EQ(r.error, expected);
  CHECK(r.ok() || (r.value == 0U));
}

// Verifies: REQ-NTC-005, REQ-NTC-026, REQ-NTC-033
TEST_CASE("Before the start every read is NotInitialized with a zero value and no port call") {
  BiasPort port;
  Sensor sensor(port, TwoSamples());
  CheckRead(sensor, port, {2048}, Error::NotInitialized);
  CheckResistance(sensor, port, {2048}, Error::NotInitialized);
  const auto raw = sensor.ReadRawCode();
  CHECK_EQ(raw.error, Error::NotInitialized);
  CHECK_EQ(raw.value, 0U);
  CHECK_EQ(sensor.GetLastCode(), 0U);
  CHECK(port.state.log.empty());
  CHECK(!sensor.IsInitialized());
}

// Verifies: REQ-NTC-003, REQ-NTC-006, REQ-NTC-025
TEST_CASE("A start that fails at either step is Bus, and the next one repeats both steps") {
  BiasPort port;
  Sensor sensor(port, TwoSamples());
  port.state.init_ok = false;
  CHECK_EQ(sensor.EnsureInitialized().error, Error::Bus);
  REQUIRE(port.state.log.size() == 1U);
  CHECK(port.state.log[0].op == Op::Init); // the divider is not touched without an ADC
  port.state.init_ok = true;
  port.state.bias_off_ok = false;
  CHECK_EQ(sensor.EnsureInitialized().error, Error::Bus);
  CHECK(!sensor.IsInitialized());
  CHECK_EQ(sensor.Read().error, Error::NotInitialized);
  port.state.bias_off_ok = true;
  port.state.log.clear();
  CHECK(sensor.EnsureInitialized().ok());
  REQUIRE(port.state.log.size() == 2U);
  CHECK(port.state.log[0].op == Op::Init);
  CHECK(port.state.log[1].op == Op::BiasOff);
}

// Verifies: REQ-NTC-002, REQ-NTC-022, REQ-NTC-023, REQ-NTC-026, REQ-NTC-027, REQ-NTC-031
TEST_CASE("Every read error comes with a zero value, and the next read works") {
  BiasPort port;
  Sensor sensor(port, TwoSamples());
  REQUIRE(sensor.EnsureInitialized().ok());
  struct Case {
    std::vector<uint32_t> codes;
    Error read;
    Error resistance; ///< No curve and no window: a range error of Read() is a resistance here.
  };
  const std::vector<Case> cases = {{{2048, 4096}, Error::CodeOutOfScale, Error::CodeOutOfScale},
                                   {{2048, 2099}, Error::Unstable, Error::Unstable},
                                   {{4095, 4095}, Error::OpenCircuit, Error::OpenCircuit},
                                   {{0, 0}, Error::ShortCircuit, Error::ShortCircuit},
                                   {{4060, 4060}, Error::BelowRange, Error::Ok},
                                   {{60, 60}, Error::AboveRange, Error::Ok}};
  for (const Case& k : cases) {
    CheckRead(sensor, port, k.codes, k.read);
    CHECK(port.state.log.back().op == Op::BiasOff);
    CheckResistance(sensor, port, k.codes, k.resistance);
    CHECK(sensor.IsInitialized());
    CheckRead(sensor, port, {2048, 2048}, Error::Ok);
  }
  port.state.fail_read_at = port.state.reads + 1; // the second conversion, after a good one
  CheckRead(sensor, port, {2048}, Error::Bus);
  port.state.fail_read_at = port.state.reads;
  CheckResistance(sensor, port, {2048}, Error::Bus);
  CheckRead(sensor, port, {2048}, Error::Ok);
  REQUIRE(sensor.ReadRawCode().ok()); // 2048: an earlier value the failure must not repeat
  port.state.fail_read_at = port.state.reads;
  const auto raw = sensor.ReadRawCode();
  CHECK_EQ(raw.error, Error::Bus);
  CHECK_EQ(raw.value, 0U);
  Play(port, {5000});
  const auto high = sensor.ReadRawCode();
  CHECK_EQ(high.error, Error::CodeOutOfScale);
  CHECK_EQ(high.value, 0U);
}

// Verifies: REQ-NTC-008, REQ-NTC-022, REQ-NTC-024, REQ-NTC-025
TEST_CASE("When more than one error applies, the documented first one is returned") {
  BiasPort port;
  Config c = TwoSamples();
  Sensor sensor(port, c);
  REQUIRE(sensor.EnsureInitialized().ok());
  // At the conversion that has it: a code out of scale, then a failure, and the other way round.
  port.state.fail_read_at = port.state.reads + 1;
  CheckRead(sensor, port, {4096}, Error::CodeOutOfScale);
  port.state.fail_read_at = port.state.reads;
  CheckRead(sensor, port, {4096}, Error::Bus);
  port.state.fail_read_at = -1;
  CheckRead(sensor, port, {0, 4096}, Error::CodeOutOfScale); // before the spread and the rail
  CheckRead(sensor, port, {2048, 4095}, Error::Unstable);    // before the rail
  CheckRead(sensor, port, {4060, 4095}, Error::OpenCircuit); // before the range of the mean
  // The switch-off fails as well: the errors of the samples come first, Bus before the mean's.
  port.state.bias_off_ok = false;
  CheckRead(sensor, port, {2048, 4096}, Error::CodeOutOfScale);
  CheckRead(sensor, port, {2048, 2099}, Error::Unstable);
  CheckRead(sensor, port, {4095, 4095}, Error::OpenCircuit);
  CheckRead(sensor, port, {4060, 4060}, Error::Bus);
  CheckRead(sensor, port, {2048, 2048}, Error::Bus);
  CheckResistance(sensor, port, {2048, 2048}, Error::Bus);
  c.sample_count = 1;
  REQUIRE(sensor.SetConfig(c).ok());
  CheckRead(sensor, port, {4095}, Error::Bus); // one sample is its own mean
  const auto raw = sensor.ReadRawCode();
  CHECK_EQ(raw.error, Error::Bus);
  CHECK_EQ(raw.value, 0U);
  CHECK(port.state.log.back().op == Op::BiasOff); // still the last thing the driver tried
}

// Verifies: REQ-NTC-032
TEST_CASE("ReadRawCode returns a code at a rail, even with averaging and a spread limit set") {
  BiasPort port;
  Sensor sensor(port, TwoSamples());
  REQUIRE(sensor.EnsureInitialized().ok());
  for (const uint32_t code : {0U, 1U, 4094U, 4095U}) {
    Play(port, {code});
    const int before = port.state.reads;
    const auto raw = sensor.ReadRawCode();
    CHECK(raw.ok());
    CHECK_EQ(raw.value, code);
    CHECK_EQ(port.state.reads, before + 1);
  }
}

// Verifies: REQ-NTC-038
TEST_CASE("SetConfig makes no port call, and the next read uses all of the new configuration") {
  BiasPort port;
  Sensor sensor(port, TwoSamples());
  REQUIRE(sensor.EnsureInitialized().ok());
  port.state.log.clear();
  Config next = TwoSamples();
  next.adc_channel = 5;
  next.sample_count = 3;
  next.topology = Topology::NtcHighSide;
  CHECK(sensor.SetConfig(next).ok());
  next.series_ohm = 0;
  CHECK_EQ(sensor.SetConfig(next).error, Error::InvalidArgument);
  CHECK(port.state.log.empty());
  CheckRead(sensor, port, {1000}, Error::Ok);
  CHECK_EQ(port.state.Count(Op::Read), 3);
  CHECK_EQ(port.state.log[2].arg, 5U); // on, settle, then the first conversion
  CheckResistance(sensor, port, {1024}, Error::Ok);
  Play(port, {1024});
  CHECK_EQ(sensor.ReadResistance().value, 30'000U); // high side: 10 kOhm * (1 - 1/4) / (1/4)
}

// Verifies: REQ-NTC-010, REQ-NTC-029, REQ-NTC-030, REQ-NTC-042
TEST_CASE("Read gives what Convert gives for the mean of its samples, in every field") {
  BiasPort port;
  Config c = TwoSamples();
  c.curve.r_tol_ppm = 10'000;
  c.offset_mc = -1'234;
  Sensor sensor(port, c);
  REQUIRE(sensor.EnsureInitialized().ok());
  for (const uint32_t code : {400U, 1001U, 2047U, 3000U}) {
    Play(port, {code, code + 5U}); // the mean is code + 2.5, rounded up
    const auto got = sensor.Read();
    const auto want = ntc_thermistor::Convert(c, code + 3U);
    REQUIRE(got.ok() && want.ok());
    CHECK_EQ(got.value.temperature_mc, want.value.temperature_mc);
    CHECK_EQ(got.value.resistance_ohm, want.value.resistance_ohm);
    CHECK_EQ(got.value.code, code + 3U);
    CHECK_EQ(got.value.uncertainty_mc, want.value.uncertainty_mc);
    Play(port, {code, code + 5U});
    CHECK_EQ(sensor.ReadResistance().value, ntc_thermistor::ConvertResistance(c, code + 3U).value);
  }
}

// Verifies: REQ-NTC-011, REQ-NTC-012
TEST_CASE("The resistance is the divider's, to the ohm, on both sides and with two supplies") {
  struct Supplies {
    uint32_t supply_mv;
    uint32_t vref_mv;
  };
  for (const Supplies s : {Supplies{0, 0}, Supplies{3300, 4096}, Supplies{5000, 3300}}) {
    for (const Topology topology : {Topology::NtcLowSide, Topology::NtcHighSide}) {
      Divider d;
      d.topology = topology;
      d.supply_mv = s.supply_mv;
      d.vref_mv = s.vref_mv;
      const Config c = MakeConfig(ntc_thermistor_test::Parts()[0], d);
      int converted = 0;
      for (uint32_t code = 3; code < 4093U; code += 7U) {
        const auto r = ntc_thermistor::ConvertResistance(c, code);
        if (r.ok()) {
          const Real exact = ntc_thermistor_test::ResistanceOf(d, static_cast<Real>(code));
          CHECK(std::fabs(static_cast<Real>(r.value) - exact) <= 0.51L);
          ++converted;
        }
      }
      CHECK(converted > 400);
    }
  }
}

// Verifies: REQ-NTC-014
TEST_CASE("Beta mode follows the equation to 5 mK over -40 to 150 degC") {
  for (const Part& p : ntc_thermistor_test::Parts()) {
    if (p.table_mode) {
      continue;
    }
    ntc_thermistor::Curve curve{};
    curve.r0_ohm = static_cast<uint32_t>(std::lround(p.r0));
    curve.ref_temperature_mc = static_cast<int32_t>(std::lround(p.t0_c * 1000.0L));
    curve.b_kelvin = static_cast<uint32_t>(std::lround(p.beta));
    for (const Real t : ntc_thermistor_test::Sweep(-40.0L, 150.0L, 0.13L)) {
      const auto fine = static_cast<uint64_t>(std::llround(BetaR(p, t) * 256.0L));
      const auto got = ntc_thermistor::detail::CurveTemperature(curve, fine);
      const Real want = BetaT(p, static_cast<Real>(fine) / 256.0L);
      CHECK(got.ok());
      CHECK(std::fabs((static_cast<Real>(got.value) / 1000.0L) - want) <= 0.005L);
    }
  }
}

// Verifies: REQ-NTC-013
TEST_CASE("Between two rows the temperature is linear in ln R") {
  static constexpr TablePoint kRows[3] = {{40'000, 0}, {10'000, 20'000}, {2'500, 60'000}};
  ntc_thermistor::Curve curve{};
  curve.table = kRows;
  const auto at = [&curve](uint32_t ohms) {
    return ntc_thermistor::detail::CurveTemperature(curve, uint64_t{ohms} * 256U).value;
  };
  CHECK_EQ(at(40'000), 0);
  CHECK_EQ(at(20'000), 10'000); // the geometric mean of the rows is half-way
  CHECK_EQ(at(10'000), 20'000);
  CHECK_EQ(at(5'000), 40'000);
  CHECK_EQ(at(2'500), 60'000);
}

// Verifies: REQ-NTC-017
TEST_CASE("Beta mode: a resistance for which the equation gives no positive 1/T is AboveRange") {
  Config c = TwoSamples();
  c.curve.b_kelvin = ntc_thermistor::kMinBetaKelvin; // 1/T is zero at 350 ohm
  c.max_temperature_mc = 2'000'000'000;
  const auto r = ntc_thermistor::Convert(c, 100); // 250 ohm
  CHECK_EQ(r.error, Error::AboveRange);
  CHECK_EQ(r.value.temperature_mc, 0);
  CHECK(ntc_thermistor::Convert(c, 300).ok()); // 790 ohm: 1/T is small, but positive
}

// Verifies: REQ-NTC-017
TEST_CASE("A resistance beyond 32 bits is BelowRange, also where the equation has a temperature") {
  Config c{};
  c.curve.r0_ohm = ntc_thermistor::kMaxR0Ohm; // 10 MOhm: -42 degC at the 22.9 GOhm below
  c.curve.b_kelvin = ntc_thermistor::kMaxBetaKelvin;
  c.min_temperature_mc = -100'000;
  c.max_temperature_mc = 100'000;
  c.series_ohm = ntc_thermistor::kMaxSeriesOhm;
  c.open_margin_codes = 1; // so that 4093 is not at the rail
  REQUIRE(ntc_thermistor::Validate(c) == Error::Ok);
  const auto r = ntc_thermistor::Convert(c, 4093);
  CHECK_EQ(r.error, Error::BelowRange);
  CHECK_EQ(r.value.resistance_ohm, 0U);
  CHECK_EQ(ntc_thermistor::ConvertResistance(c, 4093).error, Error::BelowRange);
  CHECK(ntc_thermistor::Convert(c, 4000).ok()); // 0.7 GOhm fits
}

// Verifies: REQ-NTC-016, REQ-NTC-028, REQ-NTC-047
TEST_CASE("The offset saturates at the ends of the number range and never moves the window") {
  static constexpr int32_t kTop = std::numeric_limits<int32_t>::max();
  static constexpr TablePoint kRows[2] = {{20'000, 0}, {10'000, kTop}};
  Config c{};
  c.curve.table = kRows;
  c.offset_mc = 20'000;
  const auto r = ntc_thermistor::Convert(c, 2048); // 10 kOhm: the last row
  REQUIRE(r.ok());
  CHECK_EQ(r.value.temperature_mc, kTop);
  Config w = TwoSamples();
  w.max_temperature_mc = 24'999; // 25 degC is 1 mK above the window
  w.offset_mc = -20'000;
  CHECK_EQ(ntc_thermistor::Convert(w, 2048).error, Error::AboveRange);
  w.max_temperature_mc = 125'000;
  w.min_temperature_mc = 25'001;
  w.offset_mc = 20'000;
  CHECK_EQ(ntc_thermistor::Convert(w, 2048).error, Error::BelowRange);
}

// Verifies: REQ-NTC-029, REQ-NTC-047
TEST_CASE("The bound is the sum of its terms, and saturates when they do not fit") {
  Config c = TwoSamples();
  const auto bound = [&c] {
    return ntc_thermistor::Convert(c, 1000).value.uncertainty_mc; // 3230 ohm, 52.8 degC
  };
  const uint32_t code = bound();
  c.curve.r_tol_ppm = 10'000;
  const uint32_t r_term = bound() - code;
  c.curve.r_tol_ppm = 0;
  c.series_tol_ppm = 10'000;
  const uint32_t series_term = bound() - code;
  c.series_tol_ppm = 0;
  c.curve.b_tol_ppm = 10'000;
  const uint32_t b_term = bound() - code;
  CHECK((r_term > 255U) && (r_term < 285U)); // T^2 / B * 1 % = 269 mK
  CHECK_EQ(series_term, r_term);
  CHECK((b_term > 298U) && (b_term < 310U)); // T |T / T0 - 1| * 1 % = 304 mK
  c.curve.r_tol_ppm = 10'000;
  c.series_tol_ppm = 10'000;
  c.curve.curve_error_mc = 1'000;
  CHECK_EQ(bound(), code + r_term + series_term + b_term + 1'000U);

  static constexpr TablePoint kRows[2] = {{20'000, 0}, {10'000, 2'000'000'000}};
  Config wide{};
  wide.curve.table = kRows;
  wide.curve.r_tol_ppm = 500'000;
  wide.curve.b_tol_ppm = 500'000;
  wide.series_tol_ppm = 500'000;
  const auto r = ntc_thermistor::Convert(wide, 2100);
  REQUIRE(r.ok());
  CHECK_EQ(r.value.uncertainty_mc, std::numeric_limits<uint32_t>::max());
}

// Verifies: REQ-NTC-035
TEST_CASE("With a table, R0 and B are a description only: they change nothing") {
  Config c{};
  c.curve = ntc_thermistor::presets::kTdkNtcg163jf103ft1s;
  Config other = c;
  other.curve.r0_ohm = 47'000;
  other.curve.b_kelvin = 4'100;
  for (uint32_t code = 200; code < 3'800U; code += 400U) {
    const auto a = ntc_thermistor::Convert(c, code);
    const auto b = ntc_thermistor::Convert(other, code);
    REQUIRE(a.ok() && b.ok());
    CHECK_EQ(a.value.temperature_mc, b.value.temperature_mc);
    CHECK_EQ(a.value.uncertainty_mc, b.value.uncertainty_mc);
  }
}

// Verifies: REQ-NTC-034, REQ-NTC-036
TEST_CASE("A table of 1 or 257 rows, a rising resistance or a repeated temperature is refused") {
  std::vector<TablePoint> rows;
  for (uint32_t i = 0; i < 257U; ++i) {
    rows.push_back({1'000'000U - (i * 1'000U), static_cast<int32_t>(i) * 100});
  }
  const auto check = [&rows](std::size_t count) {
    Config c{};
    c.curve.table = std::span<const TablePoint>(rows.data(), count);
    return ntc_thermistor::Validate(c);
  };
  CHECK_EQ(check(1), Error::InvalidArgument);
  CHECK_EQ(check(2), Error::Ok);
  CHECK_EQ(check(256), Error::Ok);
  CHECK_EQ(check(257), Error::InvalidArgument);
  std::swap(rows[100].resistance_ohm, rows[101].resistance_ohm);
  CHECK_EQ(check(256), Error::InvalidArgument);
  std::swap(rows[100].resistance_ohm, rows[101].resistance_ohm);
  rows[255].temperature_mc = rows[254].temperature_mc;
  CHECK_EQ(check(256), Error::InvalidArgument);
  CHECK_EQ(check(255), Error::Ok);
}

// Verifies: REQ-NTC-040
TEST_CASE("Config{} holds the defaults of the Configuration page") {
  const Config c{};
  CHECK(c.curve.table.empty());
  CHECK_EQ(c.curve.r0_ohm, 0U);
  CHECK_EQ(c.curve.ref_temperature_mc, 25'000);
  CHECK_EQ(c.curve.b_kelvin, 0U);
  CHECK_EQ(c.curve.b_t2_mc, 85'000);
  CHECK_EQ(c.curve.r_tol_ppm, 0U);
  CHECK_EQ(c.curve.b_tol_ppm, 0U);
  CHECK((c.curve.sh_a_e15 == 0) && (c.curve.sh_b_e15 == 0) && (c.curve.sh_c_e15 == 0));
  CHECK_EQ(c.curve.curve_error_mc, 0U);
  CHECK_EQ(c.adc_channel, 0);
  CHECK_EQ(c.adc_bits, 12);
  CHECK(c.topology == Topology::NtcLowSide);
  CHECK_EQ(c.series_ohm, 10'000U);
  CHECK_EQ(c.series_tol_ppm, 0U);
  CHECK_EQ(c.adc_vref_mv, 0U);
  CHECK_EQ(c.divider_supply_mv, 0U);
  CHECK_EQ(c.open_margin_codes, 2U);
  CHECK_EQ(c.short_margin_codes, 2U);
  CHECK_EQ(c.sample_count, 1);
  CHECK_EQ(c.sample_delay_us, 0U);
  CHECK_EQ(c.settle_us, 0U);
  CHECK_EQ(c.max_spread_codes, 0U);
  CHECK_EQ(c.offset_mc, 0);
  CHECK_EQ(c.min_temperature_mc, ntc_thermistor::kNoMinTemperatureMc);
  CHECK_EQ(c.max_temperature_mc, ntc_thermistor::kNoMaxTemperatureMc);
  CHECK_EQ(ntc_thermistor::Validate(c), Error::InvalidArgument);
}

// Verifies: REQ-NTC-001, REQ-NTC-046
TEST_CASE("The constructor and every member function are noexcept") {
  CHECK((std::is_nothrow_constructible_v<Sensor, BiasPort&, const Config&>));
  CHECK(noexcept(std::declval<Sensor&>().EnsureInitialized()));
  CHECK(noexcept(std::declval<Sensor&>().Read()));
  CHECK(noexcept(std::declval<Sensor&>().ReadResistance()));
  CHECK(noexcept(std::declval<Sensor&>().ReadRawCode()));
  CHECK(noexcept(std::declval<Sensor&>().SetConfig(std::declval<const Config&>())));
  CHECK(noexcept(std::declval<const Sensor&>().IsInitialized()));
  CHECK(noexcept(std::declval<const Sensor&>().GetConfig()));
  CHECK(noexcept(std::declval<const Sensor&>().GetLastCode()));
}

/// A port that keeps no record, so that every allocation is the driver's.
class QuietPort : public ntc_thermistor::AdcInterface<QuietPort> {
public:
  uint32_t code = 2048;
  bool EnsureInitialized() noexcept {
    return true;
  }
  bool ReadRaw(uint8_t channel, uint32_t& out) noexcept {
    out = code + channel;
    return true;
  }
};

// Verifies: REQ-NTC-046
TEST_CASE("A whole life of the driver, errors included, makes no heap allocation") {
  const std::size_t before = HeapCalls();
  ::operator delete(::operator new(1)); // the counter works
  REQUIRE(HeapCalls() == before + 1U);
  Config c = TwoSamples();
  c.sample_delay_us = 0;
  c.settle_us = 0;
  QuietPort port;
  ntc_thermistor::NtcThermistor<QuietPort> sensor(port, c);
  CHECK(sensor.EnsureInitialized().ok());
  CHECK(sensor.Read().ok());
  CHECK(sensor.ReadResistance().ok());
  CHECK(sensor.ReadRawCode().ok());
  port.code = 4095;
  CHECK_EQ(sensor.Read().error, Error::OpenCircuit);
  c.curve = ntc_thermistor::presets::kTdkNtcg163jf103ft1s;
  CHECK(sensor.SetConfig(c).ok());
  port.code = 1000;
  CHECK(sensor.Read().ok());
  CHECK_EQ(HeapCalls(), before + 1U);
}

} // namespace
