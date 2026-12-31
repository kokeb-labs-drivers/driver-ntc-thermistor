// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file bench_test_check.cpp
 * @brief The bench test of the ESP32 example, run on the host against a model of the rig: a good
 * thermistor on a good rig gives no FAIL, and each thing that can be wrong with the thermistor or
 * the rig fails the requirements it should.
 *
 * This checks the bench, not the driver: a bench that passes whatever is on it proves nothing.
 */
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <set>
#include <string>
#include <string_view>

#include "bench_test.hpp"
#include "esp32_ntc_thermistor_port.hpp"
#include "ntc_thermistor_presets.hpp"
#include "test_harness.hpp"

namespace {

using ntc_thermistor::Config;

/// The rig in software: a supply pin, a series resistor, what is in the thermistor's place, a
/// capacitor at the node, and an ADC with an offset, a gain error and noise.
class ModelBoard {
public:
  static constexpr uint8_t kNodeChannel = 0;
  static constexpr uint8_t kSupplyChannel = 2;
  static constexpr uint32_t kAdcErrorMv = Esp32NtcThermistorPort::kAdcErrorMv;

  double r25 = 10'000.0;
  double b = 3'950.0;
  double series = 10'000.0;
  double supply_on_mv = 3'290.0;
  double tau_us = 500.0;          ///< 100 nF at the node.
  double offset_mv = 8.0;         ///< The ADC's error at the node.
  double supply_offset_mv = 8.0;  ///< The ADC's error at the supply.
  double gain = 1.0;              ///< The ADC's gain error.
  bool supply_stuck_on = false;   ///< The supply pin cannot switch the divider off.
  bool pull_wire_open = false;    ///< GPIO1 makes no contact with the node.
  bool never_unplugged = false;   ///< The operator leaves the thermistor in.
  int32_t reference_error_mc = 0; ///< What the reference thermometer adds.
  bool skip_everything = false;   ///< The operator skips each optional step.
  std::set<std::string> passed;   ///< Requirements with a PASS line.
  std::set<std::string> failed;   ///< Requirements with a FAIL line.
  std::set<std::string> skipped;  ///< Requirements with a SKIP line.
  std::string end;                ///< The last line.
  bool lines_ok = true;           ///< Every line is short plain text.

