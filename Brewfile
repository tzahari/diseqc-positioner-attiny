# Install with: brew bundle

tap "osx-cross/avr"

# Firmware build and flashing
brew "osx-cross/avr/avr-gcc@9"
brew "avrdude"

# Emulator test (make test)
brew "osx-cross/avr/simavr"
brew "libelf"

# Only for building ArduinoISP.hex (make windows / make release),
# afterwards once: arduino-cli core install arduino:avr@1.8.8
brew "arduino-cli"
