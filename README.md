# DiSEqC positioner control with an ATtiny2313

*English · [Deutsch](README.de.md)*

[![Build](https://github.com/tzahari/diseqc-positioner-attiny/actions/workflows/build.yml/badge.svg)](https://github.com/tzahari/diseqc-positioner-attiny/actions/workflows/build.yml)

A small controller for a DiSEqC 1.2 satellite dish motor (positioner) with four buttons:
**East**, **Stop**, **West** and **Reference** (go to position 0). An ATtiny2313 or ATtiny4313
generates the 22 kHz DiSEqC signals directly on the coax cable. No receiver is needed.

Tested with a **Skymaster DRS-95** at 18 V.

## Features

| Button | Pin | DiSEqC command |
|---|---|---|
| East | PB0 (pin 12) | `E0 31 68 00`: Drive East, continuous |
| Stop | PB1 (pin 13) | `E0 31 60`: Halt |
| Hold Stop for 3 s | PB1 (pin 13) | additionally `E0 31 63`: Limits Off (clears stored soft limits) |
| West | PB2 (pin 14) | `E0 31 69 00`: Drive West, continuous |
| Reference | PB3 (pin 15) | `E0 31 6B 00`: Goto Position 0 |

The buttons switch to GND (internal pull-ups). The DiSEqC output is PD6 (pin 11).
The parity bit is sent as odd parity, as the specification requires.

![Schematic](docs/Schaltplan-Referenz.png)

## Contents

| Path | Content |
|---|---|
| [`diseqc.c`](diseqc.c) | Firmware (avr-gcc) |
| [`Makefile`](Makefile) | Build, set fuses, flash, test |
| [`Brewfile`](Brewfile) | Required Homebrew packages (macOS) |
| [`test/`](test/) | Emulator test with simavr: decodes the generated signals and checks bytes, parity and timing |
| [`docs/Schaltplan-Referenz.png`](docs/Schaltplan-Referenz.png) | Schematic (German labels) |
| [`docs/Flash.md`](docs/Flash.md) | How to flash with Flipper Zero or Arduino Uno (as ISP) |
| [`docs/Steckbrett-*.png`](docs/) | Breadboard layouts for flashing |
| [`windows/`](windows/) | Batch files for flashing on Windows with an Arduino Uno ([README](windows/README.txt)) |
| [`ArduinoISP/`](ArduinoISP/) | Build script for the Uno programmer. It downloads the [ArduinoISP sketch](https://github.com/arduino/arduino-examples/tree/main/examples/11.ArduinoISP/ArduinoISP) from Arduino. |
| [`.github/workflows/`](.github/workflows/) | GitHub Actions: build and test on every push, create the release for tags `v*` |
| [`NOTICE.txt`](NOTICE.txt), [`licenses/`](licenses/) | Licenses of the third-party code in the prebuilt binaries |

## Building and flashing

Requirements:

```bash
brew bundle                                                    # macOS, see Brewfile
sudo apt install gcc-avr avr-libc avrdude simavr libsimavr-dev libelf-dev make   # Debian/Ubuntu
```

```bash
make                      # diseqc.hex for ATtiny2313
make MCU=attiny4313       # or for ATtiny4313
make test                 # emulator test
make fuses PORT=...       # once: external 4 MHz crystal
make flash PORT=...       # default programmer: Arduino Uno with ArduinoISP
```

Prebuilt `.hex` files and the Windows package are available under [Releases](../../releases).
They are built and tested by GitHub Actions from the tagged source. Details on programmers,
wiring and fuses are in [`docs/Flash.md`](docs/Flash.md).

The release also contains `ArduinoISP.hex`, which turns an Arduino Uno into a programmer. It is
third-party software (ArduinoISP sketch, BSD; Arduino AVR core, LGPL 2.1) and is **not** covered
by the MIT License of this project, see [`NOTICE.txt`](NOTICE.txt).

## Hardware notes

- Without the crystal, the ATtiny runs at the wrong clock and the 22 kHz frequency is off.
  The low fuse must be set to `0xFD`.
- The DiSEqC specification recommends an inductor (approx. 1 mH) in parallel with the 15 Ω
  coupling resistor. Without it, more than 5 V drop across the resistor while the motor is
  running (approx. 350 mA).
- If a motor seems to react wrongly, first check which button is really connected to which pin
  (briefly short pins 12–15 to GND, pin 10).

## Bug in the original program: parity bit

The Bascom program from the Elektor Labs project (see below) always sends the parity bit after
each byte as **1**. The DiSEqC specification requires **odd parity**: the parity bit is chosen
so that the 8 data bits plus the parity bit contain an odd number of ones.

As a result, the original program sends a wrong parity bit in every command, for example:

| Byte | Bits | Ones | Correct parity bit | Original program |
|---|---|---|---|---|
| `E0` (framing) | `1110 0000` | 3 | 0 | 1 ✗ |
| `31` (address) | `0011 0001` | 3 | 0 | 1 ✗ |
| `68` (Drive East) | `0110 1000` | 3 | 0 | 1 ✗ |
| `69` (Drive West) | `0110 1001` | 4 | 1 | 1 ✓ |
| `60` (Halt) | `0110 0000` | 2 | 1 | 1 ✓ |
| `6B` (Goto) | `0110 1011` | 5 | 0 | 1 ✗ |
| `00` (data) | `0000 0000` | 0 | 1 | 1 ✓ |

Since the framing byte `E0` and the address `31` are part of every command, **no command** is
correct. Some motors apparently ignore the parity bit, so the original program may work with
them. The **Skymaster DRS-95** checks it: with a test build that reproduces the original
behaviour, the motor did not react at all. With correct parity it works.

This firmware calculates the parity bit for each byte (`send_byte()` in [`diseqc.c`](diseqc.c)),
and the emulator test checks it.

## Origin and sources

The circuit idea comes from the Elektor Labs project
["DiSEqC control for dish antenna / Steuerung für Sat-Motoren"](https://www.elektormagazine.de/labs/diseqc-control-for-dish-antenna-steuerung-fur-sat-motoren)
by *funkhaus* (2015). Its Bascom program is **not** included here. This firmware is an
independent C implementation based on the DiSEqC specification. The hardware remains compatible
with the Elektor project (same pins, 4 MHz crystal).

Eutelsat specifications (Internet Archive copies, the original links are no longer available):

- [DiSEqC Bus Functional Specification 4.2](https://web.archive.org/web/20170829183000/http://www.eutelsat.com/files/contributed/satellites/pdf/Diseqc/Reference%20docs/bus_spec.pdf)
- [DiSEqC Positioner Application Note 1.0](https://web.archive.org/web/20181112023940/https://www.eutelsat.com/files/contributed/satellites/pdf/Diseqc/associated%20docs/positioner_appli_notice.pdf)

DiSEqC™ is a trademark of Eutelsat.

The C code, the test and the documentation were created with [Claude](https://claude.ai)
(Anthropic) and tested on real hardware.

## License

[MIT](LICENSE). Third-party code in the prebuilt binaries: see [`NOTICE.txt`](NOTICE.txt).
