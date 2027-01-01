# Verification

**Requirements traced to host tests; not verified on hardware; not certified.**

Each requirement of this component, and the host tests that verify it. This page shows the links
only. The results are in the `traceability` artifact of each CI run, read from that run.

This page is generated from `docs/requirements.yml` and the tags in the tests; do not edit it.

| Count | |
| --- | --- |
| Requirements | 13 |
| Approved by a person | 0 of 13 |
| Safety requirements | 12 |
| With at least one linked test | 13 |
| Verified on hardware | 0 of 13 (not run) |

The hardware column says how a requirement can be shown there: `bench` by a measurement, `target` by the
driver's calls on the microcontroller (no statement about the chip), `none` not at all.

A link is a claim that the test proves the requirement; a reviewer decides whether it does. The host
tests run against a model written from the datasheet, so a pass says nothing about a real chip.

## Matrix

| Requirement | Linked tests | Hardware |
| --- | --- | --- |
| [REQ-NTC-051](#req-ntc-051) | 12 | bench: not run |
| [REQ-NTC-052](#req-ntc-052) | 15 | target: not run |
| [REQ-NTC-053](#req-ntc-053) | 9 | bench: not run |
| [REQ-NTC-054](#req-ntc-054) | 13 | bench: not run |
| [REQ-NTC-055](#req-ntc-055) | 8 | bench: not run |
| [REQ-NTC-056](#req-ntc-056) | 9 | bench: not run |
| [REQ-NTC-057](#req-ntc-057) | 15 | bench: not run |
| [REQ-NTC-058](#req-ntc-058) | 13 | target: not run |
| [REQ-NTC-059](#req-ntc-059) | 8 | none |
| [REQ-NTC-060](#req-ntc-060) | 10 | target: not run |
| [REQ-NTC-061](#req-ntc-061) | 9 | none |
| [REQ-NTC-062](#req-ntc-062) | 16 | target: not run |
| [REQ-NTC-063](#req-ntc-063) | 4 | none |

## Start

### REQ-NTC-051

Nothing reaches the port before `EnsureInitialized()`. It refuses an invalid configuration, or a port without a hook
the configuration needs, with `InvalidArgument` and no port call. Until it has succeeded every read returns
`NotInitialized`. A failed start can be repeated; after a successful one it returns `Ok` and does nothing.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)
- **Safety requirement.** If it fails: A temperature is taken from an ADC that was never set up, or with an
  unchecked configuration.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- A configuration that needs a hook the port lacks is InvalidArgument, before any I/O
  (`tests/test_ntc_thermistor.cpp`)
- A failed bias switch is Bus and leaves the divider off (`tests/test_bias.cpp`)
- A start that fails at either step is Bus, and the next one repeats both steps (`tests/test_contract.cpp`)
- An invalid configuration is InvalidArgument with no port call; a port failure is Bus
  (`tests/test_ntc_thermistor.cpp`)
- Before the start every read is NotInitialized with a zero value and no port call (`tests/test_contract.cpp`)
- EnsureInitialized brings the port up once, then returns Ok with no I/O (`tests/test_ntc_thermistor.cpp`)
- Every read error comes with a zero value, and the next read works (`tests/test_contract.cpp`)
- GetConfig returns the configuration in use (`tests/test_ntc_thermistor.cpp`)
- ReadRawCode is one conversion in the bias sequence, with no averaging (`tests/test_bias.cpp`)
- The constructor and every member function are noexcept (`tests/test_contract.cpp`)
- The constructor does no I/O; every call returns NotInitialized before the start (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

## Configuration

### REQ-NTC-052

Only a valid configuration is ever used: every field within its documented limits, and one curve that is complete
and unambiguous. `Validate()` and `SetConfig()` return `InvalidArgument` for any other, and the one in use stays. A
constant configuration can be checked at compile time.

- **Status:** proposed, version 1
- **Source:** Design decision (Configuration page)
- **Safety requirement.** If it fails: A wrong scale, limit or curve is used, and the temperature looks plausible.
- **Code:** `inc/ntc_thermistor_types.hpp`, `src/ntc_thermistor.ipp`

Tests:

- A table of 1 or 257 rows, a rising resistance or a repeated temperature is refused (`tests/test_contract.cpp`)
- A wait is capped: a 1 s wait is valid and a longer one is not (`tests/test_curves.cpp`)
- Config{} holds the defaults of the Configuration page (`tests/test_contract.cpp`)
- SetConfig makes no port call, and the next read uses all of the new configuration (`tests/test_contract.cpp`)
- SetConfig validates first and keeps the old configuration on failure (`tests/test_ntc_thermistor.cpp`)
- Steinhart-Hart mode: the coefficients, the window and the other fields are checked (`tests/test_curves.cpp`)
- Validate at run time: each rule of a table (`tests/test_contract.cpp`)
- Validate at run time: every field at its limit, and one step beyond it (`tests/test_contract.cpp`)
- Validate is the same at run time as in the static\_asserts above (`tests/test_ntc_thermistor.cpp`)
- With a table, R0 and B are a description only: they change nothing (`tests/test_contract.cpp`)
- Without Kconfig, KconfigDefaults() equals Config{}: no part, so it is refused (`tests/test_kconfig.cpp`)
- compile\_fail\_config\_out\_of\_range (`tests/compile_fail/config_out_of_range.cpp`)
- documented: a separate reference and supply are 1 to 20000 mV each (`tests/test_documented.cpp`)
- documented: divider and tolerance ranges include their ends (`tests/test_documented.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

## Reading

### REQ-NTC-053

With a `SetBias()` hook the divider is powered only during a read: switched on, given at least `settle_us`,
converted, then switched off, also when the read fails. A start leaves it off.

- **Status:** proposed, version 1
- **Source:** Design decision (Hardware page, The ADC input and Self-heating)
- **Safety requirement.** If it fails: A node that has not settled is used, or the divider stays powered and heats
  the thermistor.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- A failed bias switch is Bus and leaves the divider off (`tests/test_bias.cpp`)
- A start that fails at either step is Bus, and the next one repeats both steps (`tests/test_contract.cpp`)
- ReadRawCode reports a failed read and an out-of-scale code, and GetLastCode keeps it (`tests/test_bias.cpp`)
- ReadResistance uses the same bias sequence (`tests/test_bias.cpp`)
- Start-up switches the divider off; a read is on, settle, samples with delays, off (`tests/test_bias.cpp`)
- The divider is switched off after a failed read, a bad code, Unstable and a range error (`tests/test_bias.cpp`)
- When more than one error applies, the documented first one is returned (`tests/test_contract.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)
- settle\_us 0 waits nothing between the switch and the first sample (`tests/test_bias.cpp`)

### REQ-NTC-054

A reading is the rounded mean of exactly `sample_count` conversions of `adc_channel`, at least `sample_delay_us`
apart. A code the ADC cannot have is `CodeOutOfScale`, and samples further apart than `max_spread_codes` are
`Unstable`.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: Another channel, fewer samples or a disturbed node is averaged into a
  temperature.
- **Code:** `inc/ntc_thermistor_conversion.hpp`, `src/ntc_thermistor.ipp`

Tests:

- Codes at the rails: the exact fault for both topologies and several resolutions (`tests/test_ntc_thermistor.cpp`)
- Every read error comes with a zero value, and the next read works (`tests/test_contract.cpp`)
- Noisy samples average out (`tests/test_ntc_thermistor.cpp`)
- Read gives what Convert gives for the mean of its samples, in every field (`tests/test_contract.cpp`)
- ReadRawCode reports a failed read and an out-of-scale code, and GetLastCode keeps it (`tests/test_bias.cpp`)
- Samples are separated by sample\_delay\_us, n - 1 times, and every read uses the channel
  (`tests/test_ntc_thermistor.cpp`)
- The divider is switched off after a failed read, a bad code, Unstable and a range error (`tests/test_bias.cpp`)
- The first failed sample is Bus and no result; a sample at or above scale is CodeOutOfScale
  (`tests/test_ntc_thermistor.cpp`)
- The mean rounds to nearest, ties up, at every sample count (`tests/test_ntc_thermistor.cpp`)
- Unstable exactly above the spread; 0 turns the check off (`tests/test_ntc_thermistor.cpp`)
- When more than one error applies, the documented first one is returned (`tests/test_contract.cpp`)
- documented: the spread limit is the largest accepted difference of the samples (`tests/test_documented.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-055

An open or a shorted thermistor is `OpenCircuit` or `ShortCircuit`, never a temperature: with the thermistor on
either side of the divider, and with an ADC reference above the supply. The configured margins say how close to a
rail counts. One sample of several is enough, unless the spread limit already made the reading `Unstable`.

- **Status:** proposed, version 1
- **Source:** Voltage divider, V = Vs Rn / (Rs + Rn) (Conversion page); design decision (margins)
- **Safety requirement.** If it fails: A broken, missing or shorted thermistor reads as a very cold or a very hot
  one.
- **Code:** `inc/ntc_thermistor_conversion.hpp`, `src/ntc_thermistor.ipp`

Tests:

- A reference above the supply: a node the supply cannot reach is the high-rail fault
  (`tests/test_ntc_thermistor.cpp`)
- A reference above the supply: the open rail is the supply's, not the converter's (`tests/test_curves.cpp`)
- Codes at the rails: the exact fault for both topologies and several resolutions (`tests/test_ntc_thermistor.cpp`)
- Every code of a 12-bit and a 16-bit converter: zones in order, temperature monotone (`tests/test_model.cpp`)
- One sample at a rail is that rail's fault, never averaged into a temperature (`tests/test_ntc_thermistor.cpp`)
- The margins belong to the faults: they move the edges, a margin of 0 leaves only the rail
  (`tests/test_ntc_thermistor.cpp`)
- documented: a reference above the supply lowers the highest reachable code (`tests/test_documented.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-056

The resistance is the one the divider equation gives for the code, rounded to an ohm, with the thermistor on either
side and with a supply that differs from the ADC's reference.

- **Status:** proposed, version 1
- **Source:** Voltage divider, V = Vs Rn / (Rs + Rn) (Conversion page)
- **Safety requirement.** If it fails: The temperature is wrong and looks right.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- A part with no preset works with the driver unchanged (`tests/test_ntc_thermistor.cpp`)
- Convert follows the true curve of every part over its whole range, both topologies (`tests/test_model.cpp`)
- No wrap at the bounds: the 64-bit resistance equals a long-double check (`tests/test_model.cpp`)
- Reference invariance: scaling the supply and the reference together changes nothing (`tests/test_model.cpp`)
- Round trip: temperature to resistance to code to Convert, for 5000 random temperatures per part
  (`tests/test_model.cpp`)
- Separate supply and reference: 3.3 V on a 2.5 V reference, 5 V on a 3.3 V reference (`tests/test_model.cpp`)
- Symmetry: low-side code c and high-side code 2^bits - c give the same resistance within an ohm
  (`tests/test_model.cpp`)
- The resistance is the divider's, to the ohm, on both sides and with two supplies (`tests/test_contract.cpp`)
- With a series resistor equal to a row's resistance the result is the row, to the milli-degree
  (`tests/test_model.cpp`)

### REQ-NTC-057

The temperature follows the configured curve. A table is exact at its rows and linear in ln R between them. The beta
equation (B from 3100 to 4250) and the Steinhart-Hart equation (the documented coefficients) are met within 5 mK
from -40 to +150 degrees Celsius.

- **Status:** proposed, version 1
- **Source:** Table, beta and Steinhart-Hart equations (Conversion page); the 5 mK come from the integer arithmetic
- **Safety requirement.** If it fails: The temperature is wrong and looks right.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- A code at a row's resistance returns the row's temperature, within one code (`tests/test_model.cpp`)
- A part with no preset works with the driver unchanged (`tests/test_ntc_thermistor.cpp`)
- A table generated from a beta curve interpolates within 0.0013 step^2 + 0.003 K (`tests/test_model.cpp`)
- Beta mode and a table generated from the same beta curve agree within the interpolation bound
  (`tests/test_model.cpp`)
- Beta mode follows the equation to 5 mK over -40 to 150 degC (`tests/test_contract.cpp`)
- Between two rows the temperature is linear in ln R (`tests/test_contract.cpp`)
- Convert follows the true curve of every part over its whole range, both topologies (`tests/test_model.cpp`)
- Interpolation error is within the pinned bound for the table parts (P4, P5, P7) (`tests/test_model.cpp`)
- Round trip: temperature to resistance to code to Convert, for 5000 random temperatures per part
  (`tests/test_model.cpp`)
- Steinhart-Hart mode at the reference point and in the window (`tests/test_curves.cpp`)
- Steinhart-Hart mode follows the equation to 5 mK over -40 to 150 degC, both topologies (`tests/test_curves.cpp`)
- The TDK table part (P7) follows its monotone cubic between rows (`tests/test_model.cpp`)
- The interpolation tolerates rows whose logarithms agree: it returns the colder row
  (`tests/test_ntc_thermistor.cpp`)
- The table's ends: the end rows exactly, one ohm outside is out of range (`tests/test_ntc_thermistor.cpp`)
- With a series resistor equal to a row's resistance the result is the row, to the milli-degree
  (`tests/test_model.cpp`)

### REQ-NTC-058

A reading colder than the table or the configured window is `BelowRange`, a hotter one `AboveRange`, also when the
resistance has no temperature at all. Nothing is extrapolated or clamped. `offset_mc` is added once, after this
check.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: A temperature the part was never specified for looks valid.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- A resistance beyond 32 bits is BelowRange, also where the equation has a temperature (`tests/test_contract.cpp`)
- Beta mode: a resistance for which the equation gives no positive 1/T is AboveRange (`tests/test_contract.cpp`)
- Beta mode: a resistance of zero ohms and one beyond 32 bits are range errors (`tests/test_ntc_thermistor.cpp`)
- Every code of a 12-bit and a 16-bit converter: zones in order, temperature monotone (`tests/test_model.cpp`)
- No wrap at the bounds: the 64-bit resistance equals a long-double check (`tests/test_model.cpp`)
- Steinhart-Hart mode at the reference point and in the window (`tests/test_curves.cpp`)
- Steinhart-Hart mode: an inverse that is not positive is AboveRange, not a number (`tests/test_curves.cpp`)
- Table ends are hard edges: the cold row is the last good resistance (`tests/test_curves.cpp`)
- The guards of the arithmetic hold for values that no valid configuration gives (`tests/test_contract.cpp`)
- The offset saturates at the ends of the number range and never moves the window (`tests/test_contract.cpp`)
- The table's ends: the end rows exactly, one ohm outside is out of range (`tests/test_ntc_thermistor.cpp`)
- The window is inclusive at both ends, and the offset is added after it and saturates
  (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-059

`uncertainty_mc` is the linear sum of every tolerance the configuration declares (R, series resistor, B, curve) and
one ADC code, and is at least 1.

- **Status:** proposed, version 1
- **Source:** Design decision (Conversion page, Window, offset, bound)
- **Safety requirement.** If it fails: The caller trusts a temperature more than its declared tolerances allow.
- **Code:** `inc/ntc_thermistor_conversion.hpp`
- **Not shown on hardware:** the bound is a sum of declared numbers; its use is seen in REQ-NTC-057

Tests:

- A table's bound includes the tolerance of B: T |1/T - 1/T0| tol, at both ends (`tests/test_curves.cpp`)
- Declared tolerances raise the bound and it contains a perturbed part (`tests/test_ntc_thermistor.cpp`)
- Read gives what Convert gives for the mean of its samples, in every field (`tests/test_contract.cpp`)
- Steinhart-Hart mode: the bound has the resistance tolerance, the curve error and one code
  (`tests/test_curves.cpp`)
- The bound is not slack: it stays within 2x of the real worst case at the table's middle
  (`tests/test_ntc_thermistor.cpp`)
- The bound is the sum of its terms, and saturates when they do not fit (`tests/test_contract.cpp`)
- The uncertainty saturates and never wraps at the extremes (`tests/test_ntc_thermistor.cpp`)
- With no tolerance declared the uncertainty is one converter code (`tests/test_ntc_thermistor.cpp`)

### REQ-NTC-060

A call that fails returns its error and a value of zero, never a partial or an earlier reading. A failed port call
is `Bus` and is not retried. After a failed read the driver stays started, and the next read can succeed.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)
- **Safety requirement.** If it fails: A failed conversion, or a partial or old value, is used as a temperature.
- **Code:** `inc/ntc_thermistor_types.hpp`, `src/ntc_thermistor.ipp`

Tests:

- A failed bias switch is Bus and leaves the divider off (`tests/test_bias.cpp`)
- A start that fails at either step is Bus, and the next one repeats both steps (`tests/test_contract.cpp`)
- An invalid configuration is InvalidArgument with no port call; a port failure is Bus
  (`tests/test_ntc_thermistor.cpp`)
- Before the start every read is NotInitialized with a zero value and no port call (`tests/test_contract.cpp`)
- Every read error comes with a zero value, and the next read works (`tests/test_contract.cpp`)
- One sample at a rail is that rail's fault, never averaged into a temperature (`tests/test_ntc_thermistor.cpp`)
- Result carries a value or an error, and a failed result carries a zero value (`tests/test_errors.cpp`)
- The first failed sample is Bus and no result; a sample at or above scale is CodeOutOfScale
  (`tests/test_ntc_thermistor.cpp`)
- When more than one error applies, the documented first one is returned (`tests/test_contract.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-061

No accepted configuration and no code makes the integer arithmetic overflow. A sum or product that does not fit
saturates.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: A wrapped number is used as a temperature or as its bound.
- **Code:** `inc/ntc_thermistor_math.hpp`
- **Not shown on hardware:** the same integers give the same result anywhere; host tests and fuzzing cover the
  limits

Tests:

- No wrap at the bounds: the 64-bit resistance equals a long-double check (`tests/test_model.cpp`)
- The bound is the sum of its terms, and saturates when they do not fit (`tests/test_contract.cpp`)
- The guards of the arithmetic hold for values that no valid configuration gives (`tests/test_contract.cpp`)
- The integer helpers: a zero divisor saturates, and a wide value clamps to 32 bits
  (`tests/test_ntc_thermistor.cpp`)
- The offset saturates at the ends of the number range and never moves the window (`tests/test_contract.cpp`)
- The uncertainty saturates and never wraps at the extremes (`tests/test_ntc_thermistor.cpp`)
- documented: products, sums and differences saturate instead of wrapping (`tests/test_documented.cpp`)
- documented: signed and unsigned division round to the nearest (`tests/test_documented.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

## Diagnostics

### REQ-NTC-062

The steps of a reading can be seen on their own. `Read()` also returns the mean code and the resistance behind its
temperature; `ReadResistance()` works without a curve's range, and `ReadRawCode()` and `GetLastCode()` also give a
code at a rail. `Convert()` and `ConvertResistance()` give for a code what the reads give for it.

- **Status:** proposed, version 1
- **Source:** Design decision (bring-up and host-side calculation)

Tests:

- A part with no preset works with the driver unchanged (`tests/test_ntc_thermistor.cpp`)
- Before the start every read is NotInitialized with a zero value and no port call (`tests/test_contract.cpp`)
- Convert validates the configuration first (`tests/test_ntc_thermistor.cpp`)
- Every read error comes with a zero value, and the next read works (`tests/test_contract.cpp`)
- GetLastCode is the last sample of the last read (`tests/test_bias.cpp`)
- One sample at a rail is that rail's fault, never averaged into a temperature (`tests/test_ntc_thermistor.cpp`)
- Pure: equal inputs give equal outputs, and two drivers do not interact (`tests/test_model.cpp`)
- Read gives what Convert gives for the mean of its samples, in every field (`tests/test_contract.cpp`)
- Read returns the temperature, the resistance, the mean code and an uncertainty (`tests/test_ntc_thermistor.cpp`)
- ReadRawCode is one conversion in the bias sequence, with no averaging (`tests/test_bias.cpp`)
- ReadRawCode reports a failed read and an out-of-scale code, and GetLastCode keeps it (`tests/test_bias.cpp`)
- ReadRawCode returns a code at a rail, even with averaging and a spread limit set (`tests/test_contract.cpp`)
- ReadResistance has no curve and no window: out-of-curve resistances read fine (`tests/test_ntc_thermistor.cpp`)
- ReadResistance uses the same bias sequence (`tests/test_bias.cpp`)
- The guards of the arithmetic hold for values that no valid configuration gives (`tests/test_contract.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

## Presets

### REQ-NTC-063

The TDK preset holds R25, B25/85, their tolerances and the temperature range of the vendor's datasheet, and its rows
give that B within the datasheet's 1 %. The generic preset is 10 kOhm, B 3950.

- **Status:** proposed, version 1
- **Source:** TDK NTCG163JF103FT1S datasheet Rev.3, p. 1 (it prints no table: the rows themselves are unverified)
- **Safety requirement.** If it fails: Every temperature of that part is wrong and looks right.
- **Code:** `inc/ntc_thermistor_presets.hpp`
- **Not shown on hardware:** one part cannot confirm a datasheet value; checked against a second copy of the values

Tests:

- Both presets validate in a Config, and read 25 degC at their R25 (`tests/test_ntc_thermistor.cpp`)
- The TDK preset carries the figures of the datasheet's Electrical Characteristics (Rev.3, p. 1) and its rows agree
  with the sheet's B values (`tests/test_model.cpp`)
- The preset rows equal the model's own copy of the TDK table, row for row (`tests/test_model.cpp`)
- The rows of the TDK preset imply the B values the vendor lists, within 3 K (`tests/test_model.cpp`)
