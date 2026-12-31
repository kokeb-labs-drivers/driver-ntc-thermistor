// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file bench_test.hpp
 * @brief The bench test of docs/bench-rig.md: it runs the driver on a real thermistor and prints
 * one line per requirement that the rig can show.
 *
 * No ESP-IDF in here: everything it needs of the board is a `Board` (below), so
 * tests/bench_test_check.cpp runs the same steps on the host against a model of the rig and proves
 * that a good thermistor passes and a bad one fails.
 *
 * Output, one line per result:
 *
 *     BENCH <requirement> <PASS|FAIL|SKIP> <hw|mcu> <what was measured and the limit>
 *
 * `hw` is decided by a voltage, a resistance or a temperature of the rig. `mcu` is the driver's
 * logic run on the target, seen through its port calls; a failing port call is simulated there.
 *
 * `Board` has: `bool AdcUp()`, `bool Convert(uint8_t channel, uint32_t& mv)`, `bool Supply(bool
 * on)`, `void PullNode(bool low)`, `void DelayUs(uint32_t us)`, `int64_t NowUs()`, `std::size_t
 * FreeHeap()`, `void Print(const char* line)`, `Config Describe(const Config&, uint32_t
 * supply_mv)`, `bool Wire(BenchWiring wiring)` and `bool Ask(BenchQuestion question, int32_t&
 * answer)` (both false when the operator skips the step), and the constants `kNodeChannel`,
 * `kSupplyChannel` and `kAdcErrorMv`.
 */
#ifndef NTC_THERMISTOR_BENCH_TEST_HPP
#define NTC_THERMISTOR_BENCH_TEST_HPP

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "ntc_thermistor.hpp"

/// What is in the thermistor's place in the divider.
enum class BenchWiring : uint8_t { Thermistor, Nothing, Resistor };

/// What the operator measures and types in: ohms, or milli-degrees C for the temperatures.
enum class BenchQuestion : uint8_t { ResistorOhms, RoomTemperature, IceBath, WarmWater };

/// What the port recorded since `Clear()`, and the port failures to simulate.
struct BenchRecord {
  static constexpr std::size_t kMax = 16; ///< The most samples a read makes.
  std::array<uint32_t, kMax> codes{};
  int conversions = 0;
  int calls = 0;
  bool other_channel = false; ///< A conversion was not on the node's channel.
  bool last_was_off = false;  ///< The last bias call was a switch-off.
  int64_t on_us = -1;
  int64_t first_us = -1;
  int64_t last_us = -1;
  int64_t shortest_gap_us = INT64_MAX;
  // Simulated failures; `Clear()` keeps them.
  bool fail_start = false;  ///< The ADC bring-up reports a failure.
  int fail_conversion = -1; ///< Fail the conversion with this index.
  bool fail_on = false;     ///< The switch-on reports a failure.
  bool fail_off = false;    ///< The switch-off reports a failure; the pin is switched all the same.
  bool loose = false;       ///< Pull the node to ground for every second sample.

  void Clear() noexcept {
    const BenchRecord keep = *this;
    *this = BenchRecord{};
    fail_start = keep.fail_start;
    fail_conversion = keep.fail_conversion;
    fail_on = keep.fail_on;
    fail_off = keep.fail_off;
    loose = keep.loose;
  }
};

/// The driver's port on the board, recording every call.
template <typename Board>
class BenchPort : public ntc_thermistor::AdcInterface<BenchPort<Board>> {
public:
  BenchPort(Board& board, BenchRecord& record) noexcept : board_(board), record_(record) {}

