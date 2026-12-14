# DiSEqC-Motorsteuerung mit ATtiny2313

*[English](README.md) · Deutsch*

[![Build](https://github.com/tzahari/diseqc-positioner-attiny/actions/workflows/build.yml/badge.svg)](https://github.com/tzahari/diseqc-positioner-attiny/actions/workflows/build.yml)

Kleine Steuerung für einen DiSEqC-1.2-Satellitenmotor (Positioner) mit vier Tastern:
**Ost**, **Stopp**, **West** und **Referenz** (fahre auf Position 0). Ein ATtiny2313 oder
ATtiny4313 erzeugt die 22-kHz-DiSEqC-Signale direkt auf dem Koaxkabel. Ein Receiver ist dafür
nicht nötig.

Getestet mit einem **Skymaster DRS-95** an 18 V.

## Funktionen

| Taster | Pin | DiSEqC-Befehl |
|---|---|---|
| Ost | PB0 (Pin 12) | `E0 31 68 00`: Drive East, Dauerfahrt |
| Stopp | PB1 (Pin 13) | `E0 31 60`: Halt |
| Stopp 3 s halten | PB1 (Pin 13) | zusätzlich `E0 31 63`: Limits Off (gespeicherte Endlagen aus) |
| West | PB2 (Pin 14) | `E0 31 69 00`: Drive West, Dauerfahrt |
| Referenz | PB3 (Pin 15) | `E0 31 6B 00`: Goto Position 0 |

Die Taster schalten gegen GND (interne Pull-ups). Der DiSEqC-Ausgang ist PD6 (Pin 11).
Das Paritätsbit wird nach Spezifikation als ungerade Parität gesendet.

![Schaltplan](docs/Schaltplan-Referenz.png)

## Inhalt

| Pfad | Inhalt |
|---|---|
| [`diseqc.c`](diseqc.c) | Firmware (avr-gcc) |
| [`Makefile`](Makefile) | Bauen, Fuses setzen, Flashen, Test |
| [`Brewfile`](Brewfile) | Benötigte Homebrew-Pakete (macOS) |
| [`test/`](test/) | Emulator-Test mit simavr: dekodiert die erzeugten Signale und prüft Bytes, Parität und Timing |
| [`docs/Schaltplan-Referenz.png`](docs/Schaltplan-Referenz.png) | Schaltplan |
| [`docs/Flash.de.md`](docs/Flash.de.md) | Anleitung zum Flashen mit Flipper Zero oder Arduino Uno (als ISP) |
| [`docs/Steckbrett-*.png`](docs/) | Steckbrett-Aufbau zum Flashen |
| [`windows/`](windows/) | Batch-Dateien zum Flashen unter Windows mit einem Arduino Uno ([LIESMICH](windows/LIESMICH.txt)) |
| [`ArduinoISP/`](ArduinoISP/) | Build-Skript für den Uno-Programmer. Den [ArduinoISP-Sketch](https://github.com/arduino/arduino-examples/tree/main/examples/11.ArduinoISP/ArduinoISP) lädt es von Arduino herunter. |
| [`.github/workflows/`](.github/workflows/) | GitHub Actions: Bauen und Testen bei jedem Push, Release bei Tags `v*` |
| [`NOTICE.txt`](NOTICE.txt), [`licenses/`](licenses/) | Lizenzen des Fremdcodes in den fertigen Binärdateien |

## Bauen und Flashen

Voraussetzungen:

```bash
brew bundle                                                    # macOS, siehe Brewfile
sudo apt install gcc-avr avr-libc avrdude simavr libsimavr-dev libelf-dev make   # Debian/Ubuntu
```

```bash
make                      # diseqc.hex für ATtiny2313
make MCU=attiny4313       # oder für ATtiny4313
make test                 # Emulator-Test
make fuses PORT=...       # einmalig: externer 4-MHz-Quarz
make flash PORT=...       # Standard-Programmer: Arduino Uno mit ArduinoISP
```

Fertige `.hex`-Dateien und das Windows-Paket liegen unter [Releases](../../releases).
GitHub Actions baut und testet sie aus dem getaggten Quellstand. Einzelheiten zu Programmer,
Verkabelung und Fuses stehen in [`docs/Flash.de.md`](docs/Flash.de.md).

Das Release enthält auch `ArduinoISP.hex`, das einen Arduino Uno zum Programmer macht. Das ist
Fremdsoftware (ArduinoISP-Sketch, BSD; Arduino-AVR-Core, LGPL 2.1) und fällt **nicht** unter die
MIT-Lizenz dieses Projekts, siehe [`NOTICE.txt`](NOTICE.txt).

## Hardware-Hinweise

- Ohne Quarz läuft der ATtiny mit falschem Takt, dann stimmt die 22-kHz-Frequenz nicht.
  Die Low Fuse muss auf `0xFD` stehen.
- Die DiSEqC-Spezifikation empfiehlt eine Induktivität (ca. 1 mH) parallel zum
  15-Ω-Einkoppelwiderstand. Ohne sie fallen bei laufendem Motor (ca. 350 mA) über 5 V am Widerstand ab.
- Wenn ein Motor scheinbar falsch reagiert, zuerst prüfen, welcher Taster wirklich an welchem
  Pin hängt (Pins 12–15 kurz gegen GND, Pin 10, tippen).

## Fehler im ursprünglichen Programm: Paritätsbit

Das Bascom-Programm aus dem Elektor-Labs-Projekt (siehe unten) sendet nach jedem Byte das
Paritätsbit immer als **1**. Die DiSEqC-Spezifikation verlangt aber **ungerade Parität**: Das
Paritätsbit wird so gewählt, dass die 8 Datenbits zusammen mit dem Paritätsbit eine ungerade
Anzahl von Einsen enthalten.

Dadurch sendet das ursprüngliche Programm in jedem Befehl ein falsches Paritätsbit, zum Beispiel:

| Byte | Bits | Einsen | Richtiges Paritätsbit | Ursprüngliches Programm |
|---|---|---|---|---|
| `E0` (Framing) | `1110 0000` | 3 | 0 | 1 ✗ |
| `31` (Adresse) | `0011 0001` | 3 | 0 | 1 ✗ |
| `68` (Drive East) | `0110 1000` | 3 | 0 | 1 ✗ |
| `69` (Drive West) | `0110 1001` | 4 | 1 | 1 ✓ |
| `60` (Halt) | `0110 0000` | 2 | 1 | 1 ✓ |
| `6B` (Goto) | `0110 1011` | 5 | 0 | 1 ✗ |
| `00` (Daten) | `0000 0000` | 0 | 1 | 1 ✓ |

Weil das Framing-Byte `E0` und die Adresse `31` in jedem Befehl vorkommen, ist **kein einziger
Befehl** korrekt. Manche Motoren ignorieren das Paritätsbit offenbar, mit ihnen kann das
ursprüngliche Programm funktionieren. Der **Skymaster DRS-95** prüft es: Mit einer Testversion,
die das alte Verhalten nachbildet, hat der Motor überhaupt nicht reagiert. Mit korrekter
Parität funktioniert er.

Diese Firmware berechnet das Paritätsbit für jedes Byte (`send_byte()` in [`diseqc.c`](diseqc.c)),
und der Emulator-Test prüft es.

## Herkunft und Quellen

Die Schaltungsidee stammt aus dem Elektor-Labs-Projekt
[„DiSEqC control for dish antenna / Steuerung für Sat-Motoren“](https://www.elektormagazine.de/labs/diseqc-control-for-dish-antenna-steuerung-fur-sat-motoren)
von *funkhaus* (2015). Dessen Bascom-Programm ist hier **nicht** enthalten. Diese Firmware ist
eine eigenständige Implementierung in C nach der DiSEqC-Spezifikation. Die Hardware bleibt zu
dem Elektor-Projekt kompatibel (gleiche Pins, 4-MHz-Quarz).

Spezifikationen von Eutelsat (Kopien des Internet Archive, die Originallinks sind nicht mehr erreichbar):

- [DiSEqC Bus Functional Specification 4.2](https://web.archive.org/web/20170829183000/http://www.eutelsat.com/files/contributed/satellites/pdf/Diseqc/Reference%20docs/bus_spec.pdf)
- [DiSEqC Positioner Application Note 1.0](https://web.archive.org/web/20181112023940/https://www.eutelsat.com/files/contributed/satellites/pdf/Diseqc/associated%20docs/positioner_appli_notice.pdf)

DiSEqC™ ist eine Marke von Eutelsat.

Der C-Code, der Test und die Anleitungen wurden mit [Claude](https://claude.ai) (Anthropic)
erstellt und an echter Hardware getestet.

## Lizenz

[MIT](LICENSE). Fremdcode in den fertigen Binärdateien: siehe [`NOTICE.txt`](NOTICE.txt).
