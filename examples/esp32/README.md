# NTC thermistor ESP32 example

An ESP-IDF application that runs the driver on an ESP32-C6 and logs the temperature once a second. It is built by CI
on every pull request; it has not been run on hardware.

## Wiring

| ESP32-C6 | Divider | Notes |
| --- | --- | --- |
| GPIO0 (ADC1 channel 0) | Node between the series resistor and the thermistor | 12 dB attenuation, calibrated millivolts |
| 3V3 | Supply end of the divider | Or a GPIO (`bias_gpio`) that powers the divider only while it is read |
| GND | Ground end of the divider | |

The scale of the ESP32 ADC's raw count differs from chip to chip and does not follow the 3.3 V supply. So the port
returns the millivolts of the chip's own curve-fitting calibration as the code, and `Esp32NtcThermistorPort::Describe()`
fills in what that means for the driver:

| `Config` field | Value | Why |
| --- | --- | --- |
| `adc_bits`, `adc_vref_mv` | 12, 4096 | One code is one millivolt. The menu's ADC resolution is not used |
| `divider_supply_mv` | 3300 in the example | Measure your supply and change `kDividerSupplyMv`: 1 % of error is about 0.5 °C at 25 °C |
| Margin at the supply | 100 mV | 40 mV of ADC error and 60 mV (1.8 %) for a supply below the declared one |
| Margin at ground | 50 mV | More than the ADC's error of 40 mV |

The ADC's total error after calibration is ±40 mV (ESP32-C6 datasheet v1.6, Table 5-6): about ±1.1 °C at 25 °C with a
10 kOhm divider and B 3950, and more towards the ends. The driver's bound does not include it. The margin at the supply
sets the coldest reading: about -37 °C with that divider; colder is `OpenCircuit`. A chip without calibration data
gives `Bus`, never a guessed scale.

With no `bias_gpio` the port's `SetBias()` does nothing and succeeds, so the default pins work as they are and
`settle_us` only adds a wait; set `bias_gpio` to power the divider only while it is read, and `settle_us` to the time
the node needs to settle.

## Build and flash

```bash
git submodule update --init scripts      # the ESP-IDF build scripts
. $IDF_PATH/export.sh                     # ESP-IDF v5.5
./scripts/build_app.sh list
./scripts/build_app.sh ntc_thermistor_basic_example Debug
./scripts/flash_app.sh flash_monitor ntc_thermistor_basic_example Debug
```

`idf.py menuconfig` shows "NTC thermistor" under Component config: the ADC channel and resolution, the series
resistor, the divider side, the averaging, the curve (a preset or your own R25 and B) and the valid window.

## Expected output

```text
I (312) ntc_thermistor_example: NTC thermistor driver 0.1.0
I (820) ntc_thermistor_example: 23450 mC +- 310 mK, 10870 ohm
```

An `EnsureInitialized failed: InvalidArgument` line means the configuration is not valid (for a beta curve, the window
is missing). A `read failed: OpenCircuit` line means the thermistor is not connected.

## Files

| File | What it is |
| --- | --- |
| [`main/ntc_thermistor_basic_example.cpp`](main/ntc_thermistor_basic_example.cpp) | The example app |
| [`main/ntc_thermistor_bench_test.cpp`](main/ntc_thermistor_bench_test.cpp), [`main/bench_test.hpp`](main/bench_test.hpp) | The bench test of [Bench rig](../../docs/bench-rig.md): the board, and the steps |
| [`main/esp32_ntc_thermistor_port.hpp`](main/esp32_ntc_thermistor_port.hpp) | The ESP-IDF port: calibrated millivolts, optional bias GPIO, delay |
| [`CMakeLists.txt`](CMakeLists.txt) | The ESP-IDF project; `EXTRA_COMPONENT_DIRS` points at the repository root, which is the component |
| [`app_config.yml`](app_config.yml) | The app matrix for the scripts, CI and the docs |
