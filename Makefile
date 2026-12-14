# DiSEqC positioner control - build with avr-gcc (macOS and Linux)
#
#   make                       build diseqc.hex for ATtiny2313
#   make MCU=attiny4313        build for ATtiny4313
#   make test                  run the emulator test (needs simavr)
#   make windows               build all .hex files into windows/
#   make release               build and test everything, package into dist/
#
# Programming (default programmer: Arduino Uno with the ArduinoISP sketch):
#   make check      PORT=/dev/cu.usbmodemXXXX   read the chip signature
#   make fuses-read PORT=...                    show the current fuses
#   make fuses      PORT=...                    set fuses: external 3-8 MHz crystal, no clock divider
#   make flash      PORT=...                    program diseqc.hex
#
# Other programmers:
#   Flipper Zero "AVR Flasher" (ISP Programmer mode): PROGRAMMER=stk500v1 BAUD=115200
#   USBasp:                                          PROGRAMMER=usbasp (no PORT needed)

MCU        ?= attiny2313
F_CPU      ?= 4000000UL

PROGRAMMER ?= arduino_as_isp
PORT       ?=
BAUD       ?= 19200
LFUSE      ?= 0xFD

TARGET = diseqc
MCUS   = attiny2313 attiny4313
DIST   = dist
VERSION ?= $(shell git describe --tags --always --dirty 2>/dev/null || echo dev)

CC      = avr-gcc
OBJCOPY = avr-objcopy
SIZE    = avr-size

CFLAGS  = -mmcu=$(MCU) -DF_CPU=$(F_CPU) \
          -Os -std=gnu99 -Wall -Wextra -ffunction-sections -fdata-sections
LDFLAGS = -mmcu=$(MCU) -Wl,--gc-sections

AVRDUDE_MCU = $(subst attiny,t,$(MCU))
AVRDUDE = avrdude -c $(PROGRAMMER) -p $(AVRDUDE_MCU) $(if $(PORT),-P $(PORT) -b $(BAUD))

all: $(TARGET).hex size

$(TARGET).elf: $(TARGET).c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

size: $(TARGET).elf
	$(SIZE) $<

check:
	$(AVRDUDE)

fuses-read:
	$(AVRDUDE) -U lfuse:r:-:h -U hfuse:r:-:h -U efuse:r:-:h

fuses:
	$(AVRDUDE) -U lfuse:w:$(LFUSE):m

flash: $(TARGET).hex
	$(AVRDUDE) -U flash:w:$(TARGET).hex:i

# simavr from Homebrew on macOS, from the distribution (/usr) on Linux
SIMAVR_PREFIX ?= $(shell brew --prefix 2>/dev/null || echo /usr)

test/test_diseqc: test/test_diseqc.c
	cc -O2 -Wall -Wextra -I$(SIMAVR_PREFIX)/include/simavr -o $@ $< \
	   -L$(SIMAVR_PREFIX)/lib -lsimavr -lelf

test: $(TARGET).elf test/test_diseqc
	./test/test_diseqc $(TARGET).elf $(MCU)

# Builds and tests the firmware for every MCU: dist/diseqc-<mcu>.hex
firmware-all:
	mkdir -p $(DIST)
	@for m in $(MCUS); do \
	    rm -f $(TARGET).elf $(TARGET).hex; \
	    $(MAKE) --no-print-directory MCU=$$m all test || exit 1; \
	    cp $(TARGET).hex $(DIST)/$(TARGET)-$$m.hex; \
	done
	rm -f $(TARGET).elf $(TARGET).hex

arduinoisp:
	ArduinoISP/build.sh

windows: firmware-all arduinoisp
	cp $(DIST)/$(TARGET)-*.hex ArduinoISP/ArduinoISP.hex windows/

# Release assets: firmware .hex files, ArduinoISP.hex and the Windows package
release: firmware-all arduinoisp
	cp ArduinoISP/ArduinoISP.hex NOTICE.txt $(DIST)/
	rm -rf $(DIST)/pkg
	mkdir -p $(DIST)/pkg/diseqc-windows/licenses
	cp windows/*.bat windows/README.txt windows/LIESMICH.txt NOTICE.txt LICENSE \
	   $(DIST)/$(TARGET)-*.hex $(DIST)/ArduinoISP.hex $(DIST)/pkg/diseqc-windows/
	cp licenses/* $(DIST)/pkg/diseqc-windows/licenses/
	rm -f $(DIST)/diseqc-windows-*.zip
	cd $(DIST)/pkg && zip -qr ../diseqc-windows-$(VERSION).zip diseqc-windows
	rm -rf $(DIST)/pkg
	ls -l $(DIST)

clean:
	rm -f $(TARGET).elf $(TARGET).hex test/test_diseqc
	rm -rf $(DIST)

.PHONY: all size check fuses-read fuses flash test firmware-all arduinoisp windows release clean
