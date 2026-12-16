#pragma once
#include "Arduino.h"
#include <functional>
#include <map>
#include <string>
#define HTTP_GET 1
#define HTTP_POST 2
class WebServer { public:
  std::map<std::string, std::function<void()>> routes; std::function<void()> notFound;
  std::map<std::string, std::string> args; int code = 0; std::string body; std::string location;
  static WebServer* last;
  explicit WebServer(int) { last = this; }
  void on(const char* u, int, std::function<void()> f) { routes[u] = f; }
  void onNotFound(std::function<void()> f) { notFound = f; }
  void begin() {}
  void stop() {}
  void handleClient() {}
  bool hasArg(const char* k) { return args.count(k) > 0; }
  String arg(const char* k) { auto it = args.find(k); return it == args.end() ? String("") : String(it->second); }
  void sendHeader(const char* k, const String& v, bool) { if (!strcmp(k, "Location")) location = v.s; }
  void sendHeader(const char* k, const char* v, bool) { if (!strcmp(k, "Location")) location = v; }
  void send(int c, const char*, const String& b) { code = c; body = b.s; }
  void send(int c, const char*, const char* b) { code = c; body = b; }
  void call(const char* u) { routes[u](); } };
