// MakerHex Arduino kütüphanesi · kurulum: bilgileri saklama, tarayıcıdan kurulum,
// eşleştirme kodu, kurulum WiFi ağı ve sıfırlama tuşu · MIT lisansı
#include "MakerHex.h"
#include "MakerHexUtil.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(ESP32)
  #include <Preferences.h>
#else
  #include <EEPROM.h>
#endif

#ifndef MAKERHEX_NO_PORTAL
  #include <DNSServer.h>
  #if defined(ESP8266)
    #include <ESP8266WebServer.h>
    typedef ESP8266WebServer MhWebServer;
  #else
    #include <WebServer.h>
    typedef WebServer MhWebServer;
  #endif
#endif

static const char* MH_AP_PASSWORD = "makerhex";            // Kurulum ağının şifresi (föylerde yazılı)
static const unsigned long MH_RESET_HOLD_MS = 5000;        // Sıfırlama için basılı tutma süresi
static const unsigned long MH_CLAIM_RETRY_MS = 15000;
static const unsigned long MH_CLAIM_BUSY_MS = 60000;
static const unsigned long MH_HTTP_TIMEOUT_MS = 10000;
static const char* MH_CODE_ALPHABET = "23456789ABCDEFGHJKMNPQRSTVWXYZ";

#if !defined(ESP32)
static const int MH_EEPROM_SIZE = 1100;
static const uint8_t MH_MAGIC[4] = {'M', 'H', 'X', '1'};
#endif

// ---------------------------------------------------------------- bilgileri saklama

size_t MakerHex::configToJson(char* out, size_t size) const {
  char a[200], b[200], c[200], d[200], e[200], f[200], g[200], h[100], i2[100];
  mhJsonEscape(a, sizeof(a), _cfg.ssid);
  mhJsonEscape(b, sizeof(b), _cfg.wifiPass);
  mhJsonEscape(c, sizeof(c), _cfg.name);
  mhJsonEscape(d, sizeof(d), _cfg.user);
  mhJsonEscape(e, sizeof(e), _cfg.mqttPass);
  mhJsonEscape(f, sizeof(f), _cfg.prefix);
  mhJsonEscape(g, sizeof(g), _cfg.clientId);
  mhJsonEscape(h, sizeof(h), _cfg.host);
  mhJsonEscape(i2, sizeof(i2), _cfg.code);
  int w = snprintf(out, size,
                   "{\"s\":\"%s\",\"p\":\"%s\",\"c\":\"%s\",\"n\":\"%s\",\"h\":\"%s\",\"o\":%u,"
                   "\"u\":\"%s\",\"w\":\"%s\",\"x\":\"%s\",\"ci\":\"%s\",\"i\":%u}",
                   a, b, i2, c, h, (unsigned)_cfg.port, d, e, f, g, (unsigned)_cfg.interval);
  if (w < 0 || (size_t)w >= size) return 0;
  return (size_t)w;
}

bool MakerHex::configFromJson(const char* json) {
  MakerHexConfig c;
  memset(&c, 0, sizeof(c));
  if (!mhJsonGet(json, "s", c.ssid, sizeof(c.ssid))) return false;
  mhJsonGet(json, "p", c.wifiPass, sizeof(c.wifiPass));
  mhJsonGet(json, "c", c.code, sizeof(c.code));
  mhJsonGet(json, "n", c.name, sizeof(c.name));
  mhJsonGet(json, "h", c.host, sizeof(c.host));
  mhJsonGet(json, "u", c.user, sizeof(c.user));
  mhJsonGet(json, "w", c.mqttPass, sizeof(c.mqttPass));
  mhJsonGet(json, "x", c.prefix, sizeof(c.prefix));
  mhJsonGet(json, "ci", c.clientId, sizeof(c.clientId));
  long v = 0;
  if (mhJsonGetLong(json, "o", v) && v > 0 && v < 65536) c.port = (uint16_t)v;
  if (mhJsonGetLong(json, "i", v) && v > 0 && v < 65536) c.interval = (uint16_t)v;
  _cfg = c;
  return true;
}