  bool AdcUp() {
    return true;
  }
  bool Convert(uint8_t channel, uint32_t& mv) {
    advance(40.0);
    noise_ = (noise_ * 1'103'515'245U) + 12'345U;
    const double wobble = static_cast<double>((noise_ >> 16U) % 7U) - 3.0;
    const double pin = (channel == kSupplyChannel) ? supplyMv() : node_mv_;
    const double read =
        (pin * gain) + ((channel == kSupplyChannel) ? supply_offset_mv : offset_mv) + wobble;
    mv = (read > 0.0) ? static_cast<uint32_t>(std::lround(read)) : 0U;
    return true;
  }
  bool Supply(bool on) {
    on_ = on || supply_stuck_on;
    return true;
  }
  void PullNode(bool low) {
    pulled_ = low && !pull_wire_open;
  }
  void DelayUs(uint32_t us) {
    advance(us);
  }
  [[nodiscard]] int64_t NowUs() const {
    return static_cast<int64_t>(time_us_);
  }
  std::size_t FreeHeap() {
    return 1000;
  }
  static Config Describe(const Config& config, uint32_t supply_mv) {
    return Esp32NtcThermistorPort::Describe(config, supply_mv);
  }
  bool Wire(BenchWiring wiring) {
    if (skip_everything && wiring != BenchWiring::Thermistor) {
      return false;
    }
    wiring_ = (never_unplugged && wiring == BenchWiring::Nothing) ? wiring_ : wiring;
    return true;
  }
  bool Ask(BenchQuestion question, int32_t& answer) {
    if (skip_everything) {
      return false;
    }
    switch (question) {
    case BenchQuestion::ResistorOhms:
      answer = 4'700;
      return true;
    case BenchQuestion::RoomTemperature:
      celsius_ = 23.0;
      break;
    case BenchQuestion::IceBath:
      celsius_ = 0.0;
      break;
    case BenchQuestion::WarmWater:
      celsius_ = 50.0;
      break;
    }
    answer = static_cast<int32_t>(celsius_ * 1000.0) + reference_error_mc;
    return true;
  }
  void Print(const char* line) {
    const std::string_view text(line);
    lines_ok = lines_ok && text.size() < 199U && text.starts_with("BENCH ");
    end = line;
    if (text.substr(6, 8) != "REQ-NTC-") {
      return;
    }
    const std::string req(text.substr(14, 3));
    const std::string_view verdict = text.substr(18, 4);
    if (verdict == "SKIP") {
      skipped.insert(req);
    } else {
      (verdict == "PASS" ? passed : failed).insert(req);
    }
  }

private:
  [[nodiscard]] double supplyMv() const {
    return on_ ? supply_on_mv : 0.0;
  }
  [[nodiscard]] double targetMv() const {
    if (pulled_) {
      return 0.0;
    }
    if (wiring_ == BenchWiring::Nothing) {
      return supplyMv();
    }
    const double kelvin = celsius_ + 273.15;
    const double r = (wiring_ == BenchWiring::Resistor)
                         ? 4'700.0
                         : r25 * std::exp(b * ((1.0 / kelvin) - (1.0 / 298.15)));
    return supplyMv() * r / (r + series);
  }
  void advance(double us) {
    time_us_ += us;
    const double tau = pulled_ ? 5.0 : tau_us; // the pin discharges the capacitor at once
    node_mv_ += (targetMv() - node_mv_) * (1.0 - std::exp(-us / tau));
  }

  BenchWiring wiring_ = BenchWiring::Thermistor;
  double celsius_ = 23.0;
  double node_mv_ = 0.0;
  double time_us_ = 0.0;
  bool on_ = false;
  bool pulled_ = false;
  uint32_t noise_ = 1;
};

Config Generic() {
  Config c{};
  c.curve = ntc_thermistor::presets::kGeneric10kB3950;
  c.min_temperature_mc = -40'000;
  c.max_temperature_mc = 125'000;
  return c;
}

void Run(ModelBoard& board, const Config& config = Generic()) {
  BenchTest<ModelBoard> bench(board, config);
  const int failures = bench.Run();
  CHECK_EQ(failures > 0, !board.failed.empty() || board.end.find("ABORT") != std::string::npos);
  CHECK(board.lines_ok);
}

/// Each of `reqs` has a FAIL line.
void CheckFailed(const ModelBoard& board, std::initializer_list<const char*> reqs) {
  for (const char* req : reqs) {
    CHECK_EQ(board.failed.count(req), 1U);
  }
}

} // namespace

TEST_CASE("Bench: a good thermistor on a good rig passes every step") {
  for (const bool table : {false, true}) {
    ModelBoard board;
    Config c = Generic();
    if (table) {
      c = Config{};
      c.curve = ntc_thermistor::presets::kTdkNtcg163jf103ft1s;
      board.b = 3'435.0;
    }
    Run(board, c);
    CHECK(board.failed.empty());
    CHECK(board.skipped.empty());
    std::set<std::string> all = {"001", "002", "003", "004", "005", "006", "007", "008",
                                 "009", "010", "011", "012", "016", "018", "019", "020",
                                 "021", "022", "023", "025", "026", "027", "028", "031",
                                 "032", "033", "038", "042", "046"};
    all.insert(table ? "013" : "014");
    CHECK(board.passed == all);
    CHECK(board.end.find("fail=0 skip=0") != std::string::npos);
  }
}

TEST_CASE("Bench: an ADC at the edge of its stated error still passes") {
  for (const double sign : {-1.0, 1.0}) { // the node and the supply wrong in opposite directions
    ModelBoard board;
    board.offset_mv = sign * 36.0;
    board.supply_offset_mv = sign * -36.0;
    Run(board);
    CHECK(board.failed.empty());
  }
}

TEST_CASE("Bench: a skipped step is a SKIP line, never a PASS") {
  ModelBoard board;
  board.skip_everything = true;
  Run(board);
  CHECK(board.failed.empty());
  for (const char* req : {"011", "014", "018", "020", "031"}) {
    CHECK_EQ(board.skipped.count(req), 1U);
    CHECK_EQ(board.passed.count(req), 0U);
  }
}

TEST_CASE("Bench: the wrong part or a reference that disagrees fails the temperature steps") {
  ModelBoard other; // a 10 kOhm part with a far lower B: right at 25 degC, wrong at the baths
  other.b = 3'100.0;
  Run(other);
  CheckFailed(other, {"014"});
  ModelBoard high; // a 15 kOhm part
  high.r25 = 15'000.0;
  Run(high);
  CheckFailed(high, {"014"});
  ModelBoard reference;
  reference.reference_error_mc = 6'000;
  Run(reference);
  CheckFailed(reference, {"014"});
}

TEST_CASE("Bench: a wrong series resistor or a bad ADC fails the known resistor") {
  ModelBoard series;
  series.series = 12'000.0;
  Run(series);
  CheckFailed(series, {"011", "014"});
  ModelBoard adc;
  adc.offset_mv = 250.0;
  adc.supply_offset_mv = 250.0;
  Run(adc);
  CheckFailed(adc, {"011"});
}

TEST_CASE("Bench: a large capacitor at the node fails the settling step") {
  ModelBoard board;
  board.tau_us = 5'000.0;
  Run(board);
  CheckFailed(board, {"007"});
}

TEST_CASE("Bench: a supply that does not switch off fails the switch-off steps") {
  ModelBoard board;
  board.supply_stuck_on = true;
  Run(board);
  CheckFailed(board, {"003", "005", "008"});
}

TEST_CASE("Bench: a fault that is not made fails its step") {
  ModelBoard pull;
  pull.pull_wire_open = true;
  Run(pull);
  CheckFailed(pull, {"019", "021", "023"});
  ModelBoard left;
  left.never_unplugged = true;
  Run(left);
  CheckFailed(left, {"018"});
}

TEST_CASE("Bench: no supply at all stops the test") {
  ModelBoard board;
  board.supply_on_mv = 0.0;
  Run(board);
  CHECK(board.end.find("ABORT") != std::string::npos);
  CHECK(board.passed.empty());
}