  bool EnsureInitialized() noexcept {
    record_.calls++;
    return !record_.fail_start && board_.AdcUp();
  }
  bool ReadRaw(uint8_t channel, uint32_t& code) noexcept {
    const int64_t now = board_.NowUs();
    if (record_.last_us >= 0 && (now - record_.last_us) < record_.shortest_gap_us) {
      record_.shortest_gap_us = now - record_.last_us;
    }
    record_.first_us = (record_.first_us < 0) ? now : record_.first_us;
    record_.last_us = now;
    record_.calls++;
    record_.other_channel = record_.other_channel || (channel != Board::kNodeChannel);
    const int index = record_.conversions++;
    if (index == record_.fail_conversion || !board_.Convert(channel, code)) {
      return false;
    }
    if (static_cast<std::size_t>(index) < BenchRecord::kMax) {
      record_.codes.at(static_cast<std::size_t>(index)) = code;
    }
    return true;
  }
  void DelayUs(uint32_t us) noexcept {
    record_.calls++;
    if (record_.loose) {
      low_ = !low_;
      board_.PullNode(low_);
    }
    board_.DelayUs(us);
  }
  bool SetBias(bool on) noexcept {
    record_.calls++;
    record_.last_was_off = !on;
    record_.on_us = on ? board_.NowUs() : record_.on_us;
    const bool done = board_.Supply(on);
    return done && !(on ? record_.fail_on : record_.fail_off);
  }

private:
  Board& board_;
  BenchRecord& record_;
  bool low_ = false;
};

/// The steps. `Run()` returns the number of FAIL lines.
template <typename Board>
class BenchTest {
  using Config = ntc_thermistor::Config;
  using Error = ntc_thermistor::Error;
  using Port = BenchPort<Board>;
  using Sensor = ntc_thermistor::NtcThermistor<Port>;

public:
  /// `config` names the thermistor; the divider, the ADC and the sampling are the rig's.
  BenchTest(Board& board, const Config& config) noexcept : board_(board), config_(config) {
    config_.adc_channel = Board::kNodeChannel;
    config_.topology = ntc_thermistor::Topology::NtcLowSide;
    config_.series_ohm = 10'000;
    config_.series_tol_ppm = kSeriesTolPpm;
    config_.settle_us = 5'000;
    config_.sample_count = 16;
    config_.sample_delay_us = 200;
    config_.max_spread_codes = 100;
    config_.offset_mc = 0; // the part's own error is what is judged
    // A preset without tolerances gets those of the equipment table.
    config_.curve.r_tol_ppm =
        (config_.curve.r_tol_ppm == 0U) ? kPartTolPpm : config_.curve.r_tol_ppm;
    config_.curve.b_tol_ppm =
        (config_.curve.b_tol_ppm == 0U) ? kPartTolPpm : config_.curve.b_tol_ppm;
  }

  int Run() noexcept {
    if (!board_.AdcUp() || !board_.Supply(true)) {
      board_.Print("BENCH ABORT the board did not start");
      return ++failed_;
    }
    board_.PullNode(false);
    board_.DelayUs(kSupplyFallUs);
    supply_mv_ = PinMv(Board::kSupplyChannel);
    (void)board_.Supply(false);
    board_.DelayUs(kSupplyFallUs);
    config_ = board_.Describe(config_, supply_mv_);
    if (supply_mv_ < kLeastSupplyMv || ntc_thermistor::Validate(config_) != Error::Ok) {
      Line("BENCH ABORT supply node %lu mV (>= %lu), configuration %s", Uint(supply_mv_),
           Uint(kLeastSupplyMv), ntc_thermistor::ToString(ntc_thermistor::Validate(config_)));
      return ++failed_;
    }
    Line("BENCH SUPPLY %lu mV", Uint(supply_mv_));
    if (board_.Wire(BenchWiring::Thermistor)) {
      Starts();
      Readings();
      SimulatedFailures();
      Shorted();
      Temperatures();
    } else {
      Skip({"003", "005", "007", "008", "014", "019", "021", "023"}, "no thermistor wired");
    }
    Opened();
    KnownResistor();
    (void)board_.Supply(false);
    Line("BENCH END pass=%d fail=%d skip=%d", passed_, failed_, skipped_);
    return failed_;
  }

private:
  static constexpr uint32_t kSupplyFallUs = 100'000; ///< The supply node is low long before this.
  static constexpr uint32_t kSupplyOffMv = 200;      ///< Below this the divider is off.
  static constexpr uint32_t kLeastSupplyMv = 3'000;  ///< A 3.3 V pin with this light load.
  static constexpr uint32_t kSettledMv = 20;         ///< The node counts as settled within this.
  static constexpr uint32_t kSeriesTolPpm = 10'000;  ///< The series resistor, 1 %.
  static constexpr uint32_t kPartTolPpm = 10'000;    ///< The thermistor's R25 and B, 1 %.
  static constexpr double kMeterTol = 0.01;          ///< The ohmmeter, 1 %.
  static constexpr int32_t kReferenceErrorMc = 500;  ///< The reference thermometer's error.

