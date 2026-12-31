# Verification

**Requirements traced to host tests; not verified on hardware; not certified.**

Each requirement of this component, and the host tests that verify it. This page shows the links
only. The results are in the `traceability` artifact of each CI run, read from that run.

This page is generated from `docs/requirements.yml` and the tags in the tests; do not edit it.

| Count | |
| --- | --- |
| Requirements | 50 |
| Approved by a person | 0 of 50 |
| Safety requirements | 29 |
| With at least one linked test | 50 |
| Verified on hardware | 0 of 50 (not run) |

A link is a claim that the test proves the requirement; a reviewer decides whether it does. The host
tests run against a model written from the datasheet, so a pass says nothing about a real chip.

## Matrix

| Requirement | Linked tests | Hardware |
| --- | --- | --- |
| [REQ-NTC-001](#req-ntc-001) | 3 | not run |
| [REQ-NTC-002](#req-ntc-002) | 4 | not run |
| [REQ-NTC-003](#req-ntc-003) | 2 | not run |
| [REQ-NTC-004](#req-ntc-004) | 2 | not run |
| [REQ-NTC-005](#req-ntc-005) | 4 | not run |
| [REQ-NTC-006](#req-ntc-006) | 4 | not run |
| [REQ-NTC-007](#req-ntc-007) | 3 | not run |
| [REQ-NTC-008](#req-ntc-008) | 5 | not run |
| [REQ-NTC-009](#req-ntc-009) | 4 | not run |
| [REQ-NTC-010](#req-ntc-010) | 4 | not run |
| [REQ-NTC-011](#req-ntc-011) | 7 | not run |
| [REQ-NTC-012](#req-ntc-012) | 4 | not run |
| [REQ-NTC-013](#req-ntc-013) | 11 | not run |
| [REQ-NTC-014](#req-ntc-014) | 5 | not run |
| [REQ-NTC-015](#req-ntc-015) | 2 | not run |
| [REQ-NTC-016](#req-ntc-016) | 7 | not run |
| [REQ-NTC-017](#req-ntc-017) | 6 | not run |
| [REQ-NTC-018](#req-ntc-018) | 4 | not run |
| [REQ-NTC-019](#req-ntc-019) | 4 | not run |
| [REQ-NTC-020](#req-ntc-020) | 4 | not run |
| [REQ-NTC-021](#req-ntc-021) | 2 | not run |
| [REQ-NTC-022](#req-ntc-022) | 6 | not run |
| [REQ-NTC-023](#req-ntc-023) | 4 | not run |
| [REQ-NTC-024](#req-ntc-024) | 1 | not run |
| [REQ-NTC-025](#req-ntc-025) | 6 | not run |
| [REQ-NTC-026](#req-ntc-026) | 6 | not run |
| [REQ-NTC-027](#req-ntc-027) | 1 | not run |
| [REQ-NTC-028](#req-ntc-028) | 2 | not run |
| [REQ-NTC-029](#req-ntc-029) | 8 | not run |
| [REQ-NTC-030](#req-ntc-030) | 3 | not run |
| [REQ-NTC-031](#req-ntc-031) | 4 | not run |
| [REQ-NTC-032](#req-ntc-032) | 4 | not run |
| [REQ-NTC-033](#req-ntc-033) | 5 | not run |
| [REQ-NTC-034](#req-ntc-034) | 7 | not run |
| [REQ-NTC-035](#req-ntc-035) | 4 | not run |
| [REQ-NTC-036](#req-ntc-036) | 3 | not run |
| [REQ-NTC-037](#req-ntc-037) | 1 | not run |
| [REQ-NTC-038](#req-ntc-038) | 3 | not run |
| [REQ-NTC-039](#req-ntc-039) | 4 | not run |
| [REQ-NTC-040](#req-ntc-040) | 3 | not run |
| [REQ-NTC-041](#req-ntc-041) | 4 | not run |
| [REQ-NTC-042](#req-ntc-042) | 4 | not run |
| [REQ-NTC-043](#req-ntc-043) | 2 | not run |
| [REQ-NTC-044](#req-ntc-044) | 2 | not run |
| [REQ-NTC-045](#req-ntc-045) | 10 | not run |
| [REQ-NTC-046](#req-ntc-046) | 2 | not run |
| [REQ-NTC-047](#req-ntc-047) | 9 | not run |
| [REQ-NTC-048](#req-ntc-048) | 2 | not run |
| [REQ-NTC-049](#req-ntc-049) | 3 | not run |
| [REQ-NTC-050](#req-ntc-050) | 1 | not run |

## Start

### REQ-NTC-001

The constructor is `noexcept`, stores the configuration, makes no port call and cannot fail.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)

Tests:

- GetConfig returns the configuration in use (`tests/test_ntc_thermistor.cpp`)
- The constructor and every member function are noexcept (`tests/test_contract.cpp`)
- The constructor does no I/O; every call returns NotInitialized before the start (`tests/test_ntc_thermistor.cpp`)

### REQ-NTC-002

`EnsureInitialized()` first checks the configuration and that the port has the hooks it needs. If not, it returns
`InvalidArgument` with no port call.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)
- **Safety requirement.** If it fails: A wrong scale, curve or skipped wait is used, and the temperature looks
  plausible.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- A configuration that needs a hook the port lacks is InvalidArgument, before any I/O
  (`tests/test_ntc_thermistor.cpp`)
- An invalid configuration is InvalidArgument with no port call; a port failure is Bus
  (`tests/test_ntc_thermistor.cpp`)
- Every read error comes with a zero value, and the next read works (`tests/test_contract.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-003

`EnsureInitialized()` brings the ADC up, then switches the divider off when the port has `SetBias()`, in that order.

- **Status:** proposed, version 1
- **Source:** Design decision

Tests:

- A start that fails at either step is Bus, and the next one repeats both steps (`tests/test_contract.cpp`)
- Start-up switches the divider off; a read is on, settle, samples with delays, off (`tests/test_bias.cpp`)

### REQ-NTC-004

After a successful start, `EnsureInitialized()` returns `Ok` with no port call.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)

Tests:

- EnsureInitialized brings the port up once, then returns Ok with no I/O (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-005

Before a successful start every read returns `NotInitialized` with no port call. No call starts the driver as a side
effect.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)
- **Safety requirement.** If it fails: A temperature is taken from an ADC that was never set up, or with an
  unchecked configuration.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- Before the start every read is NotInitialized with a zero value and no port call (`tests/test_contract.cpp`)
- ReadRawCode is one conversion in the bias sequence, with no averaging (`tests/test_bias.cpp`)
- The constructor does no I/O; every call returns NotInitialized before the start (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-006

A failed ADC bring-up or switch-off leaves the driver uninitialised. The next `EnsureInitialized()` starts again
from the beginning.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)

Tests:

- A failed bias switch is Bus and leaves the divider off (`tests/test_bias.cpp`)
- A start that fails at either step is Bus, and the next one repeats both steps (`tests/test_contract.cpp`)
- An invalid configuration is InvalidArgument with no port call; a port failure is Bus
  (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

## Reading

### REQ-NTC-007

With `SetBias()` a read switches the divider on, waits at least `settle_us`, converts, then switches it off, in that
order.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: A node that has not settled is used as a temperature.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- ReadResistance uses the same bias sequence (`tests/test_bias.cpp`)
- Start-up switches the divider off; a read is on, settle, samples with delays, off (`tests/test_bias.cpp`)
- settle\_us 0 waits nothing between the switch and the first sample (`tests/test_bias.cpp`)

### REQ-NTC-008

The last bias call of every read is a switch-off, whatever the read returns. After a failed switch-on no conversion
is made.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: The divider stays powered and heats the thermistor, so later temperatures are
  too high.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- A failed bias switch is Bus and leaves the divider off (`tests/test_bias.cpp`)
- ReadRawCode reports a failed read and an out-of-scale code, and GetLastCode keeps it (`tests/test_bias.cpp`)
- The divider is switched off after a failed read, a bad code, Unstable and a range error (`tests/test_bias.cpp`)
- When more than one error applies, the documented first one is returned (`tests/test_contract.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-009

A read in which no conversion fails and no code is out of scale makes exactly `sample_count` conversions, all on
`adc_channel`, with a wait of `sample_delay_us` between two of them. It stops at the first that fails or is out of
scale. Nothing is retried.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: Another channel, or fewer samples than configured, is used as the
  temperature.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- Samples are separated by sample\_delay\_us, n - 1 times, and every read uses the channel
  (`tests/test_ntc_thermistor.cpp`)
- The first failed sample is Bus and no result; a sample at or above scale is CodeOutOfScale
  (`tests/test_ntc_thermistor.cpp`)
- documented: the spread limit is the largest accepted difference of the samples (`tests/test_documented.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-010

The code of a reading is the mean of its samples, rounded to the nearest code, a half up.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: The temperature is wrong and looks right.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- Noisy samples average out (`tests/test_ntc_thermistor.cpp`)
- Read gives what Convert gives for the mean of its samples, in every field (`tests/test_contract.cpp`)
- The mean rounds to nearest, ties up, at every sample count (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-011

The resistance is the one the divider equation gives for the code, `Rs r / (1 - r)` with the thermistor on the low
side and `Rs (1 - r) / r` on the high side, rounded to an ohm.

- **Status:** proposed, version 1
- **Source:** Voltage divider, V = Vs Rn / (Rs + Rn) (Conversion page)
- **Safety requirement.** If it fails: The temperature is wrong and looks right.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- A part with no preset works with the driver unchanged (`tests/test_ntc_thermistor.cpp`)
- Convert follows the true curve of every part over its whole range, both topologies (`tests/test_model.cpp`)
- No wrap at the bounds: the 64-bit resistance equals a long-double check (`tests/test_model.cpp`)
- Round trip: temperature to resistance to code to Convert, for 5000 random temperatures per part
  (`tests/test_model.cpp`)
- Symmetry: low-side code c and high-side code 2^bits - c give the same resistance within an ohm
  (`tests/test_model.cpp`)
- The resistance is the divider's, to the ohm, on both sides and with two supplies (`tests/test_contract.cpp`)
- With a series resistor equal to a row's resistance the result is the row, to the milli-degree
  (`tests/test_model.cpp`)

### REQ-NTC-012

With `adc_vref_mv` and `divider_supply_mv` set, `r` is `code / 2^adc_bits` times reference over supply. With both 0
it is `code / 2^adc_bits`.

- **Status:** proposed, version 1
- **Source:** Voltage divider, V = Vs Rn / (Rs + Rn) (Conversion page)
- **Safety requirement.** If it fails: The temperature is wrong and looks right.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- No wrap at the bounds: the 64-bit resistance equals a long-double check (`tests/test_model.cpp`)
- Reference invariance: scaling the supply and the reference together changes nothing (`tests/test_model.cpp`)
- Separate supply and reference: 3.3 V on a 2.5 V reference, 5 V on a 3.3 V reference (`tests/test_model.cpp`)
- The resistance is the divider's, to the ohm, on both sides and with two supplies (`tests/test_contract.cpp`)

### REQ-NTC-013

In table mode a row's resistance gives the row's temperature exactly, and a resistance between two rows is
interpolated linearly in ln R.

- **Status:** proposed, version 1
- **Source:** Design decision (Conversion page, Table mode)
- **Safety requirement.** If it fails: The temperature is wrong and looks right.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- A code at a row's resistance returns the row's temperature, within one code (`tests/test_model.cpp`)
- A table generated from a beta curve interpolates within 0.0013 step^2 + 0.003 K (`tests/test_model.cpp`)
- Beta mode and a table generated from the same beta curve agree within the interpolation bound
  (`tests/test_model.cpp`)
- Between two rows the temperature is linear in ln R (`tests/test_contract.cpp`)
- Convert follows the true curve of every part over its whole range, both topologies (`tests/test_model.cpp`)
- Interpolation error is within the pinned bound for the table parts (P4, P5, P7) (`tests/test_model.cpp`)
- Round trip: temperature to resistance to code to Convert, for 5000 random temperatures per part
  (`tests/test_model.cpp`)
- The TDK table part (P7) follows its monotone cubic between rows (`tests/test_model.cpp`)
- The interpolation tolerates rows whose logarithms agree: it returns the colder row
  (`tests/test_ntc_thermistor.cpp`)
- The table's ends: the end rows exactly, one ohm outside is out of range (`tests/test_ntc_thermistor.cpp`)
- With a series resistor equal to a row's resistance the result is the row, to the milli-degree
  (`tests/test_model.cpp`)

### REQ-NTC-014

In beta mode the temperature follows `1/T = 1/T0 + ln(R / R0) / B` within 5 mK from -40 to +150 degrees Celsius, for
B from 3100 to 4250.

- **Status:** proposed, version 1
- **Source:** Beta equation (Conversion page, Beta mode); limit from the integer arithmetic, checked by the test
- **Safety requirement.** If it fails: The temperature is wrong and looks right.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- A part with no preset works with the driver unchanged (`tests/test_ntc_thermistor.cpp`)
- Beta mode and a table generated from the same beta curve agree within the interpolation bound
  (`tests/test_model.cpp`)
- Beta mode follows the equation to 5 mK over -40 to 150 degC (`tests/test_contract.cpp`)
- Convert follows the true curve of every part over its whole range, both topologies (`tests/test_model.cpp`)
- Round trip: temperature to resistance to code to Convert, for 5000 random temperatures per part
  (`tests/test_model.cpp`)

### REQ-NTC-015

In Steinhart-Hart mode the temperature follows `1/T = A + B ln R + C (ln R)^3` within 5 mK from -40 to +150 degrees
Celsius, for the documented coefficients.

- **Status:** proposed, version 1
- **Source:** Steinhart-Hart equation (Conversion page, Steinhart-Hart mode); limit from the integer arithmetic,
  checked by the test
- **Safety requirement.** If it fails: The temperature is wrong and looks right.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- Steinhart-Hart mode at the reference point and in the window (`tests/test_curves.cpp`)
- Steinhart-Hart mode follows the equation to 5 mK over -40 to 150 degC, both topologies (`tests/test_curves.cpp`)

### REQ-NTC-016

Nothing is extrapolated or clamped. Colder than the table or the window is `BelowRange`, hotter is `AboveRange`. The
ends belong to the range.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: A temperature the part was never specified for looks valid.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- Every code of a 12-bit and a 16-bit converter: zones in order, temperature monotone (`tests/test_model.cpp`)
- Steinhart-Hart mode at the reference point and in the window (`tests/test_curves.cpp`)
- Table ends are hard edges: the cold row is the last good resistance (`tests/test_curves.cpp`)
- The offset saturates at the ends of the number range and never moves the window (`tests/test_contract.cpp`)
- The table's ends: the end rows exactly, one ohm outside is out of range (`tests/test_ntc_thermistor.cpp`)
- The window is inclusive at both ends, and the offset is added after it and saturates
  (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-017

A resistance that does not fit 32 bits is `BelowRange`. The temperature of zero ohms, or of a resistance for which
the equation gives no positive `1/T`, is `AboveRange`.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: A wrapped number is used as a temperature.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- A resistance beyond 32 bits is BelowRange, also where the equation has a temperature (`tests/test_contract.cpp`)
- Beta mode: a resistance for which the equation gives no positive 1/T is AboveRange (`tests/test_contract.cpp`)
- Beta mode: a resistance of zero ohms and one beyond 32 bits are range errors (`tests/test_ntc_thermistor.cpp`)
- No wrap at the bounds: the 64-bit resistance equals a long-double check (`tests/test_model.cpp`)
- Steinhart-Hart mode: an inverse that is not positive is AboveRange, not a number (`tests/test_curves.cpp`)
- The guards of the arithmetic hold for values that no valid configuration gives (`tests/test_contract.cpp`)

### REQ-NTC-018

A code within `open_margin_codes` of the open rail is `OpenCircuit`: the high rail with the thermistor on the low
side, the low rail otherwise.

- **Status:** proposed, version 1
- **Source:** Voltage divider, V = Vs Rn / (Rs + Rn) (Conversion page); design decision (margin)
- **Safety requirement.** If it fails: A broken or missing thermistor reads as very cold.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- Codes at the rails: the exact fault for both topologies and several resolutions (`tests/test_ntc_thermistor.cpp`)
- Every code of a 12-bit and a 16-bit converter: zones in order, temperature monotone (`tests/test_model.cpp`)
- The margins belong to the faults: they move the edges, a margin of 0 leaves only the rail
  (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-019

A code within `short_margin_codes` of the short rail is `ShortCircuit`: the low rail with the thermistor on the low
side, the high rail otherwise.

- **Status:** proposed, version 1
- **Source:** Voltage divider, V = Vs Rn / (Rs + Rn) (Conversion page); design decision (margin)
- **Safety requirement.** If it fails: A shorted thermistor reads as very hot.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- Codes at the rails: the exact fault for both topologies and several resolutions (`tests/test_ntc_thermistor.cpp`)
- Every code of a 12-bit and a 16-bit converter: zones in order, temperature monotone (`tests/test_model.cpp`)
- The margins belong to the faults: they move the edges, a margin of 0 leaves only the rail
  (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-020

With a reference above the divider's supply, the high rail is the highest code the supply can produce, not the
converter's top code.

- **Status:** proposed, version 1
- **Source:** Voltage divider, V = Vs Rn / (Rs + Rn) (Conversion page)
- **Safety requirement.** If it fails: A broken or shorted thermistor reads as a temperature.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- A reference above the supply: a node the supply cannot reach is the high-rail fault
  (`tests/test_ntc_thermistor.cpp`)
- A reference above the supply: the open rail is the supply's, not the converter's (`tests/test_curves.cpp`)
- documented: a reference above the supply lowers the highest reachable code (`tests/test_documented.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-021

With more than one sample, a single sample at a rail makes the reading that fault, `OpenCircuit` when both rails
were seen. It is never averaged.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: A loose contact is averaged into a plausible temperature.
- **Code:** `inc/ntc_thermistor_conversion.hpp`, `src/ntc_thermistor.ipp`

Tests:

- One sample at a rail is that rail's fault, never averaged into a temperature (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-022

A sample at or above 2^`adc_bits` is `CodeOutOfScale`.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: The port and the configuration disagree on the ADC's width, and every
  temperature is wrong.
- **Code:** `inc/ntc_thermistor_conversion.hpp`, `src/ntc_thermistor.ipp`

Tests:

- Codes at the rails: the exact fault for both topologies and several resolutions (`tests/test_ntc_thermistor.cpp`)
- Every read error comes with a zero value, and the next read works (`tests/test_contract.cpp`)
- ReadRawCode reports a failed read and an out-of-scale code, and GetLastCode keeps it (`tests/test_bias.cpp`)
- The divider is switched off after a failed read, a bad code, Unstable and a range error (`tests/test_bias.cpp`)
- When more than one error applies, the documented first one is returned (`tests/test_contract.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-023

Samples that differ by more than `max_spread_codes` are `Unstable`. With 0 the spread is not checked.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: A disturbed or floating node is averaged into a temperature.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- Every read error comes with a zero value, and the next read works (`tests/test_contract.cpp`)
- Unstable exactly above the spread; 0 turns the check off (`tests/test_ntc_thermistor.cpp`)
- documented: the spread limit is the largest accepted difference of the samples (`tests/test_documented.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-024

When more than one error applies, the first of these is returned: a failed switch-on; a failed conversion or a code
out of scale, at that conversion; `Unstable`; a rail among several samples; a failed switch-off; the fault or the
range of the mean.

- **Status:** proposed, version 1
- **Source:** Design decision

Tests:

- When more than one error applies, the documented first one is returned (`tests/test_contract.cpp`)

### REQ-NTC-025

A failed ADC bring-up, conversion or bias write is returned as `Bus`, unless an earlier error of the same read is
returned.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)
- **Safety requirement.** If it fails: A failed conversion is used as a temperature.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- A failed bias switch is Bus and leaves the divider off (`tests/test_bias.cpp`)
- A start that fails at either step is Bus, and the next one repeats both steps (`tests/test_contract.cpp`)
- An invalid configuration is InvalidArgument with no port call; a port failure is Bus
  (`tests/test_ntc_thermistor.cpp`)
- The first failed sample is Bus and no result; a sample at or above scale is CodeOutOfScale
  (`tests/test_ntc_thermistor.cpp`)
- When more than one error applies, the documented first one is returned (`tests/test_contract.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-026

A failed call returns the value zero, never a partial or an earlier reading.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)
- **Safety requirement.** If it fails: A caller that ignores the error uses a partial or old value as a temperature.
- **Code:** `inc/ntc_thermistor_types.hpp`

Tests:

- Before the start every read is NotInitialized with a zero value and no port call (`tests/test_contract.cpp`)
- Every read error comes with a zero value, and the next read works (`tests/test_contract.cpp`)
- One sample at a rail is that rail's fault, never averaged into a temperature (`tests/test_ntc_thermistor.cpp`)
- Result carries a value or an error, and a failed result carries a zero value (`tests/test_errors.cpp`)
- The first failed sample is Bus and no result; a sample at or above scale is CodeOutOfScale
  (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-027

A failed read does not uninitialise the driver. The next read can succeed.

- **Status:** proposed, version 1
- **Source:** Design decision

Tests:

- Every read error comes with a zero value, and the next read works (`tests/test_contract.cpp`)

### REQ-NTC-028

`offset_mc` is added to the temperature after the range check. The sum saturates.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: The correction is lost or applied twice, or it moves the range check.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

Tests:

- The offset saturates at the ends of the number range and never moves the window (`tests/test_contract.cpp`)
- The window is inclusive at both ends, and the offset is added after it and saturates
  (`tests/test_ntc_thermistor.cpp`)

### REQ-NTC-029

`uncertainty_mc` is the linear sum of the declared tolerances of R, the series resistor and B, `curve_error_mc` and
one ADC code, at least 1. It saturates. A tolerance of 0 adds nothing.

- **Status:** proposed, version 1
- **Source:** Design decision (Conversion page, Window, offset, bound)
- **Safety requirement.** If it fails: The caller trusts a temperature more than its declared tolerances allow.
- **Code:** `inc/ntc_thermistor_conversion.hpp`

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

### REQ-NTC-030

`Read()` returns the temperature, the resistance, the mean code and the bound of the same samples.

- **Status:** proposed, version 1
- **Source:** Design decision

Tests:

- A part with no preset works with the driver unchanged (`tests/test_ntc_thermistor.cpp`)
- Read gives what Convert gives for the mean of its samples, in every field (`tests/test_contract.cpp`)
- Read returns the temperature, the resistance, the mean code and an uncertainty (`tests/test_ntc_thermistor.cpp`)

### REQ-NTC-031

`ReadResistance()` samples and checks the node as `Read()` does, but applies no curve and no window.

- **Status:** proposed, version 1
- **Source:** Design decision

Tests:

- Every read error comes with a zero value, and the next read works (`tests/test_contract.cpp`)
- One sample at a rail is that rail's fault, never averaged into a temperature (`tests/test_ntc_thermistor.cpp`)
- ReadResistance has no curve and no window: out-of-curve resistances read fine (`tests/test_ntc_thermistor.cpp`)
- ReadResistance uses the same bias sequence (`tests/test_bias.cpp`)

### REQ-NTC-032

`ReadRawCode()` makes one conversion in the same bias sequence and returns its code, also one at a rail. Its only
errors are `NotInitialized`, `Bus` and `CodeOutOfScale`.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)

Tests:

- ReadRawCode is one conversion in the bias sequence, with no averaging (`tests/test_bias.cpp`)
- ReadRawCode reports a failed read and an out-of-scale code, and GetLastCode keeps it (`tests/test_bias.cpp`)
- ReadRawCode returns a code at a rail, even with averaging and a spread limit set (`tests/test_contract.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-033

`GetLastCode()` returns the last code the port gave in any read, also one out of scale, and 0 before the first. A
failed conversion leaves it as it was. It makes no port call.

- **Status:** proposed, version 1
- **Source:** Design decision

Tests:

- Before the start every read is NotInitialized with a zero value and no port call (`tests/test_contract.cpp`)
- GetLastCode is the last sample of the last read (`tests/test_bias.cpp`)
- ReadRawCode is one conversion in the bias sequence, with no averaging (`tests/test_bias.cpp`)
- ReadRawCode reports a failed read and an out-of-scale code, and GetLastCode keeps it (`tests/test_bias.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

## Configuration

### REQ-NTC-034

`Validate()` accepts every field at its documented limits and returns `InvalidArgument` beyond them.

- **Status:** proposed, version 1
- **Source:** Design decision (Configuration page)
- **Safety requirement.** If it fails: A configuration outside the arithmetic's limits gives a wrong temperature.
- **Code:** `inc/ntc_thermistor_types.hpp`

Tests:

- A table of 1 or 257 rows, a rising resistance or a repeated temperature is refused (`tests/test_contract.cpp`)
- A wait is capped: a 1 s wait is valid and a longer one is not (`tests/test_curves.cpp`)
- Steinhart-Hart mode: the coefficients, the window and the other fields are checked (`tests/test_curves.cpp`)
- Validate at run time: every field at its limit, and one step beyond it (`tests/test_contract.cpp`)
- Validate is the same at run time as in the static\_asserts above (`tests/test_ntc_thermistor.cpp`)
- documented: a separate reference and supply are 1 to 20000 mV each (`tests/test_documented.cpp`)
- documented: divider and tolerance ranges include their ends (`tests/test_documented.cpp`)

### REQ-NTC-035

A configuration describes one curve: a table, Steinhart-Hart coefficients, or R0 and B. No curve, coefficients
together with another curve, or an equation without a window is `InvalidArgument`. With a table, R0 and B do not
change the result.

- **Status:** proposed, version 1
- **Source:** Design decision (Configuration page)
- **Safety requirement.** If it fails: The wrong curve is used, or an equation is trusted where the part is not
  specified.
- **Code:** `inc/ntc_thermistor_types.hpp`

Tests:

- Steinhart-Hart mode: the coefficients, the window and the other fields are checked (`tests/test_curves.cpp`)
- Validate at run time: every field at its limit, and one step beyond it (`tests/test_contract.cpp`)
- Validate is the same at run time as in the static\_asserts above (`tests/test_ntc_thermistor.cpp`)
- With a table, R0 and B are a description only: they change nothing (`tests/test_contract.cpp`)

### REQ-NTC-036

A table has 2 to 256 rows, its resistance strictly falling and its temperature strictly rising. Any other table is
`InvalidArgument`.

- **Status:** proposed, version 1
- **Source:** Design decision (Configuration page)
- **Safety requirement.** If it fails: The search finds the wrong rows, and the temperature is wrong.
- **Code:** `inc/ntc_thermistor_types.hpp`

Tests:

- A table of 1 or 257 rows, a rising resistance or a repeated temperature is refused (`tests/test_contract.cpp`)
- Validate at run time: each rule of a table (`tests/test_contract.cpp`)
- Validate is the same at run time as in the static\_asserts above (`tests/test_ntc_thermistor.cpp`)

### REQ-NTC-037

A constant configuration can be checked at compile time, and an invalid one then does not compile.

- **Status:** proposed, version 1
- **Source:** Design decision

Tests:

- compile\_fail\_config\_out\_of\_range (`tests/compile_fail/config_out_of_range.cpp`)

### REQ-NTC-038

`SetConfig()` makes no port call. A valid configuration is used by the next read. An invalid one returns
`InvalidArgument` and the old one stays.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: A refused configuration is used, or an accepted one is not.
- **Code:** `src/ntc_thermistor.ipp`

Tests:

- SetConfig makes no port call, and the next read uses all of the new configuration (`tests/test_contract.cpp`)
- SetConfig validates first and keeps the old configuration on failure (`tests/test_ntc_thermistor.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-039

`KconfigDefaults()` returns the values set in menuconfig, and `Config{}` without Kconfig.

- **Status:** proposed, version 1
- **Source:** Design decision

Tests:

- Kconfig values reach the Config (`tests/test_kconfig.cpp`)
- The menuconfig curve choice selects a preset (`tests/test_kconfig.cpp`)
- The menuconfig default curve is the generic preset; it needs the window of the menu (`tests/test_kconfig.cpp`)
- Without Kconfig, KconfigDefaults() equals Config{}: no part, so it is refused (`tests/test_kconfig.cpp`)

### REQ-NTC-040

`Config{}` holds the defaults of the Configuration page and names no part, so it is refused.

- **Status:** proposed, version 1
- **Source:** Design decision (Configuration page)

Tests:

- Config{} holds the defaults of the Configuration page (`tests/test_contract.cpp`)
- Validate is the same at run time as in the static\_asserts above (`tests/test_ntc_thermistor.cpp`)
- Without Kconfig, KconfigDefaults() equals Config{}: no part, so it is refused (`tests/test_kconfig.cpp`)

### REQ-NTC-041

The TDK preset holds R25, B25/85, their tolerances and the temperature range of the vendor's datasheet, and its rows
give that B within the datasheet's 1 %. The generic preset is 10 kOhm, B 3950.

- **Status:** proposed, version 1
- **Source:** TDK NTCG163JF103FT1S datasheet Rev.3, p. 1 (it prints no table: the rows themselves are unverified)
- **Safety requirement.** If it fails: Every temperature of that part is wrong and looks right.
- **Code:** `inc/ntc_thermistor_presets.hpp`

Tests:

- Both presets validate in a Config, and read 25 degC at their R25 (`tests/test_ntc_thermistor.cpp`)
- The TDK preset carries the figures of the datasheet's Electrical Characteristics (Rev.3, p. 1) and its rows agree
  with the sheet's B values (`tests/test_model.cpp`)
- The preset rows equal the model's own copy of the TDK table, row for row (`tests/test_model.cpp`)
- The rows of the TDK preset imply the B values the vendor lists, within 3 K (`tests/test_model.cpp`)

### REQ-NTC-042

`Convert()` and `ConvertResistance()` check the configuration, then give for a code what `Read()` and
`ReadResistance()` give for that mean. They keep no state.

- **Status:** proposed, version 1
- **Source:** Design decision

Tests:

- Convert validates the configuration first (`tests/test_ntc_thermistor.cpp`)
- Pure: equal inputs give equal outputs, and two drivers do not interact (`tests/test_model.cpp`)
- Read gives what Convert gives for the mean of its samples, in every field (`tests/test_contract.cpp`)
- The guards of the arithmetic hold for values that no valid configuration gives (`tests/test_contract.cpp`)

### REQ-NTC-043

`ToMilliKelvin()` adds 273.15 K, `ToMilliFahrenheit()` converts and rounds, and both saturate.
`SelfHeatingMicrowatts()` returns `Vs^2 Rn / (Rs + Rn)^2`, or 0 when the supply is not declared.

- **Status:** proposed, version 1
- **Source:** Unit definitions; dissipated power, P = Vs^2 Rn / (Rs + Rn)^2 (Hardware page)

Tests:

- The guards of the arithmetic hold for values that no valid configuration gives (`tests/test_contract.cpp`)
- Unit conversions and the self-heating power (`tests/test_ntc_thermistor.cpp`)

### REQ-NTC-044

A table made by `tools/ntc_table.py` from Steinhart-Hart coefficients passes `Validate()`, and `Convert()` on it
follows the equation within 0.06 K, for the documented 5 degree table.

- **Status:** proposed, version 1
- **Source:** Design decision (Conversion page, Making a table)

Tests:

- Convert on the generated table follows the Steinhart-Hart equation (`tests/generated/test_generated_table.cpp`)
- The generated table is valid and covers -40 to 150 degC (`tests/generated/test_generated_table.cpp`)

## Port and build

### REQ-NTC-045

A port that lacks a required hook, or has a hook with another signature or without `noexcept`, does not compile.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)

Tests:

- compile\_fail\_delay\_us\_narrowed (`tests/compile_fail/delay_us_narrowed.cpp`)
- compile\_fail\_delay\_us\_wrong\_parameters (`tests/compile_fail/delay_us_wrong_parameters.cpp`)
- compile\_fail\_hook\_narrowed\_parameter (`tests/compile_fail/hook_narrowed_parameter.cpp`)
- compile\_fail\_hook\_not\_noexcept (`tests/compile_fail/hook_not_noexcept.cpp`)
- compile\_fail\_not\_a\_port (`tests/compile_fail/not_a_port.cpp`)
- compile\_fail\_port\_without\_read\_raw (`tests/compile_fail/port_without_read_raw.cpp`)
- compile\_fail\_read\_raw\_code\_narrowed (`tests/compile_fail/read_raw_code_narrowed.cpp`)
- compile\_fail\_read\_raw\_returns\_void (`tests/compile_fail/read_raw_returns_void.cpp`)
- compile\_fail\_set\_bias\_returns\_void (`tests/compile_fail/set_bias_returns_void.cpp`)
- compile\_fail\_set\_bias\_wrong\_parameters (`tests/compile_fail/set_bias_wrong_parameters.cpp`)

### REQ-NTC-046

The driver uses no heap, exceptions or RTTI, and its constructor and member functions are `noexcept`.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)

Tests:

- A whole life of the driver, errors included, makes no heap allocation (`tests/test_contract.cpp`)
- The constructor and every member function are noexcept (`tests/test_contract.cpp`)

### REQ-NTC-047

No accepted configuration and no code makes the integer arithmetic overflow. A sum or product that does not fit
saturates.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: A wrapped number is used as a temperature or as its bound.
- **Code:** `inc/ntc_thermistor_math.hpp`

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

### REQ-NTC-048

Each chip-specific error is returned by some call, and `Timeout`, `DeviceIdMismatch`, `Crc`, `Busy`, `DeviceFault`
and `Unsupported` never are.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)

Tests:

- Every driver-specific Error value is returned by some call, and six base values never (`tests/test_errors.cpp`)
- fuzz\_ntc\_thermistor\_corpus (`tests/fuzz/fuzz_ntc_thermistor.cpp`)

### REQ-NTC-049

The version getters return the version of the build system.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)

Tests:

- The version getters agree with the version header (`tests/test_errors.cpp`)
- ntc\_thermistor\_version (`tests/test_version.cpp`)
- ntc\_thermistor\_version\_probe (`tests/test_version.cpp`)

### REQ-NTC-050

`ToString()` returns each error's own name, and "Unknown" for a value that is no error.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)

Tests:

- ToString names every enumerator and says Unknown for anything else (`tests/test_errors.cpp`)
