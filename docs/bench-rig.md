# Bench rig

A test you run on a real thermistor, in about 30 minutes: it asks for one change at a time and prints one line per
requirement. **It has not been run on hardware yet**, and the driver stays at level H0 until it has.

## Purpose

Show on a real thermistor and an ESP32-C6 the requirements that hardware can show, as the evidence for level H1
([Testing](testing.md#on-hardware)). The log is the evidence: every result line names its requirement
([Verification](verification.md)).

## Equipment

| Item | Role | Setting |
| --- | --- | --- |
| ESP32-C6 development board | Runs the driver; its ADC reads the node | 3.3 V, USB to the UART connector |
| One 10 kΩ NTC thermistor, R25 ±1 %, B ±1 % | The part under test | On short leads; in a thin waterproof sleeve for the water steps |
| 10 kΩ ±1 % resistor | Series resistor | |
| 100 nF capacitor | Holds the node while the ADC samples | |
| 4.7 kΩ resistor | The known resistor | Measured first, out of the circuit |
| Ohmmeter | Measures the known resistor | ±1 % or better |
| Reference thermometer | The true temperature | ±0.5 °C or better |
| Two insulated cups | Ice bath (crushed ice and water, stirred, 0 °C) and warm water (40 to 60 °C) | Not above 60 °C |

## Wiring

| Point | ESP32-C6 pin | Notes |
| --- | --- | --- |
| Supply end of the 10 kΩ resistor | GPIO3 | Powers the divider; at most 0.33 mA |
| Supply end of the 10 kΩ resistor | GPIO2 (ADC1 channel 2) | So that the test sees the divider's supply |
| Node: the other end of the 10 kΩ resistor | GPIO0 (ADC1 channel 0) | 100 nF from the node to GND |
| Node | GPIO1 | Open drain: the test pulls the node to ground to make a short and a loose contact |
| Thermistor | Node to GND | In two terminals: it is taken out and replaced |

## Bus settings

There is no bus. The ADC runs at 12 dB attenuation and 12 bits with the chip's curve-fitting calibration, one code per
millivolt. The test measures the divider's supply first and declares it to the driver. Three errors decide what the test
can show; the temperature limit is their sum:

| Error | At 0 °C | At 25 °C | At 50 °C | Source |
| --- | --- | --- | --- | --- |
| ADC, ±40 mV on the node and on the supply | ±2.3 °C | ±1.7 °C | ±2.1 °C | ESP32-C6 datasheet v1.6, Table 5-6 |
| Declared: R25, B and series resistor, 1 % each | ±0.6 °C | ±0.5 °C | ±0.8 °C | The equipment table; `uncertainty_mc` |
| Reference thermometer | ±0.5 °C | ±0.5 °C | ±0.5 °C | The equipment table |
| **Limit** | **±3.4 °C** | **±2.6 °C** | **±3.4 °C** | |

(For B 3950 on 3.3 V.) The test works the limit out for your part and prints it. It is enough to catch a wrong part,
equation, scale or side of the divider, and **not** enough to prove the thermistor's own accuracy. The log has the
measured numbers, so a tighter judgement is possible from it. Declare a part with larger tolerances in its `Curve`; the
test uses 1 % only where the configuration declares none.

## Firmware

`ntc_thermistor_bench_test` in [`examples/esp32`](../examples/esp32/README.md), built with ESP-IDF v5.5. Commit first:
the first log line carries the driver version and the commit, and a commit that ends in `-dirty` is no evidence.

```bash
cd examples/esp32
. $IDF_PATH/export.sh
idf.py -DAPP_TYPE=ntc_thermistor_bench_test -DBUILD_TYPE=Release \
  -DAPP_SOURCE_FILE=ntc_thermistor_bench_test.cpp menuconfig   # Component config, NTC thermistor: curve and window
idf.py build flash
idf.py monitor | tee bench.log                                 # keep the whole file
```

The steps are in [`bench_test.hpp`](../examples/esp32/main/bench_test.hpp) and know nothing of ESP-IDF. The host test
`ntc_thermistor_bench_test_check` runs the same steps against a model of the rig: a good thermistor passes all of them,
and the wrong part, a wrong series resistor, an ADC outside its error, a reference that disagrees, a node that settles
too slowly, a supply that does not switch off and a fault that is not made each fail the right ones.

## Steps and results

Follow the `>>` lines on the console: do what the line says and press Enter, or type `s` to skip. A skipped step prints
`SKIP`, never `PASS`. The last line counts them; the run is good when it says `fail=0`.

```text
BENCH START driver=0.1.0 commit=<commit> r25=10000 b=3950 rows=0 target=esp32c6 idf=<version>
BENCH SUPPLY 3298 mV
BENCH REQ-NTC-055 PASS hw no thermistor, node 3295 and 3297 mV: OpenCircuit (OpenCircuit)
BENCH END pass=38 fail=0 skip=0
```

(An example of the form, from the host model.)

### Shown by a voltage, a resistance or a temperature (`hw`)

| Requirement | Step | Passes when | Observed | Result |
| --- | --- | --- | --- | --- |
| [053](verification.md#req-ntc-053) | A start with the divider switched on | `Ok`; supply node below 200 mV after it | | not run |
| [051](verification.md#req-ntc-051) | Every reading call before the start | `NotInitialized`, no port call, supply node below 200 mV | | not run |
| [053](verification.md#req-ntc-053) | Record the node every 50 µs after the switch-on | Within 20 mV of its final value before `settle_us`, 5 ms | | not run |
| [053](verification.md#req-ntc-053) | A reading, and each fault below | Supply node below 200 mV, 100 ms later | | not run |
| [056](verification.md#req-ntc-056) | The known resistor in the thermistor's place; type its measured value | The value lies in the range that `ReadResistance()` and the errors below allow | | not run |
| [057](verification.md#req-ntc-057) | Room, ice bath, warm water: thermistor and reference together for 5 minutes, then type the reference (a part declared as a table) | Difference within the limit below | | not run |
| [057](verification.md#req-ntc-057) | The same, for a part declared by R25 and B | Difference within the limit below | | not run |
| [055](verification.md#req-ntc-055) | Thermistor taken out | `OpenCircuit`, zero value | | not run |
| [055](verification.md#req-ntc-055) | GPIO1 pulls the node to ground | `ShortCircuit`, zero value | | not run |
| [055](verification.md#req-ntc-055) | Thermistor taken out | Found at the supply's rail, below the converter's own top code | | not run |
| [055](verification.md#req-ntc-055) | GPIO1 pulls the node to ground for every second sample, spread not checked | `ShortCircuit`, zero value | | not run |
| [054](verification.md#req-ntc-054) | The same with a spread limit of 100 mV | `Unstable`, zero value | | not run |

### Shown by the driver's calls on the target (`mcu`)

These run the driver's logic on the ESP32-C6 and count its port calls. They show that the target build behaves like the
host build; they say nothing about the thermistor. A failing port call is simulated, because a working ADC does not fail
on request. A `BENCH NOTE` line says whether a reading left the free heap unchanged; it belongs to no requirement.

| Requirement | Passes when | Result |
| --- | --- | --- |
| [051](verification.md#req-ntc-051) | No port call from the constructor, an invalid configuration or a second start | not run |
| [051](verification.md#req-ntc-051) | A simulated failed ADC start is `Bus`, the driver stays uninitialised, and the next start works | not run |
| [053](verification.md#req-ntc-053), [054](verification.md#req-ntc-054) | First conversion at least 5 ms after the switch-on; 16 conversions, on one channel, at least 200 µs apart | not run |
| [053](verification.md#req-ntc-053) | A simulated failed switch-on is `Bus` with no conversion, and the divider is off after it | not run |
| [054](verification.md#req-ntc-054), [056](verification.md#req-ntc-056) | The mean code and the resistance equal those worked out in floating point from the same conversions | not run |
| [058](verification.md#req-ntc-058), [054](verification.md#req-ntc-054) | A window beside the reading gives `BelowRange` and `AboveRange`; a wrong `adc_bits` gives `CodeOutOfScale` | not run |
| [060](verification.md#req-ntc-060) | A simulated failed conversion or switch-off is `Bus` with a zero value, and the next reading works | not run |
| [058](verification.md#req-ntc-058), [052](verification.md#req-ntc-052) | `SetConfig()` makes no port call; a 5 °C offset moves the reading by 5 °C, within 1 °C of noise | not run |
| [062](verification.md#req-ntc-062) | `ReadResistance()` works where the window makes `Read()` fail | not run |
| [062](verification.md#req-ntc-062) | One raw conversion, and the last code returned | not run |
| [062](verification.md#req-ntc-062) | `Read()` equals `Convert()` of its mean code | not run |

## Discrepancies with the model

None known: nothing has been run. A FAIL is a finding: report it with the log, and do not change a limit to make it
pass.

## Not covered

| Requirement | What hardware does not show, and why | Proven by |
| --- | --- | --- |
| [052](verification.md#req-ntc-052) | Each limit of each field: the same inputs give the same result anywhere | Host tests, compile-time checks, fuzzing |
| [057](verification.md#req-ntc-057) | A part declared by Steinhart-Hart coefficients: the rig has none | Model, -40 to +150 °C |
| [058](verification.md#req-ntc-058) | A resistance beyond 32 bits or of zero ohms: it cannot be wired | Host tests at the limits |
| [059](verification.md#req-ntc-059) | The bound is a sum of declared numbers; its use is seen in 057 | Host tests of each term |
| [060](verification.md#req-ntc-060) | Two errors in one reading: they cannot be made on request | Host tests |
| [061](verification.md#req-ntc-061) | The same integers give the same result anywhere | Host tests at the limits, fuzzing |
| [063](verification.md#req-ntc-063) | A datasheet value cannot be confirmed from one part | Host tests against a second copy of the datasheet values |

Also not covered: a thermistor on the high side of the divider, a ratiometric ADC, a cut wire between the node and the
ADC pin (the driver cannot detect it, [Limitations](limitations.md)), self-heating, long-term drift, radio interference,
other ESP32 parts and other converters.
