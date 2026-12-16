#pragma once
#include "Arduino.h"
#include <vector>
#define WL_CONNECTED 3
#define WIFI_STA 1
#define WIFI_AP 2
class WiFiClass { public:
  bool up = true; int begins = 0; int mode_ = 0; int st = 6; std::string apName, apPass; std::string lastSsid, lastPass;
  std::vector<std::string> scan = {"EvAgi", "Komsu<b>", "EvAgi"};
  int status() { return up ? WL_CONNECTED : st; }
  void begin(const char* s, const char* p) { begins++; lastSsid = s; lastPass = p; }
  void disconnect() {}
  void mode(int m) { mode_ = m; }
  void persistent(bool) {}
  int RSSI() { return -61; }
  int scanNetworks() { return (int)scan.size(); }
  String SSID(int i) { return String(scan[i]); }
  void scanDelete() {}
  bool softAP(const char* n, const char* p) { apName = n; apPass = p; return true; }
  bool softAPdisconnect(bool) { apName.clear(); return true; }
  IPAddress softAPIP() { return IPAddress(192,168,4,1); }
  IPAddress localIP() { return IPAddress(); }
  uint8_t* macAddress(uint8_t* m) { uint8_t v[6] = {0x24,0x6F,0x28,0xAA,0xBB,0xCC}; memcpy(m, v, 6); return m; } };
extern WiFiClass WiFi;
