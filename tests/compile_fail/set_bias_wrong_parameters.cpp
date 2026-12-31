// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file set_bias_wrong_parameters.cpp
 * @brief Must NOT compile: a `SetBias` hook with the wrong parameters is a mistake, not "no hook"
 * (handbook KB-CPP20-007).
 *
 * EXPECT: SetBias hook must be
 */
// Verifies: REQ-NTC-045
#include <cstddef>
#include <cstdint>

#include "ntc_thermistor.hpp"
#include "ntc_thermistor_presets.hpp"

class WrongHookPort : public ntc_thermistor::AdcInterface<WrongHookPort> {
public:
  bool EnsureInitialized() noexcept {
    return true;
  }
  bool ReadRaw(uint8_t channel, uint32_t& code) noexcept {
    code = 0U;
    return channel == 0U;
  }
  void DelayUs(uint32_t us) noexcept {
    (void)us;
  }
  bool SetBias() noexcept {
    return true;
  }
};

int main() {
  WrongHookPort port;
  ntc_thermistor::Config c{};
  c.curve = ntc_thermistor::presets::kGeneric10kB3950;
  c.min_temperature_mc = -40'000;
  c.max_temperature_mc = 125'000;
  ntc_thermistor::NtcThermistor<WrongHookPort> sensor(port, c);
  return static_cast<int>(sensor.EnsureInitialized().error);
}
