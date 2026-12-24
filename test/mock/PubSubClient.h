#pragma once
#include <functional>
#include <string>
#include <vector>
#include "WiFiClientSecure.h"
class PubSubClient { public:
  std::function<void(char*, uint8_t*, unsigned int)> cb;
  bool accept = true, isConn = false; int st = -1; int connects = 0;
  std::vector<std::pair<std::string,std::string>> pubs; std::vector<unsigned long> pubTimes; std::vector<std::string> subs;
  PubSubClient(::WiFiClientSecure&) {}
  void setCallback(void (*f)(char*, uint8_t*, unsigned int)) { cb = f; }
  void setServer(const char*, uint16_t) {}
  bool setBufferSize(uint16_t) { return true; }
  void setKeepAlive(uint16_t) {}
  void setSocketTimeout(uint16_t) {}
  bool connect(const char*, const char*, const char*) { connects++; isConn = accept; st = accept ? 0 : 4; return isConn; }
  bool connected() { return isConn; }
  bool loop() { return isConn; }
  int state() { return st; }
  bool publish(const char* t, const char* p) { if (!isConn) return false; pubs.push_back({t, p}); pubTimes.push_back(millis()); return true; }
  bool subscribe(const char* t, uint8_t) { subs.push_back(t); return true; }
  void inject(const char* topic, const char* payload) { std::string t = topic; cb(&t[0], (uint8_t*)payload, (unsigned)strlen(payload)); } };