bool MakerHex::loadConfig() {
  _json[0] = '\0';
#if defined(ESP32)
  Preferences prefs;
  if (!prefs.begin("makerhex", true)) return false;
  size_t n = prefs.getString("cfg", _json, sizeof(_json));
  prefs.end();
  if (n == 0) return false;
#else
  EEPROM.begin(MH_EEPROM_SIZE);
  bool ok = true;
  for (int i = 0; i < 4; i++) if (EEPROM.read(i) != MH_MAGIC[i]) ok = false;
  size_t len = ok ? ((size_t)EEPROM.read(4) | ((size_t)EEPROM.read(5) << 8)) : 0;
  if (ok && (len == 0 || len >= sizeof(_json) || 7 + len > (size_t)MH_EEPROM_SIZE)) ok = false;
  uint8_t sum = 0;
  if (ok) {
    for (size_t i = 0; i < len; i++) { _json[i] = (char)EEPROM.read(6 + i); sum += (uint8_t)_json[i]; }
    _json[len] = '\0';
    if (EEPROM.read(6 + len) != sum) ok = false;
  }
  EEPROM.end();
  if (!ok) { _json[0] = '\0'; return false; }
#endif
  bool r = configFromJson(_json);
  memset(_json, 0, sizeof(_json));   // şifreler bellekte açıkta kalmasın
  return r;
}

bool MakerHex::saveConfig() {
  size_t len = configToJson(_json, sizeof(_json));
  if (len == 0) { log("HATA: Bilgiler kaydedilemedi (cok uzun)."); return false; }
  bool ok;
#if defined(ESP32)
  Preferences prefs;
  ok = prefs.begin("makerhex", false);
  if (ok) { ok = prefs.putString("cfg", _json) == len; prefs.end(); }
#else
  EEPROM.begin(MH_EEPROM_SIZE);
  uint8_t sum = 0;
  for (int i = 0; i < 4; i++) EEPROM.write(i, MH_MAGIC[i]);
  EEPROM.write(4, (uint8_t)(len & 0xFF));
  EEPROM.write(5, (uint8_t)(len >> 8));
  for (size_t i = 0; i < len; i++) { EEPROM.write(6 + i, (uint8_t)_json[i]); sum += (uint8_t)_json[i]; }
  EEPROM.write(6 + len, sum);
  ok = EEPROM.commit();
  EEPROM.end();
#endif
  memset(_json, 0, sizeof(_json));
  if (!ok) log("HATA: Bilgiler karta yazilamadi.");
  return ok;
}

void MakerHex::clearConfig() {
#if defined(ESP32)
  Preferences prefs;
  if (prefs.begin("makerhex", false)) { prefs.clear(); prefs.end(); }
#else
  EEPROM.begin(MH_EEPROM_SIZE);
  for (int i = 0; i < 7; i++) EEPROM.write(i, 0);
  EEPROM.commit();
  EEPROM.end();
#endif
  memset(&_cfg, 0, sizeof(_cfg));
}

void MakerHex::resetSettings() {
  log("Kayitli WiFi ve MakerHex bilgileri siliniyor...");
  clearConfig();
  restartSoon(300);
}

// ---------------------------------------------------------------- durum satırları (tarayıcı için)

void MakerHex::setState(const char* state) {
  if (strcmp(_state, state) == 0) return;
  _state = state;
  if (!_auto || !_setupPort) return;
  _setupPort->print("MHX STATE ");
  _setupPort->println(state);
}

void MakerHex::emitFail(const char* code) {
  if (!_auto || !_setupPort) return;
  _setupPort->print("MHX FAIL ");
  _setupPort->println(code);
}

void MakerHex::restartSoon(unsigned long ms) {
  unsigned long t = millis() + ms;
  _restartAt = t ? t : 1;
}

void MakerHex::doRestart() {
  log("Kart yeniden baslatiliyor...");
  applySafeState();
#if defined(ARDUINO_ARCH_RP2040)
  rp2040.reboot();
#else
  ESP.restart();
#endif
  _restartAt = 0;
}

