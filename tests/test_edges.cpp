// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_edges.cpp
 * @brief The edges of the arithmetic and of the limits: where a value saturates, where a code stops
 * being usable, and the last coefficient each rule accepts.
 */
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

#include "ntc_thermistor.hpp"
#include "ntc_thermistor_presets.hpp"
#include "test_harness.hpp"

namespace {

using ntc_thermistor::Config;
using ntc_thermistor::Error;
using ntc_thermistor::TablePoint;
using ntc_thermistor::Topology;
namespace detail = ntc_thermistor::detail;

constexpr uint64_t kMost = std::numeric_limits<uint64_t>::max();

Config Sh() {
  Config c;
  c.curve.sh_a_e15 = 876'763'300'000;
  c.curve.sh_b_e15 = 252'789'900'000;
  c.curve.sh_c_e15 = 190'668'100;
  c.min_temperature_mc = -40'000;
  c.max_temperature_mc = 150'000;
  return c;
}

constexpr std::array<TablePoint, 3> kTable = {{{30'000, 0}, {10'000, 25'000}, {3'000, 60'000}}};

Config Table() {
  Config c;
  c.curve.table = kTable;
  return c;
}

TEST_CASE("the saturating arithmetic keeps the last value that fits") {
  CHECK_EQ(detail::SatMul(3U, kMost / 3U), (kMost / 3U) * 3U);
  CHECK_EQ(detail::SatMul(3U, (kMost / 3U) + 1U), kMost);
  CHECK_EQ(detail::SatAdd(kMost - 5U, 5U), kMost);
  CHECK_EQ(detail::SatAdd(kMost - 5U, 4U), kMost - 1U);
  CHECK_EQ(detail::SatAdd(kMost - 5U, 6U), kMost);
  CHECK_EQ(detail::AbsDiff(-7, 5), 12U);
  CHECK_EQ(detail::AbsDiff(5, -7), 12U);
  CHECK_EQ(detail::ClampToInt32(-2'147'483'648LL), std::numeric_limits<int32_t>::min());
  CHECK_EQ(detail::ClampToInt32(2'147'483'647LL), std::numeric_limits<int32_t>::max());
  CHECK_EQ(detail::ClampToInt32(0), 0);
  CHECK_EQ(detail::DivRound(-7, 2), -4);
  CHECK_EQ(detail::DivRound(-6, 4), -2);
  CHECK_EQ(detail::DivRound(0, 3), 0);
}

TEST_CASE("ln in Q16 stays within one count from 1 to the largest input") {
  for (uint32_t bit = 0U; bit < 64U; ++bit) {
    for (const uint64_t extra : {uint64_t{0U}, (uint64_t{1U} << bit) / 3U}) {
      const uint64_t x = (uint64_t{1U} << bit) + extra;
      const double want = std::log(static_cast<double>(x)) * 65'536.0;
      CHECK(std::fabs(static_cast<double>(detail::Ln16(x)) - want) <= 1.5);
    }
  }
}

TEST_CASE("the highest code the node reaches follows the lower of reference and supply") {
  Config c;
  CHECK_EQ(detail::RailTop(c), 4095U);
  c.adc_vref_mv = 3300;
  c.divider_supply_mv = 3300;
  CHECK_EQ(detail::RailTop(c), 4095U);
  c.adc_vref_mv = 3300;
  c.divider_supply_mv = 1650;
  CHECK_EQ(detail::RailTop(c), 2047U);
  c.adc_vref_mv = 1650;
  c.divider_supply_mv = 3300;
  CHECK_EQ(detail::RailTop(c), 4095U);
  c.adc_vref_mv = 20'000;
  c.divider_supply_mv = 1;
  CHECK_EQ(detail::RailTop(c), 0U);
  CHECK(detail::Ratiometric(Config{}));
  c.adc_vref_mv = 0;
  CHECK(detail::Ratiometric(c));
}

TEST_CASE("the margins are codes at each rail and the first code inside is good") {
  Config c;
  c.open_margin_codes = 5;
  c.short_margin_codes = 3;
  CHECK(detail::ClassifyCode(c, 3U) == Error::ShortCircuit);
  CHECK(detail::ClassifyCode(c, 4U) == Error::Ok);
  CHECK(detail::ClassifyCode(c, 4089U) == Error::Ok);
  CHECK(detail::ClassifyCode(c, 4090U) == Error::OpenCircuit);
  CHECK(detail::ClassifyCode(c, 4096U) == Error::CodeOutOfScale);
  c.open_margin_codes = 4095U;
  CHECK(detail::ClassifyCode(c, 0U) == Error::OpenCircuit);
  CHECK(!detail::CodeUsable(c, 0U));
  CHECK(detail::CodeUsable(c, 1U));
  CHECK(detail::CodeUsable(c, 4095U));
  CHECK(!detail::CodeUsable(c, 4096U));
}

TEST_CASE("every row of a long table is found, and the ends are exact") {
  std::array<TablePoint, 256> rows{};
  for (uint32_t i = 0U; i < rows.size(); ++i) {
    rows[i] = {1'000'000U - (i * 3'000U), static_cast<int32_t>(i) * 500};
  }
  const std::span<const TablePoint> t{rows};
  for (std::size_t i = 0U; (i + 1U) < rows.size(); ++i) {
    CHECK_EQ(detail::FindSegment(t, detail::RowFine(rows[i])), i);
    CHECK_EQ(detail::FindSegment(t, detail::RowFine(rows[i]) - 1U), i);
    CHECK_EQ(detail::TableTemperature(t, detail::RowFine(rows[i])).value, rows[i].temperature_mc);
  }
  CHECK_EQ(detail::TableTemperature(t, detail::RowFine(rows.back())).value,
           rows.back().temperature_mc);
  CHECK(detail::TableTemperature(t, detail::RowFine(rows.front()) + 1U).error == Error::BelowRange);
  CHECK(detail::TableTemperature(t, detail::RowFine(rows.back()) - 1U).error == Error::AboveRange);
}

TEST_CASE("a bound clamps a resistance beyond a table to the table's end") {
  const Config c = Table();
  CHECK_EQ(detail::ClampedTemperature(c.curve, 1U), 60'000);
  CHECK_EQ(detail::ClampedTemperature(c.curve, kMost), 0);
  CHECK_EQ(detail::ResistanceTerm(c.curve, detail::RowFine(kTable[1]), 25'000, 0U), 0U);
  CHECK(detail::ResistanceTerm(c.curve, detail::RowFine(kTable[1]), 25'000, 1'000U) > 0U);
  // A tolerance of the whole value reaches both ends of the table.
  CHECK_EQ(detail::ResistanceTerm(c.curve, detail::RowFine(kTable[1]), 25'000, 10'000'000U),
           35'000U);
}

TEST_CASE("the Steinhart-Hart coefficients are accepted up to their stated bounds") {
  const auto valid = [](int64_t a, int64_t b, int64_t c) {
    Config config = Sh();
    config.curve.sh_a_e15 = a;
    config.curve.sh_b_e15 = b;
    config.curve.sh_c_e15 = c;
    return detail::ShValid(config);
  };
  constexpr int64_t kA = ntc_thermistor::kMaxShAE15;
  constexpr int64_t kB = ntc_thermistor::kMaxShBE15;
  constexpr int64_t kC = ntc_thermistor::kMaxShCE15;
  constexpr int64_t kUsualB = 252'789'900'000;
  CHECK(valid(kA, kUsualB, 0) && valid(-kA, kUsualB, 0));
  CHECK(!valid(kA + 1, kUsualB, 0) && !valid(-kA - 1, kUsualB, 0));
  CHECK(valid(0, kB, 0) && !valid(0, kB + 1, 0));
  CHECK(valid(0, 1, 0) && !valid(0, 0, 0));
  CHECK(valid(0, kB, kC) && !valid(0, kB, kC + 1));
  CHECK(!valid(0, kB, -kC - 1));
  // 1/T must still rise with ln R at the top of the resistance range: B + 3 C ln(R)^2 > 0.
  constexpr int64_t kSlope = 3 * detail::kShLnSquaredQ16;
  CHECK(valid(0, ((kSlope * 1000) / 65'536) + 1, -1000));
  CHECK(!valid(0, (kSlope * 1000) / 65'536, -1000));
}

TEST_CASE("an equation with no positive 1/T reports a temperature above range") {
  Config c = Sh();
  c.curve.sh_a_e15 = 0;
  CHECK(detail::ShTemperature(c.curve, 256U).error == Error::AboveRange);
  c.curve.sh_a_e15 = -1;
  CHECK(detail::ShTemperature(c.curve, 256U).error == Error::AboveRange);
  c.curve.sh_a_e15 = 1;
  CHECK(detail::ShTemperature(c.curve, 256U).error == Error::AboveRange);
  CHECK(detail::CurveTemperature(c.curve, 0U).error == Error::AboveRange);
}

} // namespace
