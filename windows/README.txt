Flashing the ATtiny2313 on Windows 11 with an Arduino Uno
=========================================================

(Deutsche Fassung: LIESMICH.txt)

Nothing needs to be installed (no Arduino IDE). Copy the whole folder,
e.g. to C:\DiSEqC.

The folder must contain:

  avrdude.exe / avrdude.conf   programming software, from the Windows x64 package at
                               https://github.com/avrdudes/avrdude/releases
  ArduinoISP.hex               program for the Arduino Uno (turns it into a programmer)
  diseqc-attiny2313.hex        firmware for the ATtiny2313
  diseqc-attiny4313.hex        firmware for the ATtiny4313
                               (all .hex files are included in the package
                               diseqc-windows-*.zip from the project's GitHub releases)
  1_ ... 4_ ... .bat           the four steps, start them with a double click

Each script lists the available COM ports and asks for the port of the
Arduino (e.g. COM3). The port is remembered, afterwards Enter is enough.
Windows 11 detects the Uno without a driver; it appears in Device Manager
under "Ports (COM & LPT)".

If Windows shows "Windows protected your PC" on the first start:
"More info" -> "Run anyway".


Steps
-----

1_Uno_load_ArduinoISP.bat   (once)
    Loads ArduinoISP onto the Uno. The 10 uF electrolytic capacitor between
    RESET and GND must NOT be plugged in yet.
    Afterwards: plug in the capacitor (+ to RESET, - to GND).

2_ATtiny_check.bat
    Tests the connection to the ATtiny. Expected:
        device signature = 0x1e910a   (ATtiny2313)
    Low fuse 0x64 = factory setting, 0xfd = already set.

3_ATtiny_set_fuses.bat   (once per chip)
    Switches the chip to the 4 MHz crystal.
    Install the crystal and both 22 pF capacitors FIRST!

4_ATtiny_flash.bat
    Writes the firmware (diseqc-attiny2313.hex) into the ATtiny and verifies it.

For more chips: repeat only steps 2, 3 and 4.


Common errors
-------------

"can't open device" / "cannot open port"
    Wrong COM port, or another program (Arduino IDE, Serial Monitor) has
    the port open.

Step 1: "not in sync" / "programmer is not responding"
    10 uF capacitor still plugged in -> remove it and try again.

Steps 2-4: "not in sync" / "programmer is not responding"
    10 uF capacitor missing or reversed, or step 1 not done.

"device signature = 0x000000" or "0xffffff"
    Check the wiring (D10->pin 1, D11->pin 17, D12->pin 18, D13->pin 19,
    5V->pin 20, GND->pin 10). After step 3 also check the crystal and
    capacitors.

ATtiny4313 instead of 2313: in _settings.bat change "set MCU=t2313" to
"set MCU=t4313" (the signature is then 0x1e920d). Step 4 then automatically
uses diseqc-attiny4313.hex.


Buttons on the finished device
------------------------------

East, West, Stop, Reference (go to position 0) as usual.
Hold Stop for 3 seconds: additionally disables the limits stored in the
motor (command "Limits Off"). Needed if the motor does not move beyond a
certain point in one direction.


Licenses
--------

ArduinoISP.hex is third-party software (ArduinoISP sketch by Randall Bohn,
BSD license; Arduino AVR core, LGPL 2.1) and is not covered by the MIT
License of this project. Details and source code links: NOTICE.txt, license
texts in the licenses folder.
