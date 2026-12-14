# ATtiny2313 flashen

*[English](Flash.md) · Deutsch*

Diese Anleitung beschreibt, wie das DiSEqC-Programm (`diseqc.hex`) auf einen ATtiny2313
gebracht wird und wie die Fuses für den 4‑MHz-Quarz eingestellt werden. Für den ATtiny4313 gilt
alles genauso (siehe Abschnitt 7).

Es gibt zwei Wege:

| Programmer | Stand |
|---|---|
| **Arduino Uno** mit dem Sketch ArduinoISP (Abschnitt 3) | ✅ getestet, unter Windows mit den Batch-Dateien und am Mac mit `make` |
| **Flipper Zero** mit der App AVR Flasher (Abschnitt 4) | ⚠️ **noch nicht getestet**, nach dem Quelltext der App |

---

## Übersicht

1. ATtiny2313 mit Quarz auf ein Steckbrett setzen
2. Programmer vorbereiten und mit dem Chip verkabeln
3. Verbindung testen (Chip-Signatur lesen)
4. **Fuses einstellen** (einmalig pro Chip)
5. Programm flashen
6. Chip in die Schaltung einsetzen und testen

Unter macOS und Linux werden alle Befehle im Terminal im Hauptordner des Projekts ausgeführt.

---

## 1. Was man braucht

| Teil | Bemerkung |
|---|---|
| ATtiny2313 (DIP-20) | |
| Quarz 4 MHz + 2 × 22 pF | **Muss** beim Fuse-Schreiben schon eingebaut sein (siehe Abschnitt 5). |
| Kondensator 100 nF | zwischen VCC und GND, nah am Chip |
| Steckbrett, Steckkabel | |
| Programmer | Arduino Uno + Elko 10 µF, **oder** Flipper Zero |
| Software unter macOS | `brew bundle` im Projektordner (siehe [`Brewfile`](../Brewfile)) |
| Software unter Linux | Debian/Ubuntu: `sudo apt install gcc-avr avr-libc avrdude make` |
| Software unter Windows | siehe [`windows/LIESMICH.txt`](../windows/LIESMICH.txt) |

---

## 2. Der Chip auf dem Steckbrett

```
            ATtiny2313 (Draufsicht, Kerbe oben)
                    +----U----+
   RESET  ---  1   |         |  20  --- VCC
              2   |         |  19  --- SCK
              3   |         |  18  --- MISO
  Quarz   ---  4   |         |  17  --- MOSI
  Quarz   ---  5   |         |  16
              6   |         |  15      PB3  Taster Referenz
              7   |         |  14      PB2  Taster West
              8   |         |  13      PB1  Taster Stopp
              9   |         |  12      PB0  Taster Ost
   GND    --- 10   |         |  11      PD6  DiSEqC-Ausgang
                    +---------+
```

| Bauteil | Anschluss |
|---|---|
| Quarz 4 MHz | zwischen Pin **4** (XTAL2) und Pin **5** (XTAL1) |
| 22 pF | von Pin 4 nach GND |
| 22 pF | von Pin 5 nach GND |
| 100 nF | zwischen Pin 20 (VCC) und Pin 10 (GND), nah am Chip |

RESET, SCK, MISO, MOSI, VCC und GND gehen zum Programmer (Abschnitt 3 oder 4).

### Wichtig

- **Den Chip nur vom Programmer versorgen.** Wenn der Chip in der fertigen Schaltung
  programmiert werden soll, darf dort **keine** zweite Spannung (z. B. vom Netzteil) anliegen.
  Am einfachsten: Chip zum Flashen herausnehmen und auf dem Steckbrett programmieren.
- Die Taster an PB0–PB3 und der Ausgang PD6 werden zum Flashen nicht gebraucht. PB5–PB7 (die
  ISP-Pins) sind in unserer Schaltung frei.

---

## 3. Arduino Uno als Programmer (getestet)

Ein Arduino Uno wird mit dem Beispiel-Sketch **ArduinoISP** zum Programmer.
Der Plan zeigt einen **Uno R1**: Dessen Digitalleiste beginnt mit AREF (ohne SCL/SDA), die
Power-Leiste hat 6 Pins (ohne IOREF). Bei einem Uno R3 sind die benutzten Pins dieselben.

