#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string>
#include <deque>
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
extern unsigned long g_millis;
inline unsigned long millis() { return g_millis; }
inline void delay(unsigned long ms) { g_millis += ms; }
extern int g_pin[64];
extern int g_pinMode[64];
extern int g_pinIn[64];
inline void pinMode(uint8_t p, uint8_t m) { g_pinMode[p] = m; }
inline void digitalWrite(uint8_t p, uint8_t v) { g_pin[p] = v; }
inline int digitalRead(uint8_t p) { return g_pinIn[p]; }
inline char* dtostrf(double v, signed char width, unsigned char prec, char* buf) { sprintf(buf, "%*.*f", width, prec, v); return buf; }
class Print { public:
  virtual ~Print() {}
  virtual void print(const char* s) = 0;
  virtual void println(const char* s) = 0; };
class Stream : public Print { public:
  virtual int available() = 0;
  virtual int read() = 0; };
class MockSerial : public Stream { public:
  std::string all; int lines = 0; std::deque<char> in;
  void begin(unsigned long) {}
  void feed(const std::string& s) { for (char c : s) in.push_back(c); }
  int available() override { return (int)in.size(); }
  int read() override { if (in.empty()) return -1; char c = in.front(); in.pop_front(); return (unsigned char)c; }
  void print(const char* s) override { all += s; }
  void println(const char* s) override { all += s; all += "\n"; lines++; } };
extern MockSerial Serial;
struct IPAddress { uint8_t b[4] = {192,168,1,50}; IPAddress() {} IPAddress(uint8_t a, uint8_t c, uint8_t d, uint8_t e) { b[0]=a;b[1]=c;b[2]=d;b[3]=e; } uint8_t operator[](int i) const { return b[i]; } };
inline void configTime(long, int, const char*, const char* = nullptr) {}
class String { public:
  std::string s;
  String() {} String(const char* c) : s(c ? c : "") {} String(const std::string& x) : s(x) {}
  size_t length() const { return s.size(); }
  const char* c_str() const { return s.c_str(); }
  String& operator+=(const char* c) { s += c; return *this; }
  String& operator+=(char c) { s += c; return *this; }
  String& operator+=(const String& o) { s += o.s; return *this; }
  bool operator==(const char* c) const { return s == c; }
  friend String operator+(const String& a, const char* b) { return String(a.s + b); } };
struct MockESP { int restarts = 0; void restart() { restarts++; } uint32_t getFreeHeap() { return 100000; } };
extern MockESP ESP;
#define LED_BUILTIN 2
#define A0 17
inline int analogRead(uint8_t) { return 2000; }
inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
