/*
 * Wrapper to compile ArduinoISP.ino with plain avr-g++ (see build.sh).
 * Provides the function prototypes the Arduino IDE would generate.
 */
#include <Arduino.h>
void avrisp();
uint8_t write_flash_pages(int length);
uint8_t write_eeprom_chunk(unsigned int start, unsigned int length);
#include "ArduinoISP.ino"
