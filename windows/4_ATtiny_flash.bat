@echo off
cd /d "%~dp0"
echo ============================================================
echo  Step 4: Program the firmware into the ATtiny
echo ============================================================
echo.
call _settings.bat || goto end
if not exist %HEX% (
    echo *** ERROR: %HEX% not found in this folder.
    goto end
)
echo Firmware: %HEX%
avrdude -c arduino_as_isp -p %MCU% -P %PORT% -b 19200 -U flash:w:%HEX%:i
if errorlevel 1 (
    echo.
    echo *** ERROR while programming.
) else (
    echo.
    echo *** OK. The ATtiny is programmed and verified.
)
:end
echo.
pause
