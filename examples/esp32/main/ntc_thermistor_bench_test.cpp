// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file ntc_thermistor_bench_test.cpp
 * @brief The bench test of docs/bench-rig.md on an ESP32-C6. The steps are in bench_test.hpp; this
 * file is the board: the pins, the ADC and the operator's keyboard.
 *
 * Not yet run on hardware.
 */
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "bench_test.hpp"
#include "esp32_ntc_thermistor_port.hpp"
#include "ntc_thermistor.hpp"
#include "ntc_thermistor_kconfig.hpp"

namespace {

/// The rig of docs/bench-rig.md. GPIO0 to GPIO3 are no strapping pins.
class EspBoard {
public:
  static constexpr uint8_t kNodeChannel = 0;   ///< GPIO0: the divider's node.
  static constexpr uint8_t kSupplyChannel = 2; ///< GPIO2: the divider's supply end.
  static constexpr int kSupplyPin = 3;         ///< GPIO3: powers the divider.
  static constexpr int kPullPin = 1;           ///< GPIO1: open drain, pulls the node to ground.
  static constexpr uint32_t kAdcErrorMv = Esp32NtcThermistorPort::kAdcErrorMv;

  bool AdcUp() noexcept {
    if (ready_) {
      return true;
    }
    gpio_config_t io{};
    io.pin_bit_mask = 1ULL << static_cast<unsigned>(kPullPin);
    io.mode = GPIO_MODE_OUTPUT_OD;
    ready_ = gpio_set_level(static_cast<gpio_num_t>(kPullPin), 1) == ESP_OK &&
             gpio_config(&io) == ESP_OK && port_.EnsureInitialized();
    return ready_;
  }
  bool Convert(uint8_t channel, uint32_t& mv) noexcept {
    return port_.ReadRaw(channel, mv);
  }
  bool Supply(bool on) noexcept {
    return port_.SetBias(on);
  }
  void PullNode(bool low) noexcept {
    (void)gpio_set_level(static_cast<gpio_num_t>(kPullPin), low ? 0U : 1U);
  }
  void DelayUs(uint32_t us) noexcept {
    if (us < 20'000U) {
      esp_rom_delay_us(us);
    } else {
      vTaskDelay(pdMS_TO_TICKS(us / 1000U) + 1U); // long waits leave the CPU to the idle task
    }
  }
  int64_t NowUs() noexcept {
    return esp_timer_get_time();
  }
  std::size_t FreeHeap() noexcept {
    return heap_caps_get_free_size(MALLOC_CAP_DEFAULT);
  }
  void Print(const char* line) noexcept {
    (void)std::printf("%s\n", line);
    (void)std::fflush(stdout);
  }
  static ntc_thermistor::Config Describe(const ntc_thermistor::Config& config,
                                         uint32_t supply_mv) noexcept {
    return Esp32NtcThermistorPort::Describe(config, supply_mv);
  }

  bool Wire(BenchWiring wiring) noexcept {
    const char* what = "";
    switch (wiring) {
    case BenchWiring::Thermistor:
      what = "Put the thermistor between the node and GND";
      break;
    case BenchWiring::Nothing:
      what = "Take the thermistor out: nothing between the node and GND";
      break;
    case BenchWiring::Resistor:
      what = "Put the known resistor in the thermistor's place";
      break;
    }
    (void)std::printf("\n>> %s, then press Enter (s = skip): ", what);
    std::array<char, 16> line{};
    return ReadLine(line);
  }

  bool Ask(BenchQuestion question, int32_t& answer) noexcept {
    const bool ohms = question == BenchQuestion::ResistorOhms;
    const char* what = "";
    switch (question) {
    case BenchQuestion::ResistorOhms:
      what = "Type the known resistor's value in ohms, as measured out of the circuit";
      break;
    case BenchQuestion::RoomTemperature:
      what = "Thermistor and reference side by side for 5 minutes; type the reference in C";
      break;
    case BenchQuestion::IceBath:
      what = "Both in the stirred ice bath for 5 minutes; type the reference in C";
      break;
    case BenchQuestion::WarmWater:
      what = "Both in the stirred warm water for 5 minutes; type the reference in C";
      break;
    }
    const float least = ohms ? 1.0F : -100.0F;
    const float most = ohms ? 1'000'000.0F : 200.0F;
    while (true) {
      (void)std::printf("\n>> %s (s = skip): ", what);
      std::array<char, 16> line{};
      if (!ReadLine(line)) {
        return false;
      }
      char* end = nullptr;
      const float value = std::strtof(line.data(), &end);
      if (end != line.data() && *end == '\0' && value >= least && value <= most) {
        answer = static_cast<int32_t>(std::lround(ohms ? value : value * 1000.0F));
        return true;
      }
    }
  }

private:
  /// One line from the console; false when it is "s".
  static bool ReadLine(std::array<char, 16>& line) noexcept {
    (void)std::fflush(stdout);
    std::size_t length = 0;
    while (true) {
      const int c = std::getchar();
      if (c == EOF) {
        std::clearerr(stdin);
        vTaskDelay(pdMS_TO_TICKS(20)); // the console does not block
      } else if (c == '\n' || c == '\r') {
        (void)std::printf("\n");
        return std::strcmp(line.data(), "s") != 0;
      } else if (length + 1U < line.size()) {
        line.at(length++) = static_cast<char>(c);
        (void)std::putchar(c);
        (void)std::fflush(stdout);
      }
    }
  }

  Esp32NtcThermistorPort port_{Esp32NtcThermistorPins{.bias_gpio = kSupplyPin}};
  bool ready_ = false;
};

} // namespace

extern "C" void app_main(void) {
  static EspBoard board;
  const ntc_thermistor::Config config = ntc_thermistor::KconfigDefaults(); // from menuconfig
  static BenchTest<EspBoard> bench(board, config);
  (void)std::printf("\nBENCH START driver=%s commit=%s r25=%lu b=%lu rows=%u target=%s idf=%s\n",
                    ntc_thermistor::GetDriverVersion(), esp_app_get_description()->version,
                    static_cast<unsigned long>(config.curve.r0_ohm),
                    static_cast<unsigned long>(config.curve.b_kelvin),
                    static_cast<unsigned>(config.curve.table.size()), CONFIG_IDF_TARGET,
                    esp_get_idf_version());
  (void)bench.Run();
}
