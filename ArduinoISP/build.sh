#!/bin/bash
# Build ArduinoISP.hex for the Arduino Uno (macOS and Linux).
#
# The Arduino AVR core is compiled by hand instead of with "arduino-cli compile",
# because the toolchain bundled with arduino-cli is x86_64 only and does not run
# on Apple Silicon without Rosetta. If the bundled toolchain runs (Linux x86_64,
# Intel Mac, Rosetta), it is used; otherwise avr-gcc from the PATH (Homebrew).
#
# Requires: arduino-cli core install arduino:avr@1.8.8
set -e
cd "$(dirname "$0")"

# The ArduinoISP sketch (BSD license) is not part of this repository.
# It is downloaded from the official Arduino examples at a fixed commit.
ISP_COMMIT=58cf44a15a18560087ac18fc23238e437867dac9
ISP_URL=https://raw.githubusercontent.com/arduino/arduino-examples/$ISP_COMMIT/examples/11.ArduinoISP/ArduinoISP/ArduinoISP.ino
if [ ! -f ArduinoISP.ino ]; then
    curl -fsSL -o ArduinoISP.ino "$ISP_URL"
fi

# Fixed core version, so that the binary matches the source named in NOTICE.txt
CORE_VERSION=${CORE_VERSION:-1.8.8}

if [ -z "$ARDUINO_DATA" ]; then
    ARDUINO_DATA=$(arduino-cli config get directories.data 2>/dev/null || true)
fi
if [ -z "$ARDUINO_DATA" ]; then
    case "$(uname -s)" in
        Darwin) ARDUINO_DATA=~/Library/Arduino15 ;;
        *)      ARDUINO_DATA=~/.arduino15 ;;
    esac
fi

H=$ARDUINO_DATA/packages/arduino/hardware/avr/$CORE_VERSION
if [ ! -d "$H/cores/arduino" ]; then
    echo "Arduino AVR core $CORE_VERSION not found in $ARDUINO_DATA." >&2
    echo "Install it with: arduino-cli core install arduino:avr@$CORE_VERSION" >&2
    exit 1
fi

# Prefer the toolchain bundled with the Arduino core, if it runs on this machine
for d in "$ARDUINO_DATA"/packages/arduino/tools/avr-gcc/*/bin; do
    if [ -x "$d/avr-gcc" ] && "$d/avr-gcc" --version >/dev/null 2>&1; then
        PATH="$d:$PATH"
    fi
done
echo "Using $(command -v avr-gcc): $(avr-gcc --version | head -1)"
echo "Using Arduino AVR core $CORE_VERSION"

B=build

rm -rf $B
mkdir -p $B

FLAGS="-mmcu=atmega328p -DF_CPU=16000000L -DARDUINO=10819 -DARDUINO_AVR_UNO -DARDUINO_ARCH_AVR
       -Os -ffunction-sections -fdata-sections -flto
       -I$H/cores/arduino -I$H/variants/standard -I$H/libraries/SPI/src"
CXXFLAGS="-std=gnu++11 -fno-exceptions -fno-threadsafe-statics -fpermissive"

for f in "$H"/cores/arduino/*.c; do
    avr-gcc $FLAGS -c "$f" -o $B/$(basename "$f").o
done
for f in "$H"/cores/arduino/*.cpp "$H"/libraries/SPI/src/SPI.cpp; do
    avr-g++ $FLAGS $CXXFLAGS -w -c "$f" -o $B/$(basename "$f").o
done
for f in "$H"/cores/arduino/*.S; do
    avr-gcc $FLAGS -x assembler-with-cpp -c "$f" -o $B/$(basename "$f").o
done
avr-g++ $FLAGS $CXXFLAGS -c sketch.cpp -o $B/sketch.o

avr-gcc -mmcu=atmega328p -Os -flto -fuse-linker-plugin -Wl,--gc-sections \
        -o $B/ArduinoISP.elf $B/*.o -lm
avr-objcopy -O ihex -R .eeprom $B/ArduinoISP.elf ArduinoISP.hex
avr-size $B/ArduinoISP.elf
rm -rf $B
