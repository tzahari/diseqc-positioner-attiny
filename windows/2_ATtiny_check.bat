@echo off
cd /d "%~dp0"
echo ============================================================
echo  Step 2: Check the connection to the ATtiny
echo ============================================================
echo  Expected: "device signature = 0x1e910a" (ATtiny2313)
echo            Low fuse 0x64 = factory default, 0xfd = already set
echo.
call _settings.bat || goto end
avrdude -c arduino_as_isp -p %MCU% -P %PORT% -b 19200 -U lfuse:r:-:h -U hfuse:r:-:h -U efuse:r:-:h
if errorlevel 1 (
    echo.
    echo *** ERROR: No connection. Check wiring and the 10 uF capacitor.
)
:end
echo.
pause
