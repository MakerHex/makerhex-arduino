#pragma once
#include "Arduino.h"
#define WL_CONNECTED 3
#define WIFI_STA 1
class WiFiClass { public:
  bool up = true; int begins = 0;
  int status() { return up ? WL_CONNECTED : 6; }
  void begin(const char*, const char*) { begins++; }
  void disconnect() {}
  void mode(int) {}
  void persistent(bool) {}
  IPAddress localIP() { return IPAddress(); }
  uint8_t* macAddress(uint8_t* m) { uint8_t v[6] = {0x24,0x6F,0x28,0xAA,0xBB,0xCC}; memcpy(m, v, 6); return m; } };
extern WiFiClass WiFi;
