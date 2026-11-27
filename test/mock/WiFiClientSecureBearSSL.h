#pragma once
#include <time.h>
#include "WiFiClientSecure.h"
namespace BearSSL {
class X509List { public: explicit X509List(const char*) {} };
class WiFiClientSecure : public ::WiFiClientSecure { public:
  void setTrustAnchors(const X509List*) {}
  void setX509Time(time_t) {} };
}
