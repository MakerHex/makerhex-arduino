#pragma once
#include <map>
#include <string.h>
#include <string>
extern std::map<std::string, std::string> g_prefs;
class Preferences { public:
  bool ro = false; bool exists = false;
  bool begin(const char*, bool readOnly) { ro = readOnly; if (readOnly && g_prefs.empty()) return false; return true; }
  void end() {}
  size_t getString(const char* k, char* out, size_t max) { auto it = g_prefs.find(k); if (it == g_prefs.end()) return 0; size_t n = it->second.size(); if (n >= max) return 0; memcpy(out, it->second.c_str(), n + 1); return n; }
  size_t putString(const char* k, const char* v) { if (ro) return 0; g_prefs[k] = v; return strlen(v); }
  bool clear() { g_prefs.clear(); return true; } };
