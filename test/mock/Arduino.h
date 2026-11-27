#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string>
#define HIGH 1
#define LOW 0
#define OUTPUT 1
extern unsigned long g_millis;
inline unsigned long millis() { return g_millis; }
extern int g_pin[64];
extern int g_pinMode[64];
inline void pinMode(uint8_t p, uint8_t m) { g_pinMode[p] = m; }
inline void digitalWrite(uint8_t p, uint8_t v) { g_pin[p] = v; }
inline char* dtostrf(double v, signed char width, unsigned char prec, char* buf) { sprintf(buf, "%*.*f", width, prec, v); return buf; }
class Print { public:
  virtual ~Print() {}
  virtual void print(const char* s) = 0;
  virtual void println(const char* s) = 0; };
class MockSerial : public Print { public:
  std::string all; int lines = 0; void begin(unsigned long) {}
  void print(const char* s) override { all += s; }
  void println(const char* s) override { all += s; all += "\n"; lines++; } };
extern MockSerial Serial;
struct IPAddress { uint8_t b[4] = {192,168,1,50}; uint8_t operator[](int i) const { return b[i]; } };
inline void configTime(long, int, const char*, const char* = nullptr) {}
