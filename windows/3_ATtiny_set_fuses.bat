@echo off
cd /d "%~dp0"
echo ============================================================
echo  Step 3: Set the fuses (once per chip)
echo ============================================================
echo  The 4 MHz crystal and both 22 pF capacitors MUST be in place!
echo  After this step the chip only runs with the crystal.
echo.
set CONFIRM=
set /p CONFIRM=Crystal is installed? Type y and press Enter: 
if /i not "%CONFIRM%"=="y" goto end
call _settings.bat || goto end
avrdude -c arduino_as_isp -p %MCU% -P %PORT% -b 19200 -U lfuse:w:%LFUSE%:m
if errorlevel 1 (
    echo.
    echo *** ERROR while writing the fuses.
) else (
    echo.
    echo *** OK. Low fuse is now %LFUSE%.
)
:end
echo.
pause
