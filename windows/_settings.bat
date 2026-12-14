@echo off
rem Shared settings for all scripts. Called by the numbered .bat files.

rem Target chip: t2313 = ATtiny2313, t4313 = ATtiny4313
set MCU=t2313

rem Firmware file for the selected chip
if "%MCU%"=="t4313" (set HEX=diseqc-attiny4313.hex) else (set HEX=diseqc-attiny2313.hex)

rem Low fuse: external 3-8 MHz crystal, no clock divider
set LFUSE=0xFD

rem COM port of the Arduino Uno (remembered in port.txt)
set PORT=
set NEWPORT=
if exist port.txt set /p PORT=<port.txt
echo.
echo Available COM ports:
powershell -NoProfile -Command "Get-CimInstance Win32_SerialPort | ForEach-Object { '  ' + $_.DeviceID + '  ' + $_.Description }; Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match '\(COM[0-9]+\)' -and $_.Name -notmatch 'Bluetooth' } | ForEach-Object { '  ' + $_.Name }"
echo.
if defined PORT (
    set /p NEWPORT=COM port of the Arduino [Enter = %PORT%]: 
) else (
    set /p NEWPORT=COM port of the Arduino, e.g. COM3: 
)
if defined NEWPORT set PORT=%NEWPORT%
set NEWPORT=
if not defined PORT (
    echo No COM port given.
    exit /b 1
)
(echo %PORT%)>port.txt
exit /b 0
