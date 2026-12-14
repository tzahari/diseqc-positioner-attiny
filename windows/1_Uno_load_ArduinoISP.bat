@echo off
cd /d "%~dp0"
echo ============================================================
echo  Step 1: Load the ArduinoISP program onto the Arduino Uno
echo ============================================================
echo  - Arduino Uno connected via USB
echo  - The 10 uF capacitor between RESET and GND must NOT be plugged in yet
echo.
call _settings.bat || goto end
avrdude -c arduino -p m328p -P %PORT% -b 115200 -D -U flash:w:ArduinoISP.hex:i
if errorlevel 1 (
    echo.
    echo Failed with 115200 baud, retrying with 57600 baud ^(older bootloader^) ...
    avrdude -c arduino -p m328p -P %PORT% -b 57600 -D -U flash:w:ArduinoISP.hex:i
)
if errorlevel 1 (
    echo.
    echo *** ERROR: Check COM port, USB cable and that the 10 uF capacitor is removed.
) else (
    echo.
    echo *** OK. Now plug the 10 uF capacitor in: + to RESET, - to GND.
)
:end
echo.
pause