void MakerHex::macString(char* out, size_t size) {
  uint8_t m[6];
  WiFi.macAddress(m);
  snprintf(out, size, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
}

// ---------------------------------------------------------------- kurulum bilgilerini doğrula ve uygula

// Kodu "MHX-ABCD-EFGH" biçimine getirir. Geçersizse false.
static bool normalizeCode(const char* in, char* out, size_t size) {
  char raw[16];
  size_t n = 0;
  for (const char* p = in; *p; p++) {
    char c = *p;
    if (c == '-' || c == ' ') continue;
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    if (n >= sizeof(raw) - 1) return false;
    raw[n++] = c;
  }
  raw[n] = '\0';
  if (n != 11 || strncmp(raw, "MHX", 3) != 0) return false;
  for (size_t i = 3; i < 11; i++) if (!strchr(MH_CODE_ALPHABET, raw[i])) return false;
  if (size < 14) return false;
  snprintf(out, size, "MHX-%.4s-%.4s", raw + 3, raw + 7);
  return true;
}

// Hata kodu döndürür (nullptr: başarılı). ssid boşsa yalnız kod/ad değişir.
static const char* validateSetup(const char* ssid, const char* pass, const char* code, char* normCode, size_t normSize) {
  if (!ssid || ssid[0] == '\0') return "WIFI_SSID";
  if (strlen(ssid) > 32) return "WIFI_SSID";
  size_t pl = pass ? strlen(pass) : 0;
  if (pl > 64 || (pl > 0 && pl < 8)) return "WIFI_PASS";
  normCode[0] = '\0';
  if (code && code[0] && !normalizeCode(code, normCode, normSize)) return "CODE_FORMAT";
  return nullptr;
}

bool MakerHex::applySetupJson(const char* json, const char** err) {
  char ssid[40], pass[72], code[24], name[48];
  ssid[0] = pass[0] = code[0] = name[0] = '\0';
  if (!mhJsonGet(json, "s", ssid, sizeof(ssid))) { *err = "WIFI_SSID"; return false; }
  mhJsonGet(json, "p", pass, sizeof(pass));
  mhJsonGet(json, "c", code, sizeof(code));
  mhJsonGet(json, "n", name, sizeof(name));
  char norm[16];
  const char* e = validateSetup(ssid, pass, code, norm, sizeof(norm));
  if (!e && norm[0] == '\0' && _cfg.user[0] == '\0') e = "CODE_REQUIRED";
  if (e) { *err = e; memset(pass, 0, sizeof(pass)); return false; }

  mhCopy(_cfg.ssid, sizeof(_cfg.ssid), ssid);
  mhCopy(_cfg.wifiPass, sizeof(_cfg.wifiPass), pass);
  memset(pass, 0, sizeof(pass));
  if (name[0]) mhCopyUtf8(_cfg.name, sizeof(_cfg.name), name);
  if (norm[0]) {
    // Yeni eşleştirme: eski MakerHex bilgilerini unut
    mhCopy(_cfg.code, sizeof(_cfg.code), norm);
    _cfg.user[0] = _cfg.mqttPass[0] = _cfg.prefix[0] = _cfg.clientId[0] = '\0';
    _cfg.interval = 0;
  }
  if (!saveConfig()) { *err = "STORAGE"; return false; }
  return true;
}

// ---------------------------------------------------------------- seri port komutları

void MakerHex::pollSetupPort() {
  if (!_setupPort) return;
  int guard = 0;
  while (_setupPort->available() > 0 && guard++ < 256) {
    int ch = _setupPort->read();
    if (ch < 0) break;
    if (ch == '\r') continue;
    if (ch == '\n') {
      _line[_lineLen] = '\0';
      if (_lineOverflow) {
        if (strncmp(_line, "MHX ", 4) == 0) _setupPort->println("MHX ERR TOO_LONG");
      } else if (_lineLen > 0) {
        handleSetupLine(_line);
      }
      memset(_line, 0, sizeof(_line));   // WiFi şifresi bellekte kalmasın
      _lineLen = 0;
      _lineOverflow = false;
      continue;
    }
    if (_lineLen < sizeof(_line) - 1) _line[_lineLen++] = (char)ch;
    else _lineOverflow = true;
  }
}

void MakerHex::handleSetupLine(char* line) {
  if (strncmp(line, "MHX ", 4) != 0) return;   // başka satırlar kullanıcının programına ait
  char* cmd = line + 4;
  Stream* out = _setupPort;

  if (strcmp(cmd, "PING") == 0) {
    char mac[20];
    macString(mac, sizeof(mac));
    char buf[160];
    snprintf(buf, sizeof(buf), "MHX PONG makerhex-arduino/%s %s %s %s %s", MAKERHEX_VERSION, boardName(),
             _example[0] ? _example : "-", mac, _state[0] ? _state : "-");
    out->println(buf);
    return;
  }
  if (strcmp(cmd, "RESET") == 0) {
    out->println("MHX OK");
    resetSettings();
    return;
  }
  if (strncmp(cmd, "CFG ", 4) == 0) {
    if (!_auto) { out->println("MHX ERR MANUAL_MODE"); return; }
    const char* err = nullptr;
    if (applySetupJson(cmd + 4, &err)) {
      out->println("MHX OK");
      log("Kurulum bilgileri alindi (WiFi: %s). Kart yeniden basliyor.", _cfg.ssid);
      restartSoon(500);
    } else {
      out->print("MHX ERR ");
      out->println(err);
    }
    return;
  }
  out->println("MHX ERR UNKNOWN");
}

// ---------------------------------------------------------------- sıfırlama tuşu

void MakerHex::checkResetButton(unsigned long now) {
  if (_resetPin == -1 || _restartAt) return;
  if (now - _lastResetCheck < 50) return;
  _lastResetCheck = now;
  bool pressed;
#if defined(ARDUINO_ARCH_RP2040)
  pressed = (_resetPin == -2) ? BOOTSEL : (digitalRead((uint8_t)_resetPin) == LOW);
#else
  if (_resetPin < 0) return;
  pressed = digitalRead((uint8_t)_resetPin) == LOW;
#endif
  if (!pressed) { _resetPressedAt = 0; return; }
  if (_resetPressedAt == 0) { _resetPressedAt = now ? now : 1; return; }
  if (now - _resetPressedAt >= MH_RESET_HOLD_MS) {
    _resetPressedAt = 0;
    log("Sifirlama tusu 5 sn basili tutuldu.");
    resetSettings();
  }
}

// ---------------------------------------------------------------- eşleştirme (sahiplenme)

// 1: eşleşti, 0: sonra tekrar dene, -1: kod kullanılamaz (kurulum gerekli)
int MakerHex::claimDevice() {
  setState("claim");
  size_t cl = strlen(_cfg.code);
  log("Eslestiriliyor (kod ...%s)...", cl >= 2 ? _cfg.code + cl - 2 : "");

  // İstek gövdesi
  char mac[20], esc1[100], esc2[100], esc3[60];
  macString(mac, sizeof(mac));
  mhJsonEscape(esc1, sizeof(esc1), _cfg.code);
  mhJsonEscape(esc2, sizeof(esc2), _cfg.name);
  mhJsonEscape(esc3, sizeof(esc3), _example);
  char body[400];
  int bl = snprintf(body, sizeof(body),
                    "{\"code\":\"%s\",\"mac\":\"%s\",\"board\":\"%s\",\"fw\":\"makerhex-arduino/%s\",\"example\":\"%s\",\"name\":\"%s\"}",
                    esc1, mac, boardName(), MAKERHEX_VERSION, esc3, esc2);
  if (bl < 0 || (size_t)bl >= sizeof(body)) bl = 0;

#if MAKERHEX_BEARSSL
  _tls.setX509Time(time(nullptr));
#endif
  if (!_tls.connect(MAKERHEX_PROVISION_HOST, 443)) {
    log("Eslestirme sunucusuna ulasilamadi (%s). 15 sn sonra tekrar.", MAKERHEX_PROVISION_HOST);
    _claimRetryMs = MH_CLAIM_RETRY_MS;
    emitFail("claim_net");
    return 0;
  }
  char head[256];
  int hl = snprintf(head, sizeof(head),
                    "POST /api/provision/claim HTTP/1.0\r\nHost: %s\r\nUser-Agent: makerhex-arduino/%s\r\n"
                    "Content-Type: application/json\r\nContent-Length: %d\r\nConnection: close\r\n\r\n",
                    MAKERHEX_PROVISION_HOST, MAKERHEX_VERSION, bl);
  _tls.write((const uint8_t*)head, (size_t)hl);
  _tls.write((const uint8_t*)body, (size_t)bl);

  // Yanıtı oku (HTTP/1.0: sunucu yanıttan sonra bağlantıyı kapatır)
  size_t n = 0;
  unsigned long start = millis();
  while (millis() - start < MH_HTTP_TIMEOUT_MS) {
    while (_tls.available() > 0) {
      int ch = _tls.read();
      if (ch < 0) break;
      if (n < sizeof(_json) - 1) _json[n++] = (char)ch;
    }
    if (!_tls.connected() && _tls.available() <= 0) break;
    delay(5);
  }
  _json[n] = '\0';
  _tls.stop();

  int status = 0;
  if (strncmp(_json, "HTTP/1.", 7) == 0) status = atoi(_json + 9);
  const char* resp = strstr(_json, "\r\n\r\n");
  resp = resp ? resp + 4 : "";

  if (status == 200) {
    MakerHexConfig c = _cfg;
    char port[8] = "", interval[8] = "", device[48] = "";
    bool ok = mhJsonGet(resp, "username", c.user, sizeof(c.user)) &&
              mhJsonGet(resp, "password", c.mqttPass, sizeof(c.mqttPass)) &&
              mhJsonGet(resp, "prefix", c.prefix, sizeof(c.prefix)) &&
              c.user[0] && c.mqttPass[0] && c.prefix[0] &&
              !strchr(c.prefix, '#') && !strchr(c.prefix, '+');
    if (ok) {
      if (!mhJsonGet(resp, "host", c.host, sizeof(c.host))) c.host[0] = '\0';
      for (const char* p = c.host; *p; p++) {
        char h = *p;
        if (!((h >= 'a' && h <= 'z') || (h >= 'A' && h <= 'Z') || (h >= '0' && h <= '9') || h == '.' || h == '-')) {
          c.host[0] = '\0';
          break;
        }
      }
      if (!mhJsonGet(resp, "clientId", c.clientId, sizeof(c.clientId))) c.clientId[0] = '\0';
      long v;
      c.port = (mhJsonGet(resp, "port", port, sizeof(port)) && (v = atol(port)) > 0 && v < 65536) ? (uint16_t)v : 8883;
      c.interval = (mhJsonGet(resp, "interval", interval, sizeof(interval)) && (v = atol(interval)) > 0 && v < 65536) ? (uint16_t)v : 0;
      mhJsonGet(resp, "device", device, sizeof(device));
      c.code[0] = '\0';
    }
    memset(_json, 0, sizeof(_json));
    if (!ok) {
      log("HATA: Eslestirme yaniti anlasilamadi. 15 sn sonra tekrar.");
      _claimRetryMs = MH_CLAIM_RETRY_MS;
      return 0;
    }
    _cfg = c;
    saveConfig();
    applyConfig();
    log("Eslestirildi%s%s. Kod kullanildi, bilgiler karta kaydedildi.", device[0] ? ": " : "", device);
    _lastMqttTry = 0;
    return 1;
  }

  memset(_json, 0, sizeof(_json));
  if (status == 404 || status == 409 || status == 400) {
    emitFail(status == 409 ? "claim_limit" : "claim_invalid");
    if (status == 409) log("Paketindeki cihaz siniri dolu. Panelden bir cihazi sil ya da paketini yukselt.");
    else log("Eslestirme kodu gecersiz ya da suresi dolmus. Panelden yeni kod al.");
    _cfg.code[0] = '\0';
    saveConfig();
    startPortal(0);
    return -1;
  }
  if (status == 423) {
    // Panelde aynı MAC'li cihaz hâlâ çevrimiçi görünüyor (güvenlik: çalışan cihazın kimliği alınamaz).
    // Gerçek yeniden eşleştirmede birkaç dakika içinde çevrimdışı sayılır; kod geçerli kalır, tekrar denenir.
    emitFail("claim_online");
    log("Bu kart panelde hala cevrimici gorunuyor. Birkac dakika icinde kendiliginden tekrar denenecek.");
    _claimRetryMs = 30000;
    return 0;
  }
  if (status == 429) {
    log("Cok fazla deneme. 1 dk sonra tekrar.");
    _claimRetryMs = MH_CLAIM_BUSY_MS;
    return 0;
  }
  log("Eslestirme sunucusu yanit vermedi (HTTP %d). 15 sn sonra tekrar.", status);
  emitFail("claim_net");
  _claimRetryMs = MH_CLAIM_RETRY_MS;
  return 0;
}

// ---------------------------------------------------------------- kurulum WiFi ağı ve sayfası

#ifdef MAKERHEX_NO_PORTAL

void MakerHex::startPortal(unsigned long timeoutMs) {
  (void)timeoutMs;
  if (_portalActive) return;
  _portalActive = true;
  _portalStartedAt = millis();
  _portalTimeoutMs = 0;
  setState("setup");
  log("Kurulum bekleniyor: makerhex.com'da 'Kartima yukle' sayfasini ac.");
}
void MakerHex::stopPortal() { _portalActive = false; }
void MakerHex::portalLoop(unsigned long now) { (void)now; }
void MakerHex::portalSendPage() {}
void MakerHex::portalSave() {}

#else

static String htmlEscape(const char* in) {
  String s;
  for (const char* p = in; *p; p++) {
    switch (*p) {
      case '&': s += "&amp;"; break;
      case '<': s += "&lt;"; break;
      case '>': s += "&gt;"; break;
      case '"': s += "&quot;"; break;
      case '\'': s += "&#39;"; break;
      default: s += *p;
    }
  }
  return s;
}

static const char MH_PAGE_HEAD[] =
  "<!doctype html><html lang=tr><head><meta charset=utf-8>"
  "<meta name=viewport content='width=device-width,initial-scale=1'><title>MakerHex kurulum</title>"
  "<style>body{font-family:system-ui,sans-serif;max-width:420px;margin:24px auto;padding:0 16px;color:#1b2430}"
  "h1{font-size:22px}label{display:block;margin:14px 0 4px;font-weight:600}"
  "input{width:100%;box-sizing:border-box;padding:10px;font-size:16px;border:1px solid #b8c2cc;border-radius:8px}"
  "button{margin-top:20px;width:100%;padding:12px;font-size:17px;border:0;border-radius:8px;background:#0b7a5a;color:#fff}"
  ".n{color:#56606b;font-size:14px}.e{background:#fde8e8;color:#9b1c1c;padding:10px;border-radius:8px}</style></head><body>";

void MakerHex::startPortal(unsigned long timeoutMs) {
  if (_portalActive) return;
  applySafeState();
  _linkUp = false;

  // Yakındaki WiFi ağlarını listele (açılır liste için)
  WiFi.disconnect();
  WiFi.mode(WIFI_STA);
  _networkCount = 0;
  int found = WiFi.scanNetworks();
  for (int i = 0; i < found && _networkCount < 8; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0 || s.length() > 32) continue;
    bool dup = false;
    for (uint8_t j = 0; j < _networkCount; j++) if (strcmp(_networks[j], s.c_str()) == 0) dup = true;
    if (!dup) mhCopy(_networks[_networkCount++], sizeof(_networks[0]), s.c_str());
  }
#if defined(ESP32) || defined(ESP8266)
  WiFi.scanDelete();
#endif

  uint8_t m[6];
  WiFi.macAddress(m);
  snprintf(_apName, sizeof(_apName), "MakerHex-%02X%02X", m[4], m[5]);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(_apName, MH_AP_PASSWORD);
  IPAddress ip = WiFi.softAPIP();

  DNSServer* dns = new DNSServer();
  dns->start(53, "*", ip);
  _dns = dns;
  MhWebServer* web = new MhWebServer(80);
  web->on("/", HTTP_GET, [this]() { portalSendPage(); });
  web->on("/kaydet", HTTP_POST, [this]() { portalSave(); });
  web->onNotFound([this, web]() {
    IPAddress a = WiFi.softAPIP();
    char url[40];
    snprintf(url, sizeof(url), "http://%u.%u.%u.%u/", a[0], a[1], a[2], a[3]);
    web->sendHeader("Location", url, true);
    web->send(302, "text/plain", "");
  });
  web->begin();
  _web = web;

  _portalActive = true;
  _portalStartedAt = millis();
  _portalTimeoutMs = timeoutMs;
  setState("setup");
  log("KURULUM: Telefonunla '%s' WiFi agina baglan (sifre: %s).", _apName, MH_AP_PASSWORD);
  log("Sayfa acilmazsa tarayicida http://%u.%u.%u.%u adresine git.", ip[0], ip[1], ip[2], ip[3]);
  log("Ya da bilgisayarda makerhex.com > 'Kartimi eslestir' sayfasini kullan.");
}