  template <typename... Args>
  void Line(const char* format, Args... args) noexcept {
    std::array<char, 200> text{};
    (void)std::snprintf(text.data(), text.size(), format, args...);
    board_.Print(text.data());
  }

  /// One result line: `kind` is hw or mcu.
  template <typename... Args>
  void Result(const char* req, bool pass, const char* kind, const char* format,
              Args... args) noexcept {
    std::array<char, 150> detail{};
    (void)std::snprintf(detail.data(), detail.size(), format, args...);
    (pass ? passed_ : failed_)++;
    Line("BENCH REQ-NTC-%s %s %s %s", req, pass ? "PASS" : "FAIL", kind, detail.data());
  }

  template <std::size_t N>
  void Skip(const char* const (&reqs)[N], const char* why) noexcept {
    for (const char* req : reqs) {
      skipped_++;
      Line("BENCH REQ-NTC-%s SKIP hw %s: skipped by the operator", req, why);
    }
  }

  /// A voltage of the rig, read past the driver (mean of 16, after one dummy conversion).
  uint32_t PinMv(uint8_t channel) noexcept {
    uint32_t sum = 0;
    uint32_t mv = 0;
    (void)board_.Convert(channel, mv);
    for (int i = 0; i < 16; ++i) {
      sum += board_.Convert(channel, mv) ? mv : 0U;
    }
    return (sum + 8U) / 16U;
  }
  /// The divider's supply node, once it had time to fall.
  uint32_t SupplyAfterMv() noexcept {
    board_.DelayUs(kSupplyFallUs);
    return PinMv(Board::kSupplyChannel);
  }

  static long Int(int64_t v) noexcept {
    return static_cast<long>(v);
  }
  static unsigned long Uint(uint64_t v) noexcept {
    return static_cast<unsigned long>(v);
  }
  static const char* Name(Error error) noexcept {
    return ntc_thermistor::ToString(error);
  }
  static bool Zero(const ntc_thermistor::Reading& r) noexcept {
    return r.temperature_mc == 0 && r.resistance_ohm == 0U && r.code == 0U &&
           r.uncertainty_mc == 0U;
  }
  bool Started(Sensor& sensor) noexcept {
    const Error error = sensor.EnsureInitialized().error;
    if (error != Error::Ok) {
      Result("003", false, "hw", "the start says %s; steps left out", Name(error));
    }
    return error == Error::Ok;
  }

  // --- 1. The start
  // -------------------------------------------------------------------------------
  void Starts() noexcept {
    record_ = BenchRecord{};
    Port port(board_, record_);
    Sensor sensor(port, config_);
    Result("001", record_.calls == 0, "mcu", "constructor: %d port calls (0)", record_.calls);
    const bool silent = sensor.Read().error == Error::NotInitialized &&
                        sensor.ReadResistance().error == Error::NotInitialized &&
                        sensor.ReadRawCode().error == Error::NotInitialized && record_.calls == 0;
    const uint32_t before = SupplyAfterMv();
    Result("005", silent && before < kSupplyOffMv, "hw",
           "before the start: NotInitialized, supply node %lu mV (< %lu)", Uint(before),
           Uint(kSupplyOffMv));

    Config bad = config_;
    bad.series_ohm = 0;
    Sensor invalid(port, bad);
    const Error refused = invalid.EnsureInitialized().error;
    Result("002", refused == Error::InvalidArgument && record_.calls == 0, "mcu",
           "invalid configuration: %s, %d port calls (0)", Name(refused), record_.calls);

    record_.fail_start = true;
    const Error broken = sensor.EnsureInitialized().error;
    record_.fail_start = false;
    const bool stayed = !sensor.IsInitialized();
    (void)board_.Supply(true); // the start must switch it off
    const Error started = sensor.EnsureInitialized().error;
    const uint32_t off = SupplyAfterMv();
    Result("006", broken == Error::Bus && stayed && started == Error::Ok, "mcu",
           "the ADC start fails: %s, not initialised; the next start: %s", Name(broken),
           Name(started));
    Result("003", started == Error::Ok && off < kSupplyOffMv, "hw",
           "start with the divider on: %s, supply node %lu mV after it (< %lu)", Name(started),
           Uint(off), Uint(kSupplyOffMv));
    record_.Clear();
    const Error again = sensor.EnsureInitialized().error;
    Result("004", again == Error::Ok && record_.calls == 0, "mcu",
           "second start: %s, %d port calls (0)", Name(again), record_.calls);
  }

