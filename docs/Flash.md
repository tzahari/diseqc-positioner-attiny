# Flashing the ATtiny2313

*English · [Deutsch](Flash.de.md)*

This guide describes how to program the DiSEqC firmware (`diseqc.hex`) into an ATtiny2313 and
how to set the fuses for the 4 MHz crystal. Everything applies to the ATtiny4313 as well
(see section 7).

There are two ways:

| Programmer | Status |
|---|---|
| **Arduino Uno** with the ArduinoISP sketch (section 3) | ✅ tested, on Windows with the batch files and on the Mac with `make` |
| **Flipper Zero** with the AVR Flasher app (section 4) | ⚠️ **not tested yet**, based on the app's source code |

---

## Overview

1. Put the ATtiny2313 with crystal on a breadboard
2. Prepare the programmer and wire it to the chip
3. Test the connection (read the chip signature)
4. **Set the fuses** (once per chip)
5. Flash the firmware
6. Insert the chip into the circuit and test it

On macOS and Linux, all commands are run in a terminal in the project's root folder.

---

## 1. What you need

| Part | Note |
|---|---|
| ATtiny2313 (DIP-20) | |
| 4 MHz crystal + 2 × 22 pF | **Must** already be in place when the fuses are written (see section 5). |
| 100 nF capacitor | between VCC and GND, close to the chip |
| Breadboard, jumper wires | |
| Programmer | Arduino Uno + 10 µF electrolytic capacitor, **or** Flipper Zero |
| Software on macOS | `brew bundle` in the project folder (see [`Brewfile`](../Brewfile)) |
| Software on Linux | Debian/Ubuntu: `sudo apt install gcc-avr avr-libc avrdude make` |
| Software on Windows | see [`windows/README.txt`](../windows/README.txt) |

---

## 2. The chip on the breadboard

```
            ATtiny2313 (top view, notch up)
                    +----U----+
   RESET  ---  1   |         |  20  --- VCC
              2   |         |  19  --- SCK
              3   |         |  18  --- MISO
  Crystal ---  4   |         |  17  --- MOSI
  Crystal ---  5   |         |  16
              6   |         |  15      PB3  button Reference
              7   |         |  14      PB2  button West
              8   |         |  13      PB1  button Stop
              9   |         |  12      PB0  button East
   GND    --- 10   |         |  11      PD6  DiSEqC output
                    +---------+
```

| Part | Connection |
|---|---|
| 4 MHz crystal | between pin **4** (XTAL2) and pin **5** (XTAL1) |
| 22 pF | from pin 4 to GND |
| 22 pF | from pin 5 to GND |
| 100 nF | between pin 20 (VCC) and pin 10 (GND), close to the chip |

RESET, SCK, MISO, MOSI, VCC and GND go to the programmer (section 3 or 4).

### Important

- **Power the chip from the programmer only.** If the chip is programmed inside the finished
  circuit, **no** second supply (e.g. from the power supply) may be connected. Easiest: take
  the chip out for flashing and program it on the breadboard.
- The buttons on PB0–PB3 and the output on PD6 are not needed for flashing. PB5–PB7 (the ISP
  pins) are unused in this circuit.

---

## 3. Arduino Uno as programmer (tested)

An Arduino Uno becomes a programmer with the example sketch **ArduinoISP**.
The layout shows a **Uno R1**: its digital header starts with AREF (no SCL/SDA), and the power
header has 6 pins (no IOREF). On a Uno R3 the pins used are the same.

![Breadboard layout Arduino Uno ↔ ATtiny2313](Steckbrett-ArduinoUno.png)

Labels in German. For printing, open [`Steckbrett-ArduinoUno.html`](Steckbrett-ArduinoUno.html)
in a browser and print it (landscape).

### Wiring

| Uno pin | Signal | Breadboard | ATtiny2313 |
|---|---|---|---|
| 5V | VCC 5 V | top + rail (jumper a10) | pin 20 |
| GND (next to D13) | GND | top − rail | – |
| GND (power header) | GND | bottom − rail (jumper j19) | pin 10 |
| D11 | MOSI | b13 | pin 17 |
| D12 | MISO | c12 | pin 18 |
| D13 | SCK | d11 | pin 19 |
| D10 | RESET | g10 | pin 1 |

