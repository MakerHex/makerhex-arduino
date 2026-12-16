#pragma once
#include <string>
class WiFiClientSecure { public:
  const char* ca = nullptr; bool canConnect = true; bool open = false; int connects = 0;
  std::string host; std::string sent; std::string response; size_t pos = 0;
  void setCACert(const char* c) { ca = c; }
  int connect(const char* h, uint16_t) { connects++; host = h; sent.clear(); pos = 0; open = canConnect; return open; }
  size_t write(const uint8_t* b, size_t n) { sent.append((const char*)b, n); return n; }
  int available() { return open ? (int)(response.size() - pos) : 0; }
  int read() { if (pos >= response.size()) return -1; return (unsigned char)response[pos++]; }
  bool connected() { return open && pos < response.size(); }
  void stop() { open = false; } };