  // --- 2. A reading
  // -------------------------------------------------------------------------------
  void Readings() noexcept {
    record_ = BenchRecord{};
    Port port(board_, record_);
    Sensor sensor(port, config_);
    if (!Started(sensor)) {
      return;
    }
    SettleTime();
    const std::size_t heap = board_.FreeHeap();
    record_.Clear();
    const auto r = sensor.Read();
    const std::size_t heap_after = board_.FreeHeap();
    const uint32_t off = SupplyAfterMv();
    const int64_t waited = record_.first_us - record_.on_us;
    const int count = config_.sample_count;
    Result("007", r.ok() && waited >= config_.settle_us, "mcu",
           "a reading: %s, first conversion %ld us after the switch-on (>= %lu)", Name(r.error),
           Int(waited), Uint(config_.settle_us));
    Result("008", r.ok() && off < kSupplyOffMv, "hw", "after it: supply node %lu mV (< %lu)",
           Uint(off), Uint(kSupplyOffMv));
    Result("009",
           record_.conversions == count && !record_.other_channel &&
               record_.shortest_gap_us >= config_.sample_delay_us,
           "mcu", "%d conversions (%d) on one channel, at least %ld us apart (>= %lu)",
           record_.conversions, count, Int(record_.shortest_gap_us), Uint(config_.sample_delay_us));
    Result("046", heap_after == heap, "mcu", "free heap %lu bytes before a reading, %lu after",
           Uint(heap), Uint(heap_after));

    // The same reading worked out again in floating point, from the recorded conversions.
    double sum = 0.0;
    for (int i = 0; i < count; ++i) {
      sum += record_.codes.at(static_cast<std::size_t>(i));
    }
    const double mean = sum / count;
    Result("010", r.ok() && std::fabs(r.value.code - mean) <= 0.5, "mcu",
           "mean code %lu, from the conversions %.2f", Uint(r.value.code), mean);
    const double ohms = Ohms(r.value.code, supply_mv_, config_.series_ohm);
    Result("012", r.ok() && std::fabs(r.value.resistance_ohm - ohms) <= 0.51, "mcu",
           "%lu ohm at %lu mV of %lu mV, in floating point %.2f", Uint(r.value.resistance_ohm),
           Uint(r.value.code), Uint(supply_mv_), ohms);
    const auto pure = ntc_thermistor::Convert(config_, r.value.code);
    Result("042", r.ok() && pure.ok() && pure.value.temperature_mc == r.value.temperature_mc, "mcu",
           "Read %ld mC, Convert of its code %ld mC", Int(r.value.temperature_mc),
           Int(pure.value.temperature_mc));

    record_.Clear();
    const auto raw = sensor.ReadRawCode();
    Result("032", raw.ok() && record_.conversions == 1 && raw.value == record_.codes.at(0), "mcu",
           "ReadRawCode: %lu from %d conversion (1)", Uint(raw.value), record_.conversions);
    Result("033", sensor.GetLastCode() == raw.value, "mcu", "GetLastCode: %lu (%lu)",
           Uint(sensor.GetLastCode()), Uint(raw.value));
    OtherConfigurations(sensor, r.value.temperature_mc);
  }