![Steckbrett-Aufbau Arduino Uno ↔ ATtiny2313](Steckbrett-ArduinoUno.png)

Zum Ausdrucken [`Steckbrett-ArduinoUno.html`](Steckbrett-ArduinoUno.html) im Browser öffnen und
drucken (Querformat).

### Verkabelung

| Uno-Pin | Signal | Steckbrett | ATtiny2313 |
|---|---|---|---|
| 5V | VCC 5 V | Schiene + oben (Brücke a10) | Pin 20 |
| GND (neben D13) | GND | Schiene − oben | – |
| GND (Power-Leiste) | GND | Schiene − unten (Brücke j19) | Pin 10 |
| D11 | MOSI | b13 | Pin 17 |
| D12 | MISO | c12 | Pin 18 |
| D13 | SCK | d11 | Pin 19 |
| D10 | RESET | g10 | Pin 1 |

Der Chip läuft hier mit **5 V** vom Uno.

### Unter Windows (Batch-Dateien)

Der Ordner [`windows/`](../windows/) enthält vier Batch-Dateien für die Schritte (ArduinoISP auf
den Uno laden, Verbindung testen, Fuses, Flashen). Am einfachsten ist das Paket
`diseqc-windows-*.zip` aus den [GitHub-Releases](https://github.com/tzahari/diseqc-positioner-attiny/releases): Es enthält die
Batch-Dateien, die Firmware (`diseqc-attiny2313.hex`, `diseqc-attiny4313.hex`) und
`ArduinoISP.hex`. Dazu kommen nur noch `avrdude.exe` und `avrdude.conf` aus den
[avrdude-Releases](https://github.com/avrdudes/avrdude/releases) (Windows x64). Den Ordner auf
den Windows-Rechner kopieren und [`windows/LIESMICH.txt`](../windows/LIESMICH.txt) folgen.

`ArduinoISP.hex` ist Fremdsoftware (ArduinoISP-Sketch und Arduino-Core) und fällt nicht unter die
MIT-Lizenz dieses Projekts, siehe [`NOTICE.txt`](../NOTICE.txt). Stattdessen kann man den
ArduinoISP-Sketch auch mit der Arduino IDE hochladen (siehe unten). Die Batch-Dateien machen dasselbe wie die `make`-Befehle unten; Hintergründe zu den
Fuses stehen in Abschnitt 5.

### Unter macOS und Linux

**Uno vorbereiten:**

1. Arduino IDE öffnen: **Datei → Beispiele → 11.ArduinoISP → ArduinoISP**.
2. Board „Arduino Uno“ und Port wählen, Sketch hochladen. **Noch ohne** 10‑µF-Elko.
3. Danach den **10‑µF-Elko** am Uno stecken: **+ an RESET, − an GND**. Er verhindert, dass
   sich der Uno beim Verbinden mit avrdude selbst zurücksetzt. (Für ein späteres neues Hochladen
   eines Sketches auf den Uno den Elko wieder entfernen.)
4. Arduino IDE schließen (sie belegt sonst den Port).

**Befehle:** Port ermitteln mit `ls /dev/cu.usbmodem*` unter macOS (z. B.
`/dev/cu.usbmodem1101`) bzw. `ls /dev/ttyACM*` unter Linux (z. B. `/dev/ttyACM0`). Der Arduino
Uno mit ArduinoISP und 19200 Baud ist die Voreinstellung im Makefile:

```bash
make check      PORT=/dev/cu.usbmodem1101   # Signatur 0x1e910a
make fuses-read PORT=/dev/cu.usbmodem1101   # neuer Chip: 0x64
make fuses      PORT=/dev/cu.usbmodem1101   # Low Fuse 0xFD
make fuses-read PORT=/dev/cu.usbmodem1101   # Kontrolle: 0xfd
make flash      PORT=/dev/cu.usbmodem1101
```

Den Quarz **vor** `make fuses` einbauen (siehe Abschnitt 5). Falls `arduino_as_isp` nicht
klappt: `PROGRAMMER=stk500v1` versuchen.

**Windows-Dateien selbst bauen:** Die Release-Dateien baut GitHub Actions automatisch (siehe
[`.github/workflows/build.yml`](../.github/workflows/build.yml)). Lokal:

```bash
arduino-cli core install arduino:avr@1.8.8   # einmalig
make windows             # Firmware bauen und testen, ArduinoISP.hex bauen, alles nach windows/
make release             # dasselbe, als Paket in dist/ wie bei einem GitHub-Release
```

`ArduinoISP/build.sh` lädt den unveränderten Beispiel-Sketch `ArduinoISP.ino` aus
[arduino/arduino-examples](https://github.com/arduino/arduino-examples/tree/main/examples/11.ArduinoISP/ArduinoISP)
(fester Commit) herunter und übersetzt ihn gegen den Arduino-AVR-Core 1.8.8. Dabei nimmt es den
Compiler aus dem Core, wenn er auf dem Rechner läuft (Linux x86_64), sonst `avr-gcc` aus
Homebrew, weil der mitgelieferte Compiler auf Apple Silicon ohne Rosetta nicht läuft.

---

## 4. Flipper Zero als Programmer (nicht getestet)

> ⚠️ Pinbelegung und Protokoll stammen aus dem Quelltext der Flipper-Zero-App „AVR Flasher“.
> Dieser Weg ist **noch nicht praktisch ausprobiert**. Stellen, die beim ersten Durchlauf
> geprüft werden müssen, sind mit ⚠️ markiert.

Der Flipper Zero braucht die App **AVR Flasher** (Apps → GPIO). Falls sie fehlt: aus dem
[Flipper-App-Katalog](https://lab.flipper.net/apps/avr_isp) installieren (oder über die
Flipper-App am Handy bzw. qFlipper). Quelltext: [flipperzero-good-faps/avr_isp_programmer](https://github.com/flipperdevices/flipperzero-good-faps/tree/dev/avr_isp_programmer).

### Verkabelung

| Signal | Flipper-Zero-Pin (GPIO-Leiste) | ATtiny2313-Pin (DIP-20) |
|---|---|---|
| MOSI | **2** (A7) | **17** (PB5) |
| MISO | **3** (A6) | **18** (PB6) |
| SCK | **5** (B3) | **19** (PB7) |
| RESET | **6** (B2) | **1** (RESET) |
| VCC 3,3 V | **9** (3V3) | **20** (VCC) |
| GND | **8**, **11** oder **18** (GND) | **10** (GND) |

Optional ein 10‑kΩ-Widerstand von Pin 1 (RESET) nach VCC.

Die Pinnummern und -namen sind auf dem Gehäuse des Flipper Zero an der GPIO-Leiste aufgedruckt.
In der App AVR Flasher gibt es außerdem einen Menüpunkt **Wiring**, der das Anschlussbild
zeigt – vor dem ersten Einschalten dort vergleichen.

### Flipper Zero vorbereiten

1. Flipper Zero per USB an den Mac anschließen.
2. **qFlipper schließen**, falls es läuft (es belegt sonst die Verbindung).
3. Am Flipper Zero: **Apps → GPIO → AVR Flasher → ISP Programmer**.

**USB-Port ermitteln:** Vor und nach dem Start des ISP-Programmer-Modus jeweils diesen Befehl
ausführen:

```bash
ls /dev/cu.usbmodem*
```

Der Port, der **neu hinzukommt**, sobald der ISP-Programmer-Modus läuft, ist der richtige.
Er sieht etwa so aus: `/dev/cu.usbmodemflip_Name3` ⚠️ (der genaue Name hängt vom Namen
des Flipper Zero ab).

### Befehle

Der Flipper Zero meldet sich als STK500v1-Programmer:

```bash
make check      PROGRAMMER=stk500v1 BAUD=115200 PORT=/dev/cu.usbmodemflip_XXX   # Signatur 0x1e910a
make fuses-read PROGRAMMER=stk500v1 BAUD=115200 PORT=/dev/cu.usbmodemflip_XXX   # neuer Chip: 0x64
make fuses      PROGRAMMER=stk500v1 BAUD=115200 PORT=/dev/cu.usbmodemflip_XXX   # Low Fuse 0xFD
make fuses-read PROGRAMMER=stk500v1 BAUD=115200 PORT=/dev/cu.usbmodemflip_XXX   # Kontrolle: 0xfd
make flash      PROGRAMMER=stk500v1 BAUD=115200 PORT=/dev/cu.usbmodemflip_XXX
```

⚠️ Die Baudrate ist bei USB eigentlich egal, avrdude verlangt sie aber. Falls es nicht klappt,
`BAUD=19200` versuchen.

### Modus „Write chip“ in der App AVR Flasher

Die App kann Programme auch ohne Mac direkt von der SD-Karte schreiben. Laut Quelltext
schreibt sie dabei Flash und EEPROM, prüft beides und schreibt danach die im Abbild
gespeicherten Fuses und das Lock-Byte (nur die, die vom Chip abweichen). Dieser Modus erwartet
aber ein Abbild, das vorher mit „Read chip“ von einem fertig programmierten Chip erstellt wurde,
und zwar mit **allen** Fuses (auch der High Fuse). Für den ersten Chip ist der oben beschriebene
Weg über **ISP Programmer + avrdude** deshalb einfacher und sicherer. Ist ein Chip fertig, kann
man mit „Read chip“ und „Write chip“ ohne Rechner schnell Kopien davon herstellen.

---

## 5. Fuses

### Warum?

Ein neuer ATtiny2313 läuft ab Werk mit dem **internen 8‑MHz-Oszillator, geteilt durch 8 =
1 MHz** und ignoriert den Quarz. Unser Programm erwartet aber genau **4 MHz** – sonst stimmen
die 22‑kHz-Töne und alle Zeiten nicht, und der Motor reagiert nicht.

Mit den Fuses wird deshalb einmalig eingestellt:

- **Taktquelle:** externer Quarz 3–8 MHz
- **CKDIV8 aus:** Takt wird nicht durch 8 geteilt

Die Fuses bleiben dauerhaft im Chip gespeichert, auch wenn später ein neues Programm
geflasht wird. Pro Chip ist das also nur **einmal** nötig.

### Welche Werte?

Es wird **nur die Low Fuse** geändert:

| Fuse | Ab Werk | Neu | Bedeutung |
|---|---|---|---|
| **Low Fuse** | `0x64` | **`0xFD`** | Quarz 3–8 MHz, langsamer Anlauf, kein Teiler durch 8 |
| High Fuse | `0xDF` | `0xDF` (nicht ändern) | enthält u. a. RSTDISBL |
| Extended Fuse | `0xFF` | `0xFF` (nicht ändern) | |

Aufschlüsselung der Low Fuse `0xFD` = `1111 1101` (bei Fuses heißt 0 = „aktiv“):

| Bit | Name | Wert | Bedeutung |
|---|---|---|---|
| 7 | CKDIV8 | 1 | Teiler durch 8 **aus** |
| 6 | CKOUT | 1 | Takt nicht an einem Pin ausgeben |
| 5–4 | SUT1..0 | 11 | lange Anlaufzeit für den Quarz |
| 3–0 | CKSEL3..0 | 1101 | Quarz 3–8 MHz |

### Ablauf

1. **Quarz einbauen.** Nach dem Fuse-Schreiben läuft der Chip *nur noch mit Quarz*. Ohne
   Quarz antwortet er auch dem Programmer nicht mehr.
2. Aktuelle Fuses lesen (`make fuses-read …`). Ein neuer Chip zeigt `0x64`, `0xdf`, `0xff`
   (Low, High, Extended).
3. Low Fuse schreiben (`make fuses …`). Das führt `avrdude … -U lfuse:w:0xFD:m` aus; avrdude
   liest den Wert zurück und meldet `1 byte of lfuse verified`.
4. Kontrolle (`make fuses-read …`): Jetzt muss als erste Zeile `0xfd` erscheinen, die anderen
   beiden unverändert.

### Finger weg von der High Fuse

Die High Fuse enthält **RSTDISBL** (Bit 0) und **DWEN** (Bit 7). Wird eine davon
versehentlich aktiviert, wird der RESET-Pin abgeschaltet und der Chip lässt sich **per ISP
nicht mehr programmieren** (nur noch mit einem Hochvolt-Programmer). Deshalb schreibt
`make fuses` ausschließlich die Low Fuse.

---

## 6. Flashen und Testen

`make flash …` baut `diseqc.hex` (falls nötig) neu und schreibt es in den Chip. avrdude prüft
danach automatisch, ob alles korrekt angekommen ist:

```
avrdude: 584 bytes of flash verified
```

Wer das Programm vorher im Emulator prüfen möchte: `make test`.

Danach:

1. Programmer abziehen, Chip in die DiSEqC-Schaltung einsetzen.
2. Nach dem Einschalten wartet das Programm 1 Sekunde.
3. Taster drücken:

| Taster | Pin | Befehl |
|---|---|---|
| Ost | PB0 (Pin 12) | Motor fährt nach Osten |
| Stopp | PB1 (Pin 13) | Motor hält an; 3 s halten: zusätzlich Endlagen aus (`E0 31 63`) |
| West | PB2 (Pin 14) | Motor fährt nach Westen |
| Referenz | PB3 (Pin 15) | Motor fährt auf Position 0 |

Das Programm sendet das DiSEqC-Paritätsbit nach Spezifikation (ungerade Parität). Das ursprüngliche
Bascom-Programm aus dem Elektor-Labs-Projekt hat es immer als 1 gesendet – darauf reagiert der
Skymaster DRS-95 gar nicht (siehe [README](../README.de.md#fehler-im-ursprünglichen-programm-paritätsbit)).

Fährt der Motor in eine Richtung nicht über einen bestimmten Punkt hinaus, sind im Motor
wahrscheinlich Endlagen gespeichert: Stopp 3 Sekunden halten schaltet sie ab.

Scheint ein Taster das Falsche auszulösen, zuerst prüfen, welcher Taster wirklich an welchem
Pin hängt (Pins 12–15 kurz gegen Pin 10, GND, tippen).

---

## 7. ATtiny4313 statt ATtiny2313

Gleiche Verkabelung, gleiche Fuse-Werte. Bei jedem Befehl `MCU=attiny4313` anhängen:

```bash
make clean
make check      MCU=attiny4313 …   # Signatur 0x1e920d
make fuses      MCU=attiny4313 …
make flash      MCU=attiny4313 …
```

`make clean` ist wichtig, damit `diseqc.hex` für den richtigen Chip neu gebaut wird.
Unter Windows in `windows/_settings.bat` `set MCU=t2313` in `set MCU=t4313` ändern;
Schritt 4 nimmt dann automatisch `diseqc-attiny4313.hex`.

---

## 8. Fehlerbehebung

| Meldung / Verhalten | Mögliche Ursache | Lösung |
|---|---|---|
| `cannot open port` | Falscher Port, oder ein anderes Programm (Arduino IDE, qFlipper) hat den Port offen | Port neu ermitteln, anderes Programm schließen |
| Uno: `not in sync` beim Laden von ArduinoISP | 10‑µF-Elko gesteckt | Entfernen und neu versuchen |
| Uno: `not in sync` / `programmer is not responding` danach | 10‑µF-Elko fehlt oder falsch herum, ArduinoISP nicht geladen | Elko stecken (+ an RESET), ArduinoISP laden |
| Flipper Zero: `not in sync` / `programmer is not responding` | Flipper Zero nicht im ISP-Programmer-Modus | App AVR Flasher → ISP Programmer neu starten |
| `device signature = 0x000000` | Verkabelung, keine Versorgung | Alle 6 Leitungen prüfen, besonders RESET und GND |
| `device signature = 0xffffff` | MISO/MOSI vertauscht oder Chip ohne Takt | MOSI/MISO prüfen; nach dem Fuse-Schreiben: Quarz und 22‑pF-Kondensatoren prüfen |
| Signatur ok, aber Fuses wurden auf einen falschen Wert geschrieben | Tippfehler | Solange RESET aktiv ist, einfach mit dem richtigen Wert erneut schreiben |
| Chip antwortet nach dem Fuse-Schreiben nicht mehr | Quarz fehlt oder schwingt nicht | Quarz/Kondensatoren prüfen. ⚠️ Beim Flipper Zero gibt die App laut Quelltext an **Pin 4 (A4)** ein 4‑MHz-Taktsignal aus. Dieses an ATtiny-Pin 5 (XTAL1) anlegen, dann sollte der Chip wieder antworten und man kann die Fuses korrigieren. |
| Motor reagiert nicht, Chip läuft | Fuses nicht gesetzt (Chip läuft mit 1 MHz) | `make fuses-read` – Low Fuse muss `0xfd` sein |