void MakerHex::stopPortal() {
  if (!_portalActive) return;
  MhWebServer* web = (MhWebServer*)_web;
  DNSServer* dns = (DNSServer*)_dns;
  if (web) { web->stop(); delete web; }
  if (dns) { dns->stop(); delete dns; }
  _web = _dns = nullptr;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  _portalActive = false;
}

void MakerHex::portalLoop(unsigned long now) {
  if (_dns) ((DNSServer*)_dns)->processNextRequest();
  if (_web) ((MhWebServer*)_web)->handleClient();
  if (_portalTimeoutMs && now - _portalStartedAt >= _portalTimeoutMs && !_restartAt) {
    log("Kurulum agi kapatiliyor, kayitli WiFi tekrar deneniyor.");
    stopPortal();
    _wifiStartedAt = now ? now : 1;
    startWifi();
  }
}

void MakerHex::portalSendPage() {
  MhWebServer* web = (MhWebServer*)_web;
  String err = web->hasArg("e") ? web->arg("e") : String("");
  String h = MH_PAGE_HEAD;
  h += "<h1>MakerHex kurulum</h1><p class=n>Kart: ";
  h += _apName;
  h += "</p>";
  if (err.length()) {
    h += "<p class=e>";
    if (err == "WIFI_SSID") h += "WiFi adını yaz.";
    else if (err == "WIFI_PASS") h += "WiFi şifresi en az 8 karakter olmalı (şifresiz ağda boş bırak).";
    else if (err == "CODE_FORMAT") h += "Eşleştirme kodu MHX-XXXX-XXXX biçiminde olmalı.";
    else if (err == "CODE_REQUIRED") h += "Eşleştirme kodunu yaz.";
    else h += "Bilgiler kaydedilemedi, tekrar dene.";
    h += "</p>";
  }
  h += "<form method=post action=/kaydet><label for=s>WiFi adı</label>"
       "<input id=s name=s list=ag maxlength=32 required autocomplete=off><datalist id=ag>";
  for (uint8_t i = 0; i < _networkCount; i++) {
    h += "<option value=\"";
    h += htmlEscape(_networks[i]);
    h += "\">";
  }
  h += "</datalist><label for=p>WiFi şifresi</label><input id=p name=p type=password maxlength=64>"
       "<label for=c>Eşleştirme kodu</label><input id=c name=c placeholder=MHX-XXXX-XXXX maxlength=16 autocapitalize=characters>"
       "<p class=n>Kodu panelde <b>Cihazlar → Yeni cihaz → Kolay ekle</b> ile al. Kod 60 dakika geçerlidir.</p>"
       "<label for=n>Cihaz adı (isteğe bağlı)</label><input id=n name=n maxlength=40 placeholder='Sera sensörü'>"
       "<button>Kaydet ve bağlan</button></form>"
       "<p class=n>WiFi şifren yalnız bu kartta saklanır; MakerHex'e gönderilmez.</p></body></html>";
  web->send(200, "text/html; charset=utf-8", h);
}