  /// The time from the switch-on until the node stays within 20 mV of its final value.
  void SettleTime() noexcept {
    static constexpr std::size_t kPoints = 200;
    static std::array<uint32_t, kPoints> mv{};
    static std::array<int64_t, kPoints> at{};
    uint32_t dummy = 0;
    (void)board_.Convert(Board::kNodeChannel, dummy); // select the channel first
    const int64_t start = board_.NowUs();
    (void)board_.Supply(true);
    for (std::size_t i = 0; i < kPoints; ++i) {
      at.at(i) = board_.NowUs() - start;
      (void)board_.Convert(Board::kNodeChannel, mv.at(i));
      board_.DelayUs(50);
    }
    board_.DelayUs(kSupplyFallUs);
    const auto end = static_cast<int64_t>(PinMv(Board::kNodeChannel));
    int64_t settled = 0;
    for (std::size_t i = 0; i < kPoints; ++i) {
      if (std::llabs(static_cast<int64_t>(mv.at(i)) - end) > kSettledMv) {
        settled = (i + 1U < kPoints) ? at.at(i + 1U) : INT32_MAX;
      }
    }
    (void)board_.Supply(false);
    board_.DelayUs(kSupplyFallUs);
    Result("007", settled <= config_.settle_us, "hw",
           "the node is within %lu mV of %ld mV after %ld us (<= %lu)", Uint(kSettledMv), Int(end),
           Int(settled), Uint(config_.settle_us));
  }

