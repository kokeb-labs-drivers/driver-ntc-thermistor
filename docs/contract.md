# Contract

What the NTC thermistor driver promises, what it needs, and the rules a caller follows.

The driver inherits the
[Kokeb Labs driver contract](https://github.com/kokeb-labs/.github/blob/main/standards/driver.md);
this page states only what is specific to it.

## Promises

Each promise is a requirement with the tests that verify it: [Verification](verification.md).

<!-- requirements: promises -->

**Start**

- The constructor is `noexcept`, stores the configuration, makes no port call and cannot fail.
  ([REQ-NTC-001](verification.md#req-ntc-001))
- `EnsureInitialized()` first checks the configuration and that the port has the hooks it needs. If not, it returns
  `InvalidArgument` with no port call. ([REQ-NTC-002](verification.md#req-ntc-002))
- `EnsureInitialized()` brings the ADC up, then switches the divider off when the port has `SetBias()`, in that
  order. ([REQ-NTC-003](verification.md#req-ntc-003))
- After a successful start, `EnsureInitialized()` returns `Ok` with no port call.
  ([REQ-NTC-004](verification.md#req-ntc-004))
- Before a successful start every read returns `NotInitialized` with no port call. No call starts the driver as a
  side effect. ([REQ-NTC-005](verification.md#req-ntc-005))
- A failed ADC bring-up or switch-off leaves the driver uninitialised. The next `EnsureInitialized()` starts again
  from the beginning. ([REQ-NTC-006](verification.md#req-ntc-006))

**Reading**

- With `SetBias()` a read switches the divider on, waits at least `settle_us`, converts, then switches it off, in
  that order. ([REQ-NTC-007](verification.md#req-ntc-007))
- The last bias call of every read is a switch-off, whatever the read returns. After a failed switch-on no
  conversion is made. ([REQ-NTC-008](verification.md#req-ntc-008))
- A read in which no conversion fails and no code is out of scale makes exactly `sample_count` conversions, all on
  `adc_channel`, with a wait of `sample_delay_us` between two of them. It stops at the first that fails or is out of
  scale. Nothing is retried. ([REQ-NTC-009](verification.md#req-ntc-009))
- The code of a reading is the mean of its samples, rounded to the nearest code, a half up.
  ([REQ-NTC-010](verification.md#req-ntc-010))
- The resistance is the one the divider equation gives for the code, `Rs r / (1 - r)` with the thermistor on the low
  side and `Rs (1 - r) / r` on the high side, rounded to an ohm. ([REQ-NTC-011](verification.md#req-ntc-011))
- With `adc_vref_mv` and `divider_supply_mv` set, `r` is `code / 2^adc_bits` times reference over supply. With both
  0 it is `code / 2^adc_bits`. ([REQ-NTC-012](verification.md#req-ntc-012))
- In table mode a row's resistance gives the row's temperature exactly, and a resistance between two rows is
  interpolated linearly in ln R. ([REQ-NTC-013](verification.md#req-ntc-013))
- In beta mode the temperature follows `1/T = 1/T0 + ln(R / R0) / B` within 5 mK from -40 to +150 degrees Celsius,
  for B from 3100 to 4250. ([REQ-NTC-014](verification.md#req-ntc-014))
- In Steinhart-Hart mode the temperature follows `1/T = A + B ln R + C (ln R)^3` within 5 mK from -40 to +150
  degrees Celsius, for the documented coefficients. ([REQ-NTC-015](verification.md#req-ntc-015))
- Nothing is extrapolated or clamped. Colder than the table or the window is `BelowRange`, hotter is `AboveRange`.
  The ends belong to the range. ([REQ-NTC-016](verification.md#req-ntc-016))
- A resistance that does not fit 32 bits is `BelowRange`. The temperature of zero ohms, or of a resistance for which
  the equation gives no positive `1/T`, is `AboveRange`. ([REQ-NTC-017](verification.md#req-ntc-017))
- A code within `open_margin_codes` of the open rail is `OpenCircuit`: the high rail with the thermistor on the low
  side, the low rail otherwise. ([REQ-NTC-018](verification.md#req-ntc-018))
- A code within `short_margin_codes` of the short rail is `ShortCircuit`: the low rail with the thermistor on the
  low side, the high rail otherwise. ([REQ-NTC-019](verification.md#req-ntc-019))
- With a reference above the divider's supply, the high rail is the highest code the supply can produce, not the
  converter's top code. ([REQ-NTC-020](verification.md#req-ntc-020))
- With more than one sample, a single sample at a rail makes the reading that fault, `OpenCircuit` when both rails
  were seen. It is never averaged. ([REQ-NTC-021](verification.md#req-ntc-021))
- A sample at or above 2^`adc_bits` is `CodeOutOfScale`. ([REQ-NTC-022](verification.md#req-ntc-022))
- Samples that differ by more than `max_spread_codes` are `Unstable`. With 0 the spread is not checked.
  ([REQ-NTC-023](verification.md#req-ntc-023))
- When more than one error applies, the first of these is returned: a failed switch-on; a failed conversion or a
  code out of scale, at that conversion; `Unstable`; a rail among several samples; a failed switch-off; the fault or
  the range of the mean. ([REQ-NTC-024](verification.md#req-ntc-024))
- A failed ADC bring-up, conversion or bias write is returned as `Bus`, unless an earlier error of the same read is
  returned. ([REQ-NTC-025](verification.md#req-ntc-025))
- A failed call returns the value zero, never a partial or an earlier reading.
  ([REQ-NTC-026](verification.md#req-ntc-026))
- A failed read does not uninitialise the driver. The next read can succeed.
  ([REQ-NTC-027](verification.md#req-ntc-027))
- `offset_mc` is added to the temperature after the range check. The sum saturates.
  ([REQ-NTC-028](verification.md#req-ntc-028))
- `uncertainty_mc` is the linear sum of the declared tolerances of R, the series resistor and B, `curve_error_mc`
  and one ADC code, at least 1. It saturates. A tolerance of 0 adds nothing.
  ([REQ-NTC-029](verification.md#req-ntc-029))
- `Read()` returns the temperature, the resistance, the mean code and the bound of the same samples.
  ([REQ-NTC-030](verification.md#req-ntc-030))
- `ReadResistance()` samples and checks the node as `Read()` does, but applies no curve and no window.
  ([REQ-NTC-031](verification.md#req-ntc-031))
- `ReadRawCode()` makes one conversion in the same bias sequence and returns its code, also one at a rail. Its only
  errors are `NotInitialized`, `Bus` and `CodeOutOfScale`. ([REQ-NTC-032](verification.md#req-ntc-032))
- `GetLastCode()` returns the last code the port gave in any read, also one out of scale, and 0 before the first. A
  failed conversion leaves it as it was. It makes no port call. ([REQ-NTC-033](verification.md#req-ntc-033))

**Configuration**

- `Validate()` accepts every field at its documented limits and returns `InvalidArgument` beyond them.
  ([REQ-NTC-034](verification.md#req-ntc-034))
- A configuration describes one curve: a table, Steinhart-Hart coefficients, or R0 and B. No curve, coefficients
  together with another curve, or an equation without a window is `InvalidArgument`. With a table, R0 and B do not
  change the result. ([REQ-NTC-035](verification.md#req-ntc-035))
- A table has 2 to 256 rows, its resistance strictly falling and its temperature strictly rising. Any other table is
  `InvalidArgument`. ([REQ-NTC-036](verification.md#req-ntc-036))
- A constant configuration can be checked at compile time, and an invalid one then does not compile.
  ([REQ-NTC-037](verification.md#req-ntc-037))
- `SetConfig()` makes no port call. A valid configuration is used by the next read. An invalid one returns
  `InvalidArgument` and the old one stays. ([REQ-NTC-038](verification.md#req-ntc-038))
- `KconfigDefaults()` returns the values set in menuconfig, and `Config{}` without Kconfig.
  ([REQ-NTC-039](verification.md#req-ntc-039))
- `Config{}` holds the defaults of the Configuration page and names no part, so it is refused.
  ([REQ-NTC-040](verification.md#req-ntc-040))
- The TDK preset holds R25, B25/85, their tolerances and the temperature range of the vendor's datasheet, and its
  rows give that B within the datasheet's 1 %. The generic preset is 10 kOhm, B 3950.
  ([REQ-NTC-041](verification.md#req-ntc-041))
- `Convert()` and `ConvertResistance()` check the configuration, then give for a code what `Read()` and
  `ReadResistance()` give for that mean. They keep no state. ([REQ-NTC-042](verification.md#req-ntc-042))
- `ToMilliKelvin()` adds 273.15 K, `ToMilliFahrenheit()` converts and rounds, and both saturate.
  `SelfHeatingMicrowatts()` returns `Vs^2 Rn / (Rs + Rn)^2`, or 0 when the supply is not declared.
  ([REQ-NTC-043](verification.md#req-ntc-043))
- A table made by `tools/ntc_table.py` from Steinhart-Hart coefficients passes `Validate()`, and `Convert()` on it
  follows the equation within 0.06 K, for the documented 5 degree table.
  ([REQ-NTC-044](verification.md#req-ntc-044))

**Port and build**

- A port that lacks a required hook, or has a hook with another signature or without `noexcept`, does not compile.
  ([REQ-NTC-045](verification.md#req-ntc-045))
- The driver uses no heap, exceptions or RTTI, and its constructor and member functions are `noexcept`.
  ([REQ-NTC-046](verification.md#req-ntc-046))
- No accepted configuration and no code makes the integer arithmetic overflow. A sum or product that does not fit
  saturates. ([REQ-NTC-047](verification.md#req-ntc-047))
- Each chip-specific error is returned by some call, and `Timeout`, `DeviceIdMismatch`, `Crc`, `Busy`, `DeviceFault`
  and `Unsupported` never are. ([REQ-NTC-048](verification.md#req-ntc-048))
- The version getters return the version of the build system. ([REQ-NTC-049](verification.md#req-ntc-049))
- `ToString()` returns each error's own name, and "Unknown" for a value that is no error.
  ([REQ-NTC-050](verification.md#req-ntc-050))

<!-- /requirements -->

## Depends on

| Dependency | Version | Why |
| --- | --- | --- |
| A C++20 compiler | GCC 10, Clang 13 or later | Concepts constrain the port |
| CMake | 3.16 or later | Generates `ntc_thermistor_version.h` |
| Your port | | The ADC, and optionally a delay and a GPIO that powers the divider |

There is no dependency on a math library, the C++ standard library's `<cmath>` or floating point.

## Threading

Not thread-safe; takes no lock. One owner task, or one mutex around every call.

## Errors

| `Error` | Value | Returned when |
| --- | --- | --- |
| `Ok` | 0 | The call succeeded |
| `NotInitialized` | 1 | Before `EnsureInitialized()` succeeded |
| `InvalidArgument` | 2 | The configuration is not valid |
| `Bus` | 3 | The ADC start, a conversion or the bias switch failed. No retry |
| `OpenCircuit` | 16 | The node, or one of several samples, is at the open rail |
| `ShortCircuit` | 17 | The node, or one of several samples, is at the short rail |
| `BelowRange` | 18 | Colder than the curve or the window; or a resistance beyond 32 bits |
| `AboveRange` | 19 | Hotter than the curve or the window; or a resistance of zero |
| `Unstable` | 20 | The samples disagree by more than `max_spread_codes` |
| `CodeOutOfScale` | 21 | A sample is at or above 2^`adc_bits` |

`Timeout`, `DeviceIdMismatch`, `Crc`, `Busy`, `DeviceFault` and `Unsupported` are never returned; a test checks that
every value above is returned by some call.

## Memory

No heap, exceptions, RTTI or static mutable state. The object holds a port reference and a `Config`. A table is not
copied: the span points at your array, which must outlive the driver.

## Platform

Platform-free; the ESP-IDF port in `examples/esp32` is an example.

## Deviations from the standard

None.