The chip runs from the Uno's **5 V** here.

### On Windows (batch files)

The [`windows/`](../windows/) folder contains four batch files for the steps (load ArduinoISP
onto the Uno, test the connection, fuses, flash). The easiest way is the `diseqc-windows-*.zip`
package from the [GitHub releases](https://github.com/tzahari/diseqc-positioner-attiny/releases): it contains the batch files, the firmware
(`diseqc-attiny2313.hex`, `diseqc-attiny4313.hex`) and `ArduinoISP.hex`. Only `avrdude.exe` and
`avrdude.conf` from the [avrdude releases](https://github.com/avrdudes/avrdude/releases)
(Windows x64) have to be added. Copy the folder to the Windows PC and follow
[`windows/README.txt`](../windows/README.txt).

`ArduinoISP.hex` is third-party software (ArduinoISP sketch and Arduino core) and is not covered
by the MIT License of this project, see [`NOTICE.txt`](../NOTICE.txt). Instead of using it, you
can also upload the ArduinoISP sketch with the Arduino IDE (see below). The batch files do the same as the `make` commands below; the background on the fuses
is in section 5.

### On macOS and Linux

**Preparing the Uno:**

1. Open the Arduino IDE: **File → Examples → 11.ArduinoISP → ArduinoISP**.
2. Select board "Arduino Uno" and the port, upload the sketch. **Without** the 10 µF capacitor yet.
3. Then plug the **10 µF electrolytic capacitor** into the Uno: **+ to RESET, − to GND**. It
   prevents the Uno from resetting itself when avrdude connects. (Remove it again before
   uploading another sketch to the Uno later.)
4. Close the Arduino IDE (it would block the port otherwise).

**Commands:** Find the port with `ls /dev/cu.usbmodem*` on macOS (e.g. `/dev/cu.usbmodem1101`)
or `ls /dev/ttyACM*` on Linux (e.g. `/dev/ttyACM0`). The Arduino Uno with ArduinoISP at
19200 baud is the Makefile's default programmer:

```bash
make check      PORT=/dev/cu.usbmodem1101   # signature 0x1e910a
make fuses-read PORT=/dev/cu.usbmodem1101   # new chip: 0x64
make fuses      PORT=/dev/cu.usbmodem1101   # low fuse 0xFD
make fuses-read PORT=/dev/cu.usbmodem1101   # check: 0xfd
make flash      PORT=/dev/cu.usbmodem1101
```

Install the crystal **before** `make fuses` (see section 5). If `arduino_as_isp` does not work,
try `PROGRAMMER=stk500v1`.

**Building the Windows files yourself:** The release files are built automatically by
GitHub Actions (see [`.github/workflows/build.yml`](../.github/workflows/build.yml)). Locally:

```bash
arduino-cli core install arduino:avr@1.8.8   # once
make windows             # build and test the firmware, build ArduinoISP.hex, copy all to windows/
make release            # the same, packaged into dist/ like a GitHub release
```

`ArduinoISP/build.sh` downloads the unmodified example sketch `ArduinoISP.ino` from
[arduino/arduino-examples](https://github.com/arduino/arduino-examples/tree/main/examples/11.ArduinoISP/ArduinoISP)
(fixed commit) and compiles it against the Arduino AVR core 1.8.8. It uses the compiler bundled
with the core if it runs on the machine (Linux x86_64), otherwise `avr-gcc` from Homebrew,
because the bundled compiler does not run on Apple Silicon without Rosetta.

---

## 4. Flipper Zero as programmer (not tested)

> ⚠️ Pinout and protocol are taken from the source code of the Flipper Zero app "AVR Flasher".
> This route has **not been tried in practice** yet. Points that need to be checked on the
> first run are marked with ⚠️.

The Flipper Zero needs the app **AVR Flasher** (Apps → GPIO). If it is missing, install it from the
[Flipper app catalog](https://lab.flipper.net/apps/avr_isp) (or with the Flipper mobile app or
qFlipper). Source code: [flipperzero-good-faps/avr_isp_programmer](https://github.com/flipperdevices/flipperzero-good-faps/tree/dev/avr_isp_programmer).

### Wiring

| Signal | Flipper Zero pin (GPIO header) | ATtiny2313 pin (DIP-20) |
|---|---|---|
| MOSI | **2** (A7) | **17** (PB5) |
| MISO | **3** (A6) | **18** (PB6) |
| SCK | **5** (B3) | **19** (PB7) |
| RESET | **6** (B2) | **1** (RESET) |
| VCC 3.3 V | **9** (3V3) | **20** (VCC) |
| GND | **8**, **11** or **18** (GND) | **10** (GND) |

Optionally a 10 kΩ resistor from pin 1 (RESET) to VCC.

The pin numbers and names are printed on the Flipper Zero case next to the GPIO header.
The AVR Flasher app also has a **Wiring** menu item that shows the connection diagram –
compare with it before powering up for the first time.

### Preparing the Flipper Zero

1. Connect the Flipper Zero to the Mac via USB.
2. **Close qFlipper** if it is running (it would block the connection).
3. On the Flipper Zero: **Apps → GPIO → AVR Flasher → ISP Programmer**.

**Finding the USB port:** Run this command before and after starting ISP Programmer mode:

```bash
ls /dev/cu.usbmodem*
```

The port that **appears** once ISP Programmer mode is running is the right one.
It looks like `/dev/cu.usbmodemflip_Name3` ⚠️ (the exact name depends on the name of the
Flipper Zero).

### Commands

The Flipper Zero presents itself as an STK500v1 programmer:

```bash
make check      PROGRAMMER=stk500v1 BAUD=115200 PORT=/dev/cu.usbmodemflip_XXX   # signature 0x1e910a
make fuses-read PROGRAMMER=stk500v1 BAUD=115200 PORT=/dev/cu.usbmodemflip_XXX   # new chip: 0x64
make fuses      PROGRAMMER=stk500v1 BAUD=115200 PORT=/dev/cu.usbmodemflip_XXX   # low fuse 0xFD
make fuses-read PROGRAMMER=stk500v1 BAUD=115200 PORT=/dev/cu.usbmodemflip_XXX   # check: 0xfd
make flash      PROGRAMMER=stk500v1 BAUD=115200 PORT=/dev/cu.usbmodemflip_XXX
```

⚠️ The baud rate does not really matter over USB, but avrdude requires it. If it does not work,
try `BAUD=19200`.

### "Write chip" mode in the AVR Flasher app

The app can also write firmware directly from the SD card without a Mac. According to the
source code, it writes flash and EEPROM, verifies them, and then writes the fuses and the lock
byte stored in the image (only those that differ from the chip). However, this mode expects an
image that was previously created with "Read chip" from a fully programmed chip, including
**all** fuses (also the high fuse). For a first chip, the **ISP Programmer + avrdude** route
described above is therefore simpler and safer. Once one chip is programmed, "Read chip" and
"Write chip" are a quick way to make copies without a computer.

---

## 5. Fuses

### Why?

A new ATtiny2313 runs from the **internal 8 MHz oscillator divided by 8 = 1 MHz** and ignores
the crystal. The firmware expects exactly **4 MHz** – otherwise the 22 kHz tones and all
timings are wrong and the motor does not react.

The fuses are therefore set once to:

- **Clock source:** external crystal 3–8 MHz
- **CKDIV8 off:** the clock is not divided by 8

The fuses stay in the chip permanently, even when new firmware is flashed later. This is only
needed **once** per chip.

### Which values?

**Only the low fuse** is changed:

| Fuse | Factory | New | Meaning |
|---|---|---|---|
| **Low fuse** | `0x64` | **`0xFD`** | crystal 3–8 MHz, slow start-up, no divide by 8 |
| High fuse | `0xDF` | `0xDF` (do not change) | contains RSTDISBL among others |
| Extended fuse | `0xFF` | `0xFF` (do not change) | |

Breakdown of the low fuse `0xFD` = `1111 1101` (for fuses, 0 means "programmed"/active):

| Bit | Name | Value | Meaning |
|---|---|---|---|
| 7 | CKDIV8 | 1 | divide by 8 **off** |
| 6 | CKOUT | 1 | no clock output on a pin |
| 5–4 | SUT1..0 | 11 | long start-up time for the crystal |
| 3–0 | CKSEL3..0 | 1101 | crystal 3–8 MHz |

### Procedure

1. **Install the crystal.** After the fuses are written, the chip runs *only with the
   crystal*. Without it, it no longer answers the programmer either.
2. Read the current fuses (`make fuses-read …`). A new chip shows `0x64`, `0xdf`, `0xff`
   (low, high, extended).
3. Write the low fuse (`make fuses …`). This runs `avrdude … -U lfuse:w:0xFD:m`; avrdude reads
   the value back and reports `1 byte of lfuse verified`.
4. Check (`make fuses-read …`): the first line must now be `0xfd`, the other two unchanged.

### Keep your hands off the high fuse

The high fuse contains **RSTDISBL** (bit 0) and **DWEN** (bit 7). If one of them is activated
by mistake, the RESET pin is disabled and the chip **can no longer be programmed via ISP**
(only with a high-voltage programmer). That is why `make fuses` writes the low fuse only.

---

## 6. Flashing and testing

`make flash …` (re)builds `diseqc.hex` if needed and writes it into the chip. avrdude then
checks automatically that everything arrived correctly:

```
avrdude: 584 bytes of flash verified
```

To check the firmware in the emulator first: `make test`.

Then:

1. Disconnect the programmer, insert the chip into the DiSEqC circuit.
2. After power-up the firmware waits 1 second.
3. Press the buttons:

| Button | Pin | Command |
|---|---|---|
| East | PB0 (pin 12) | motor drives east |
| Stop | PB1 (pin 13) | motor stops; hold for 3 s: additionally limits off (`E0 31 63`) |
| West | PB2 (pin 14) | motor drives west |
| Reference | PB3 (pin 15) | motor goes to position 0 |

The firmware sends the DiSEqC parity bit as specified (odd parity). The original Bascom program
from the Elektor Labs project always sent it as 1 – the Skymaster DRS-95 does not react to that
at all (see [README](../README.md#bug-in-the-original-program-parity-bit)).

If the motor does not move beyond a certain point in one direction, limits are probably stored
in the motor: holding Stop for 3 seconds disables them.

If a button seems to trigger the wrong action, first check which button is really connected to
which pin (briefly short pins 12–15 to pin 10, GND).

---

## 7. ATtiny4313 instead of ATtiny2313

Same wiring, same fuse values. Append `MCU=attiny4313` to every command:

```bash
make clean
make check      MCU=attiny4313 …   # signature 0x1e920d
make fuses      MCU=attiny4313 …
make flash      MCU=attiny4313 …
```

`make clean` is important so that `diseqc.hex` is rebuilt for the right chip.
On Windows, change `set MCU=t2313` to `set MCU=t4313` in `windows/_settings.bat`; step 4 then
automatically uses `diseqc-attiny4313.hex`.

---

## 8. Troubleshooting

| Message / behaviour | Possible cause | Fix |
|---|---|---|
| `cannot open port` | Wrong port, or another program (Arduino IDE, qFlipper) has the port open | Find the port again, close the other program |
| Uno: `not in sync` while loading ArduinoISP | 10 µF capacitor plugged in | Remove it and try again |
| Uno: `not in sync` / `programmer is not responding` afterwards | 10 µF capacitor missing or reversed, ArduinoISP not loaded | Plug it in (+ to RESET), load ArduinoISP |
| Flipper Zero: `not in sync` / `programmer is not responding` | Flipper Zero not in ISP Programmer mode | Restart AVR Flasher → ISP Programmer |
| `device signature = 0x000000` | Wiring, no power | Check all 6 wires, especially RESET and GND |
| `device signature = 0xffffff` | MISO/MOSI swapped or chip without clock | Check MOSI/MISO; after writing the fuses: check crystal and 22 pF capacitors |
| Signature ok, but fuses were written with a wrong value | Typo | As long as RESET is active, simply write the correct value again |
| Chip no longer answers after writing the fuses | Crystal missing or not oscillating | Check crystal/capacitors. ⚠️ With the Flipper Zero, according to the app's source code, pin 4 (A4) outputs a 4 MHz clock. Connect it to ATtiny pin 5 (XTAL1); the chip should then answer again and the fuses can be corrected. |
| Motor does not react, chip is running | Fuses not set (chip runs at 1 MHz) | `make fuses-read` – the low fuse must be `0xfd` |
