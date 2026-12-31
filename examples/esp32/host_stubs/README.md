# Host stubs of the ESP-IDF headers

Just enough of ESP-IDF for `tests/esp32_port_check.cpp` to compile and run the port in `../main/` on a host computer
(CTest `ntc_thermistor_esp32_port_check`). The ADC stub returns the raw count a test sets, accepts only a 12-bit channel,
and records the channel; the calibration stub divides by 1.25 and can be missing; `gpio_config()` can be told to fail.
They model nothing else, so this guards the port's own logic only (which hooks it declares, its calibration per channel,
the margins, what it does with and without a bias pin, that a failed start-up can be retried), not its use of ESP-IDF.
