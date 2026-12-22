---
description: Start here to learn how driver-ntc-thermistor works, from the chip to your code, one step at a time.
---

# Learn the NTC thermistor driver

Start here: what the NTC thermistor does, how the driver is built, one call followed step by step, and the pages to read
next.

## The chip in one paragraph

<!-- generated: chip-summary -->
The **NTC thermistor (generic)** is a resistor whose resistance falls as it heats: with a series resistor it makes a
voltage divider an ADC can read, and a curve (a table, Steinhart-Hart coefficients, or R25 and B) turns the resistance
into a temperature (Beta parameter model; Steinhart-Hart equation, p. 1).
<!-- /generated -->

<!-- figure: chip-hero -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="diagrams/chip-hero.dark.svg">
  <img src="diagrams/chip-hero.svg"
    alt="Overview of the NTC thermistor (generic), a resistor whose resistance falls as it heats: with a
    series resistor it makes a voltage divider an ADC can read, and a curve (a table, Steinhart-Hart
    coefficients, or R25 and B) turns the resistance into a temperature. A MCU talks to it over ADC
    input; it reads back Temperature. Headline figures: 10 kΩ resistance at 25 °C, ±1 % (the example
    part); 3435 K B value at 25/85 °C, ±1 % (the example part); -40 to 150 °C operating temperature (the
    example part); 0.31 mA permissive operating current at 25 °C (the example part).">
</picture>
<!-- /figure -->

[More about the chip](index.md){ .md-button }

## How the driver is built

The driver is three layers, and only one of them is yours. The driver core knows the NTC thermistor: how a voltage
becomes a temperature, and the checks on each reading. The port contract names the few functions it needs from your
board, and your port class supplies them with your MCU's SDK. The core never calls an SDK itself, so the same code runs
on any MCU and on your computer, where the tests run against a model of the NTC thermistor.

<!-- figure: driver-layers -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="diagrams/driver-layers.dark.svg">
  <img src="diagrams/driver-layers.svg"
    alt="Layer diagram: your application calls the NtcThermistor core, which asks for ADC conversions through
    the ADC port contract to the port class you write, which reads the divider; the core and the
    contract are the same on every MCU.">
</picture>
<!-- /figure -->

[Read the architecture](architecture.md){ .md-button }

## Follow one call

One call through the layers: your code calls Read(), the core powers the divider, asks your port for ADC conversions,
powers it down again and returns the temperature to your code. Open **Step through this figure** under the drawing to
follow it one message at a time; the participant each step involves lights up.

<!-- figure: one-call-through-the-layers -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="diagrams/one-call-through-the-layers.dark.svg">
  <img src="diagrams/one-call-through-the-layers.svg"
    alt="One call through the layers: your code calls Read(), the core powers the divider, asks your port for
    ADC conversions, powers it down again and returns the temperature to your code.">
</picture>
<!-- /figure -->

## A reading path

Read these in order the first time; each one builds on the one before.

<div class="kb-steps" markdown>

1. **Run it.** [Quickstart](quickstart.md) builds the host example on your computer and shows what a working start looks
   like, before you wire anything.
2. **Wire the chip.** [Hardware](hardware.md) has the pins, the reference circuit and the parts, each tied to the
   datasheet.
3. **See the bytes.** [On the bus](bus.md) shows the frames the driver sends and the timing the chip needs.
4. **Turn a voltage into a value.** [Conversion](conversion.md) explains how a reading becomes a temperature.
5. **Understand the layers.** [Architecture](architecture.md) maps each layer to its files and explains the design
   choices.
6. **Know your part.** [Contract](contract.md) lists exactly what your port must do, and what the driver promises in
   return.
7. **Write your port.** [Porting](porting.md) walks through a port for your MCU and how to check it.
8. **Use the API.** [API guide](api-guide.md) shows the calls for each task, with code that compiles.
9. **Fix what goes wrong.** [Troubleshooting](troubleshooting.md) goes from symptom to cause, cheapest check first.

</div>

## How far it has been checked

<span class="kb-badge kb-badge--amber">H0</span>

Level H0: tested against a model of the NTC thermistor written from its datasheet, not yet checked on a real chip. The
[hardware validation levels](https://kokeb-labs.github.io/principles/#hardware-validation-levels) explain what moves a
driver to the next level.

## Words this site uses

Type a word to filter the list. The [Kokeb Labs glossary](https://kokeb-labs.github.io/learn/glossary/) has the rest.

<div class="kb-filter" data-label="Filter the words" data-placeholder="a word, such as port" markdown>

ADC
:   Analog-to-digital converter: the MCU peripheral that turns a voltage into a number.

Config
:   The settings the driver applies to the chip when it starts.

Host model
:   Code that behaves like the NTC thermistor, written from the datasheet, so the tests run on a computer with no
    hardware.

Port
:   Your class that moves bytes for the driver on your MCU. It is the only part of a driver-ntc-thermistor build that
    calls your SDK.

Port contract
:   The functions your port must have. The compiler checks them, so a missing or wrong one is a build error, not a fault
    on the bench.

Release candidate
:   A version tagged before its release. It becomes the release once it has been checked on real hardware.

Result
:   What every driver call returns: the value, or an error code that says what went wrong. The driver never throws.

</div>

## Where it fits

driver-ntc-thermistor is one of the Kokeb Labs chip drivers. [How the system fits
together](https://kokeb-labs.github.io/learn/system/) shows where drivers sit between your firmware, kb-core and the MCU
ports.
