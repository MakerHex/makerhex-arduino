#pragma once
#include <stdint.h>
struct MockEEPROM { uint8_t d[4096] = {0}; void begin(int) {} uint8_t read(int a) { return d[a]; } void write(int a, uint8_t v) { d[a] = v; } bool commit() { return true; } void end() {} };
extern MockEEPROM EEPROM;