void MakerHex::portalSave() {
  MhWebServer* web = (MhWebServer*)_web;
  String s = web->arg("s"), p = web->arg("p"), c = web->arg("c"), n = web->arg("n");
  char norm[16];
  const char* e = validateSetup(s.c_str(), p.c_str(), c.c_str(), norm, sizeof(norm));
  if (!e && norm[0] == '\0' && _cfg.user[0] == '\0') e = "CODE_REQUIRED";
  if (e) {
    web->sendHeader("Location", String("/?e=") + e, true);
    web->send(303, "text/plain", "");
    return;
  }
  mhCopy(_cfg.ssid, sizeof(_cfg.ssid), s.c_str());
  mhCopy(_cfg.wifiPass, sizeof(_cfg.wifiPass), p.c_str());
  if (n.length()) mhCopyUtf8(_cfg.name, sizeof(_cfg.name), n.c_str());
  if (norm[0]) {
    mhCopy(_cfg.code, sizeof(_cfg.code), norm);
    _cfg.user[0] = _cfg.mqttPass[0] = _cfg.prefix[0] = _cfg.clientId[0] = '\0';
    _cfg.interval = 0;
  }
  if (!saveConfig()) {
    web->sendHeader("Location", "/?e=STORAGE", true);
    web->send(303, "text/plain", "");
    return;
  }
  String h = MH_PAGE_HEAD;
  h += "<h1>Kaydedildi</h1><p>Kart yeniden başlıyor ve <b>";
  h += htmlEscape(_cfg.ssid);
  h += "</b> ağına bağlanacak. Birkaç dakika içinde cihazın panelde çevrimiçi görünür.</p>"
       "<p class=n>Telefonun bu ağdan kendiliğinden ayrılabilir.</p></body></html>";
  web->send(200, "text/html; charset=utf-8", h);
  log("Kurulum bilgileri alindi (WiFi: %s). Kart yeniden basliyor.", _cfg.ssid);
  restartSoon(1500);
}

#endif
