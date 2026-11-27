#pragma once
class WiFiClientSecure { public: const char* ca = nullptr; void setCACert(const char* c) { ca = c; } };