  /// `SetConfig()` on the running driver: an offset, a window beside the reading, a wrong width.
  void OtherConfigurations(Sensor& sensor, int32_t now_mc) noexcept {
    Config c = config_;
    c.offset_mc = 5'000;
    record_.Clear();
    const bool taken = sensor.SetConfig(c).ok();
    Config bad = config_;
    bad.series_ohm = 0;
    const Error refused = sensor.SetConfig(bad).error;
    const int calls = record_.calls;
    const auto moved = sensor.Read();
    const long by = Int(int64_t{moved.value.temperature_mc} - now_mc);
    Result("038", taken && refused == Error::InvalidArgument && calls == 0 && moved.ok(), "mcu",
           "SetConfig: valid Ok, invalid %s, %d port calls (0)", Name(refused), calls);
    Result("028", moved.ok() && std::labs(by - 5'000) <= 1'000, "mcu",
           "offset_mc 5000: the reading moved by %ld mC (within 1000)", by);

    c = config_;
    c.min_temperature_mc = now_mc + 5'000;
    c.max_temperature_mc = now_mc + 10'000;
    (void)sensor.SetConfig(c);
    const Error below = sensor.Read().error;
    c.min_temperature_mc = now_mc - 10'000;
    c.max_temperature_mc = now_mc - 5'000;
    (void)sensor.SetConfig(c);
    const Error above = sensor.Read().error;
    Result("016", below == Error::BelowRange && above == Error::AboveRange, "mcu",
           "a window 5 degC above the reading: %s; 5 degC below: %s", Name(below), Name(above));

    c = config_;
    c.adc_bits = 8;
    c.open_margin_codes = 2;
    c.short_margin_codes = 2;
    (void)sensor.SetConfig(c);
    const Error wide = sensor.Read().error;
    Result("022", wide == Error::CodeOutOfScale, "mcu", "adc_bits 8 on a 12-bit port: %s",
           Name(wide));
  }

  // --- 3. Port failures, simulated
  // ----------------------------------------------------------------
  void SimulatedFailures() noexcept {
    record_ = BenchRecord{};
    Port port(board_, record_);
    Sensor sensor(port, config_);
    if (!Started(sensor)) {
      return;
    }
    record_.fail_conversion = 3;
    record_.Clear();
    const auto failed = sensor.Read();
    const int made = record_.conversions;
    record_.fail_conversion = -1;
    Result("025", failed.error == Error::Bus && made == 4, "mcu",
           "conversion 4 fails: %s after %d conversions (4)", Name(failed.error), made);
    Result("026", !failed.ok() && Zero(failed.value), "mcu", "its value: %ld mC, %lu ohm (0, 0)",
           Int(failed.value.temperature_mc), Uint(failed.value.resistance_ohm));
    const Error next = sensor.Read().error;
    Result("027", sensor.IsInitialized() && next == Error::Ok, "mcu", "the next reading: %s",
           Name(next));
    record_.fail_on = true;
    record_.Clear();
    const Error on = sensor.Read().error;
    record_.fail_on = false;
    const bool off_after_on = record_.last_was_off && record_.conversions == 0;
    const uint32_t node = SupplyAfterMv();
    Result("008", on == Error::Bus && off_after_on && node < kSupplyOffMv, "mcu",
           "the switch-on fails: %s, no conversion, supply node %lu mV (< %lu)", Name(on),
           Uint(node), Uint(kSupplyOffMv));
    record_.fail_off = true;
    const auto stuck = sensor.Read();
    record_.fail_off = false;
    Result("025", stuck.error == Error::Bus && Zero(stuck.value), "mcu",
           "the switch-off fails: %s, %ld mC (0)", Name(stuck.error),
           Int(stuck.value.temperature_mc));
  }

  // --- 4. Faults at the node
  // ----------------------------------------------------------------------
  /// `Read()` and `ReadResistance()` return `expected` and a zero, and the divider is off again.
  void Fault(const Config& config, const char* what, Error expected, const char* req) noexcept {
    Port port(board_, record_);
    Sensor sensor(port, config);
    if (!Started(sensor)) {
      return;
    }
    record_.Clear();
    const auto r = sensor.Read();
    const uint32_t first = record_.codes.at(0);
    const uint32_t second = record_.codes.at(1);
    const auto ohms = sensor.ReadResistance();
    const uint32_t off = SupplyAfterMv();
    Result(req, r.error == expected && Zero(r.value) && ohms.error == expected && ohms.value == 0U,
           "hw", "%s, node %lu and %lu mV: %s (%s)", what, Uint(first), Uint(second), Name(r.error),
           Name(expected));
    Result("008", off < kSupplyOffMv, "hw", "%s: after it the supply node is at %lu mV (< %lu)",
           what, Uint(off), Uint(kSupplyOffMv));
  }

  void Shorted() noexcept {
    record_ = BenchRecord{};
    board_.PullNode(true);
    Fault(config_, "node pulled to ground", Error::ShortCircuit, "019");
    board_.PullNode(false);
    record_.loose = true;
    Fault(config_, "every second sample pulled to ground", Error::Unstable, "023");
    Config unchecked = config_;
    unchecked.max_spread_codes = 0;
    Fault(unchecked, "the same without a spread limit", Error::ShortCircuit, "021");
    record_.loose = false;
    board_.PullNode(false);
  }

  void Opened() noexcept {
    if (!board_.Wire(BenchWiring::Nothing)) {
      Skip({"018", "020"}, "no thermistor");
      return;
    }
    record_ = BenchRecord{};
    Fault(config_, "no thermistor", Error::OpenCircuit, "018");
    // The ADC's full scale, 4096 mV, lies above the supply: only the supply's own rail finds it.
    const uint32_t top = (uint32_t{1} << config_.adc_bits) - config_.open_margin_codes;
    const uint32_t node = record_.codes.at(0);
    Result("020", record_.conversions > 0 && node < top, "hw",
           "found at the supply's rail: %lu mV, below the converter's own top at %lu", Uint(node),
           Uint(top));
  }

  // --- 5. Known values
  // ----------------------------------------------------------------------------
  /// The thermistor's resistance for a node voltage, in floating point.
  static double Ohms(double node_mv, double supply_mv, double series) noexcept {
    return series * node_mv / (supply_mv - node_mv);
  }

  void KnownResistor() noexcept {
    int32_t meter = 0;
    if (!board_.Wire(BenchWiring::Resistor) || !board_.Ask(BenchQuestion::ResistorOhms, meter)) {
      Skip({"011", "031"}, "known resistor");
      return;
    }
    record_ = BenchRecord{};
    Port port(board_, record_);
    Sensor sensor(port, config_);
    if (!Started(sensor)) {
      return;
    }
    const auto r = sensor.ReadResistance();
    // The node and the supply each off by the ADC's error, the series resistor and the meter by 1
    // %.
    const double e = Board::kAdcErrorMv;
    const double node = record_.codes.at(0);
    const double s = kSeriesTolPpm * 1e-6;
    const double low = Ohms(node - e, supply_mv_ + e, config_.series_ohm * (1.0 - s));
    const double high = Ohms(node + e, supply_mv_ - e, config_.series_ohm * (1.0 + s));
    const bool inside = r.ok() && node > e && (node + e) < (supply_mv_ - e) &&
                        meter * (1.0 + kMeterTol) >= low && meter * (1.0 - kMeterTol) <= high;
    Result("011", inside, "hw", "ReadResistance %lu ohm: true value %.0f to %.0f, meter %ld +-1 %%",
           Uint(r.value), low, high, Int(meter));
    // A resistance needs no temperature: the same value with a window that excludes it.
    Config c = config_;
    c.min_temperature_mc = 100'000;
    c.max_temperature_mc = 101'000;
    (void)sensor.SetConfig(c);
    const Error outside = sensor.Read().error;
    const auto still = sensor.ReadResistance();
    Result("031", outside != Error::Ok && still.ok(), "mcu",
           "a window of 100 to 101 degC: Read %s, ReadResistance %s", Name(outside),
           Name(still.error));
  }

  void Temperatures() noexcept {
    record_ = BenchRecord{};
    Port port(board_, record_);
    Sensor sensor(port, config_);
    if (!Started(sensor)) {
      return;
    }
    Temperature(sensor, BenchQuestion::RoomTemperature, "room");
    Temperature(sensor, BenchQuestion::IceBath, "ice bath");
    Temperature(sensor, BenchQuestion::WarmWater, "warm water");
  }

  /// How far the temperature moves when the node or the supply is off by the ADC's error; 0 when it
  /// cannot be worked out, which fails the step.
  int32_t AdcErrorMc(uint32_t code, int32_t at_mc) const noexcept {
    int32_t most[2] = {0, 0};
    const auto widen = [&](int which, const Config& c, uint32_t node) {
      const auto r = ntc_thermistor::Convert(c, node);
      const int32_t by = r.ok() ? std::abs(r.value.temperature_mc - at_mc) : 0;
      most[which] = (by > most[which]) ? by : most[which];
    };
    Config wide = config_;
    wide.min_temperature_mc = ntc_thermistor::kAbsoluteZeroMc + 1;
    wide.max_temperature_mc = 1'000'000;
    widen(0, wide, code + Board::kAdcErrorMv);
    widen(0, wide, code - Board::kAdcErrorMv);
    Config supply = wide;
    supply.divider_supply_mv = supply_mv_ + Board::kAdcErrorMv;
    widen(1, supply, code);
    supply.divider_supply_mv = supply_mv_ - Board::kAdcErrorMv;
    widen(1, supply, code);
    return most[0] + most[1];
  }

  void Temperature(Sensor& sensor, BenchQuestion question, const char* where) noexcept {
    int32_t reference = 0;
    const char* const req = config_.curve.table.empty() ? "014" : "013";
    if (!board_.Ask(question, reference)) {
      Skip({req}, where);
      return;
    }
    const auto r = sensor.Read();
    const int32_t adc = r.ok() ? AdcErrorMc(r.value.code, r.value.temperature_mc) : 0;
    const auto part = static_cast<int32_t>(r.value.uncertainty_mc);
    const int32_t limit = part + adc + kReferenceErrorMc;
    const int32_t error = r.value.temperature_mc - reference;
    Result(req, r.ok() && adc > 0 && std::abs(error) <= limit, "hw",
           "%s: %s %ld mC, reference %ld: %ld (within %ld: declared %ld, ADC %ld, reference %ld)",
           where, Name(r.error), Int(r.value.temperature_mc), Int(reference), Int(error),
           Int(limit), Int(part), Int(adc), Int(kReferenceErrorMc));
  }

  Board& board_;
  Config config_;
  BenchRecord record_{};
  uint32_t supply_mv_ = 0;
  int passed_ = 0;
  int failed_ = 0;
  int skipped_ = 0;
};

#endif // NTC_THERMISTOR_BENCH_TEST_HPP
