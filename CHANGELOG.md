# Changelog

All notable changes to this repository are listed here. Versions follow [Semantic Versioning](https://semver.org/).
Entries under **Breaking** need source changes in code that used the affected API; any of them calls for a major
version bump (a minor bump before 1.0).

## [Unreleased]

### Breaking

- A `SetBias()` or `DelayUs()` hook with the wrong parameters is a compile error. It was taken for a missing hook
  and never called. A port with such a member under a hook's name must correct its signature or rename it.

### Added

- First version: a generic driver for NTC thermistors read through a resistor divider into an ADC port.
  - `NtcThermistor<Port>` with `EnsureInitialized()`, `Read()`, `ReadResistance()`, `ReadRawCode()`, `GetLastCode()`,
    `SetConfig()` and `GetConfig()`; the port
    needs `EnsureInitialized()` and `ReadRaw()`, and may add `DelayUs()` and `SetBias()`.
  - Pure conversion functions with no port: `Convert()`, `ConvertResistance()`, `ToMilliKelvin()`,
    `ToMilliFahrenheit()`, `SelfHeatingMicrowatts()` and `Validate()`. All arithmetic is integer: no floating point, no
    libm.
  - A part is data: a `Curve` that is a table of 2 to 256 rows (interpolated linearly in ln R), Steinhart-Hart
    coefficients (`sh_a_e15`, `sh_b_e15`, `sh_c_e15`, Q16 integer maths, with a mandatory valid window) or R25 and B
    (beta mode, likewise). `tools/ntc_table.py` makes and checks a table from coefficients, R25 and B, or a vendor list.
    Two presets: a generic 10 kOhm / B 3950 class and a TDK table (R25, B and tolerances
    checked against the vendor's Rev.3 datasheet; the rows are not, as the sheet prints no table).
  - The bound `uncertainty_mc` is a bound on the declared tolerances: R, the series resistor, B (beta and table
    modes), `curve_error_mc` and one converter step.
  - Both divider topologies, ratiometric or with separate supply and reference, open and short margins, averaging with a
    spread check, an optional bias switch (waits are capped at 1 s), and `uncertainty_mc` on every reading. With a
    reference above the supply the fault margins count from the highest code the supply can produce.
  - Errors `OpenCircuit`, `ShortCircuit`, `BelowRange`, `AboveRange`, `Unstable` and `CodeOutOfScale`.
  - Host tests against an independent seven-part model, a fuzz target, compile-fail tests, a host example and an ESP-IDF
    example.
- Declares its hardware level in `driver.yml` (`hardware.level: H0`, host model only) and in the README badge; nothing
  in this driver is verified on a chip.

### Changed

- **plan-driver skill: the driver stands on its own.** The plan no longer surveys kb-core or proposes
  concepts to it; section 5 lists what the driver asks of its own port and board instead.
- Takes driver-template #45: `tools/preflight.sh --container` also runs the ESP32 example builds and the MISRA scan, and
  the host tests accept the GCC 10 floor.
- Builds and passes its tests with the declared compiler floor, GCC 10 and Clang 13 (`language.compilers`), as the
  weekly floor job checks.
- The `_u8`, `_u16` and `_u32` literal operators are `constexpr` instead of `consteval` on Clang 13 (Clang 13 leaves a
  consteval call in a template member unevaluated and then fails to link); a literal that does not fit is still a
  compile error where it is a constant expression, and traps where it is not. Other compilers are unchanged.
