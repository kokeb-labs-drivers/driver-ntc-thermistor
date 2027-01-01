# Contract

What the NTC thermistor driver promises, what it needs, and the rules a caller follows.

The driver inherits the
[Kokeb Labs driver contract](https://github.com/kokeb-labs/.github/blob/main/standards/driver.md);
this page states only what is specific to it.

## Promises

Each promise is a requirement with the tests that verify it: [Verification](verification.md).

<!-- requirements: promises -->

**Start**

- Nothing reaches the port before `EnsureInitialized()`. It refuses an invalid configuration, or a port without a
  hook the configuration needs, with `InvalidArgument` and no port call. Until it has succeeded every read returns
  `NotInitialized`. A failed start can be repeated; after a successful one it returns `Ok` and does nothing.
  ([REQ-NTC-051](verification.md#req-ntc-051))

**Configuration**

- Only a valid configuration is ever used: every field within its documented limits, and one curve that is complete
  and unambiguous. `Validate()` and `SetConfig()` return `InvalidArgument` for any other, and the one in use stays.
  A constant configuration can be checked at compile time. ([REQ-NTC-052](verification.md#req-ntc-052))

**Reading**

- With a `SetBias()` hook the divider is powered only during a read: switched on, given at least `settle_us`,
  converted, then switched off, also when the read fails. A start leaves it off.
  ([REQ-NTC-053](verification.md#req-ntc-053))
- A reading is the rounded mean of exactly `sample_count` conversions of `adc_channel`, at least `sample_delay_us`
  apart. A code the ADC cannot have is `CodeOutOfScale`, and samples further apart than `max_spread_codes` are
  `Unstable`. ([REQ-NTC-054](verification.md#req-ntc-054))
- An open or a shorted thermistor is `OpenCircuit` or `ShortCircuit`, never a temperature: with the thermistor on
  either side of the divider, and with an ADC reference above the supply. The configured margins say how close to a
  rail counts. One sample of several is enough, unless the spread limit already made the reading `Unstable`.
  ([REQ-NTC-055](verification.md#req-ntc-055))
- The resistance is the one the divider equation gives for the code, rounded to an ohm, with the thermistor on
  either side and with a supply that differs from the ADC's reference. ([REQ-NTC-056](verification.md#req-ntc-056))
- The temperature follows the configured curve. A table is exact at its rows and linear in ln R between them. The
  beta equation (B from 3100 to 4250) and the Steinhart-Hart equation (the documented coefficients) are met within 5
  mK from -40 to +150 degrees Celsius. ([REQ-NTC-057](verification.md#req-ntc-057))
- A reading colder than the table or the configured window is `BelowRange`, a hotter one `AboveRange`, also when the
  resistance has no temperature at all. Nothing is extrapolated or clamped. `offset_mc` is added once, after this
  check. ([REQ-NTC-058](verification.md#req-ntc-058))
- `uncertainty_mc` is the linear sum of every tolerance the configuration declares (R, series resistor, B, curve)
  and one ADC code, and is at least 1. ([REQ-NTC-059](verification.md#req-ntc-059))
- A call that fails returns its error and a value of zero, never a partial or an earlier reading. A failed port call
  is `Bus` and is not retried. After a failed read the driver stays started, and the next read can succeed.
  ([REQ-NTC-060](verification.md#req-ntc-060))
- No accepted configuration and no code makes the integer arithmetic overflow. A sum or product that does not fit
  saturates. ([REQ-NTC-061](verification.md#req-ntc-061))

**Diagnostics**

- The steps of a reading can be seen on their own. `Read()` also returns the mean code and the resistance behind its
  temperature; `ReadResistance()` works without a curve's range, and `ReadRawCode()` and `GetLastCode()` also give a
  code at a rail. `Convert()` and `ConvertResistance()` give for a code what the reads give for it.
  ([REQ-NTC-062](verification.md#req-ntc-062))

**Presets**

- The TDK preset holds R25, B25/85, their tolerances and the temperature range of the vendor's datasheet, and its
  rows give that B within the datasheet's 1 %. The generic preset is 10 kOhm, B 3950.
  ([REQ-NTC-063](verification.md#req-ntc-063))

<!-- /requirements -->

## Details behind the promises

- **Which error wins** when more than one applies: a failed switch-on; a failed conversion or a code out of scale, at
  that conversion; `Unstable`; a rail among several samples (`OpenCircuit` when both rails were seen); a failed
  switch-off; the fault or the range of the mean.
- **One curve** is a table, Steinhart-Hart coefficients, or R0 and B. Coefficients together with another curve, or an
  equation without a window, are refused. With a table, R0 and B may be set and do not change the result.
- **A table** has 2 to 256 rows, its resistance strictly falling and its temperature strictly rising.
- **Limits without a number of their own.** A resistance beyond 32 bits is `BelowRange`; zero ohms, or a resistance for
  which the equation gives no positive `1/T`, is `AboveRange`. The ends of a table or window belong to the range.
- **Diagnostic reads.** `ReadResistance()` samples and checks the node as `Read()` does, with no curve and no window.
  `ReadRawCode()` makes one conversion; its only errors are `NotInitialized`, `Bus` and `CodeOutOfScale`.
  `GetLastCode()` is the last code the port gave, also one out of scale, and 0 before the first.

What every driver of the organisation does (a constructor that touches nothing, no heap or exceptions, a compile error
for a wrong port hook, named errors, a version) is the standard's promise, tested here and not listed as a requirement.

## Integration notes

These belong to the board or the product. The driver cannot keep them and only documents them:

- **Settling.** `settle_us` must be at least five time constants of the node, `(Rs || Rn) x C`, at the cold end.
- **ADC error.** It is not corrected and not part of `uncertainty_mc`. The fault margins must be larger than it.
- **Input range and source impedance.** The node stays inside the ADC's range, and the ADC accepts the divider's
  impedance.
- **A collapsed divider supply** reads as a short with the thermistor on the low side. Measure the supply if that
  matters.
- **A cut wire between the node and the ADC pin** floats and cannot be detected. Add a pull resistor at the pin.
- **Self-heating** is the board's: `SelfHeatingMicrowatts()` gives the power, the mounting gives the rise.
- **The declared part.** R, B, the series resistor and their tolerances describe what is fitted; the driver cannot
  check.

The numbers and the reasons are on [Hardware](hardware.md) and [Limitations](limitations.md).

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
