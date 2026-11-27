// MakerHex Arduino kütüphanesi · MIT lisansı
#include "MakerHex.h"
#include "MakerHexCerts.h"

#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char* MH_DEFAULT_HOST = "mqtt.makerhex.com";
static const unsigned long MH_WIFI_RETRY_MS = 10000;   // WiFi yeniden deneme
static const unsigned long MH_MQTT_RETRY_MS = 5000;    // MakerHex yeniden deneme
static const time_t MH_VALID_TIME = 1700000000;        // Saat alındı mı? (Kasım 2023 sonrası)
// Sunucu cihaz başına kısa süreli 5 mesajlık esneklik tanır; güvenli tarafta kalmak için 3 kullanıyoruz.
static const uint8_t MH_MAX_TOKENS = 3;

static void mhCopy(char* dst, size_t size, const char* src) {
  if (!dst || size == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  strncpy(dst, src, size - 1);
  dst[size - 1] = '\0';
}

static bool mhEqualsIgnoreCase(const char* a, const char* b) {
  while (*a && *b) {
    char ca = *a, cb = *b;
    if (ca >= 'A' && ca <= 'Z') ca = ca - 'A' + 'a';
    if (cb >= 'A' && cb <= 'Z') cb = cb - 'A' + 'a';
    if (ca != cb) return false;
    a++; b++;
  }
  return *a == '\0' && *b == '\0';
}

MakerHex::MakerHex()
#if defined(ESP8266)
  : _certs(MAKERHEX_ROOT_CA), _tls(), _mqtt(_tls)
#else
  : _tls(), _mqtt(_tls)
#endif
{
  memset(_slots, 0, sizeof(_slots));
  memset(_inputs, 0, sizeof(_inputs));
  for (int i = 0; i < MAKERHEX_MAX_INPUTS; i++) _inputs[i].pin = -1;
  _ssid[0] = _wifiPass[0] = _user[0] = _mqttPass[0] = _prefix[0] = '\0';
  _dataTopic[0] = _setPrefix[0] = _clientId[0] = _json[0] = '\0';
  _host = MH_DEFAULT_HOST;
  _port = 8883;
  _intervalMs = 30000UL;
  _dbg = &Serial;
  _logSends = true;
  _safeHandler = nullptr;
  _begun = false;
  _wifiWasUp = false;
  _ntpStarted = false;
  _timeOk = false;
  _linkUp = false;
  _sendRequested = false;
  _tokens = MH_MAX_TOKENS;
  _lastWifiTry = 0;
  _lastMqttTry = 0;
  _lastTimeLog = 0;
  _lastSend = 0;
  _lastRefill = 0;
}

// ---------------------------------------------------------------- ayarlar

void MakerHex::setInterval(uint16_t seconds) {
  if (seconds < 1) seconds = 1;
  _intervalMs = (unsigned long)seconds * 1000UL;
}

void MakerHex::setDebug(Print* output) { _dbg = output; }
void MakerHex::setLogSends(bool enabled) { _logSends = enabled; }

void MakerHex::setServer(const char* host, uint16_t port) {
  _host = host ? host : MH_DEFAULT_HOST;
  _port = port;
  if (_begun) _mqtt.setServer(_host, _port);
}

void MakerHex::log(const char* fmt, ...) {
  if (!_dbg) return;
  char buf[200];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  _dbg->print("[MakerHex] ");
  _dbg->println(buf);
}

// ---------------------------------------------------------------- başlangıç

void MakerHex::begin(const char* wifiSsid, const char* wifiPassword,
                     const char* mqttUser, const char* mqttPassword,
                     const char* topicPrefix) {
  mhCopy(_ssid, sizeof(_ssid), wifiSsid);
  mhCopy(_wifiPass, sizeof(_wifiPass), wifiPassword);
  mhCopy(_user, sizeof(_user), mqttUser);
  mhCopy(_mqttPass, sizeof(_mqttPass), mqttPassword);
  mhCopy(_prefix, sizeof(_prefix), topicPrefix);

  // Sondaki "/" işaretlerini sil: "kiraci/sera1/" -> "kiraci/sera1"
  size_t n = strlen(_prefix);
  while (n > 0 && _prefix[n - 1] == '/') _prefix[--n] = '\0';

  log("Surum %s", MAKERHEX_VERSION);
  if (n == 0 || strchr(_prefix, '#') || strchr(_prefix, '+')) {
    log("HATA: Topic oneki gecersiz. Paneldeki 'Topic oneki' degerini aynen yaz.");
  }
  if (_user[0] == '\0' || _mqttPass[0] == '\0') {
    log("HATA: MQTT kullanici adi veya sifresi bos. Paneldeki cihaz bilgilerini yaz.");
  }

  snprintf(_dataTopic, sizeof(_dataTopic), "%s/data", _prefix);
  snprintf(_setPrefix, sizeof(_setPrefix), "%s/set/", _prefix);

#if defined(ESP8266)
  _tls.setTrustAnchors(&_certs);
#else
  _tls.setCACert(MAKERHEX_ROOT_CA);
#endif

  _mqtt.setServer(_host, _port);
  _mqtt.setCallback([this](char* topic, uint8_t* payload, unsigned int length) {
    handleMessage(topic, payload, length);
  });
  _mqtt.setBufferSize(MAKERHEX_BUFFER_SIZE + 128);
  _mqtt.setKeepAlive(30);
  _mqtt.setSocketTimeout(10);

  WiFi.persistent(false);   // Her açılışta flash belleğe yazmasın
  WiFi.mode(WIFI_STA);
  _begun = true;
  startWifi();
}

void MakerHex::startWifi() {
  _lastWifiTry = millis();
  log("WiFi baglaniyor: %s", _ssid);
  WiFi.disconnect();
  WiFi.begin(_ssid, _wifiPass);
}

// ---------------------------------------------------------------- ana döngü

bool MakerHex::connected() {
  return WiFi.status() == WL_CONNECTED && _mqtt.connected();
}

void MakerHex::loop() {
  if (!_begun) return;
  unsigned long now = millis();

  // 1) Güvenlik önce: bağlantı koptuğu an çıkışları kapat (yeniden bağlanmayı beklemeden).
  bool wifiUp = WiFi.status() == WL_CONNECTED;
  bool linkUp = wifiUp && _mqtt.connected();
  if (_linkUp && !linkUp) {
    _linkUp = false;
    log(wifiUp ? "MakerHex baglantisi koptu." : "WiFi baglantisi koptu.");
    applySafeState();
  }

  // Esneklik payını paket aralığında bir artır.
  if (now - _lastRefill >= _intervalMs) {
    _lastRefill = now;
    if (_tokens < MH_MAX_TOKENS) _tokens++;
  }

  // 2) WiFi
  if (!wifiUp) {
    _wifiWasUp = false;
    if (now - _lastWifiTry >= MH_WIFI_RETRY_MS) startWifi();
    return;
  }
  if (!_wifiWasUp) {
    _wifiWasUp = true;
    IPAddress ip = WiFi.localIP();
    log("WiFi baglandi. IP: %u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
    if (!_ntpStarted) {
      configTime(0, 0, "pool.ntp.org", "time.google.com");
      _ntpStarted = true;
    }
  }

  // 3) Saat: sertifika doğrulaması için gerekli.
  if (!_timeOk) {
    if (time(nullptr) > MH_VALID_TIME) {
      _timeOk = true;
      log("Saat internetten alindi.");
    } else {
      if (now - _lastTimeLog >= 5000) {
        _lastTimeLog = now;
        log("Saat bekleniyor (NTP)...");
      }
      return;
    }
  }

  // 4) MakerHex (MQTT)
  if (!_mqtt.connected()) {
    if (_lastMqttTry == 0 || now - _lastMqttTry >= MH_MQTT_RETRY_MS) {
      _lastMqttTry = now;
      connectMqtt();
    }
    if (!_mqtt.connected()) return;
  }

  _mqtt.loop();
  if (!_mqtt.connected()) return;   // loop() sırasında kopmuş olabilir; bir sonraki turda güvenli duruma geçer

  // 5) Gönderim: komut sonrası hemen (esneklik payıyla) veya paket aralığında.
  now = millis();
  if (_sendRequested && _tokens > 0) {
    int r = publishData();
    if (r != 0) {            // gönderildi ya da hata (hatada her turda tekrar denemesin)
      _sendRequested = false;
      _lastSend = now;
      if (r > 0) _tokens--;
    }                        // r == 0: henüz gönderilecek değer yok; ilk set() gelince gönderilir
  } else if (_lastSend == 0 || now - _lastSend >= _intervalMs) {
    if (publishData() != 0) _sendRequested = false;
    _lastSend = now;         // değer olmasa da aralığı koru
  }
}

void MakerHex::connectMqtt() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(_clientId, sizeof(_clientId), "%s-%02X%02X%02X%02X%02X%02X",
           _user, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

#if defined(ESP8266)
  _tls.setX509Time(time(nullptr));
#endif

  log("MakerHex'e baglaniyor (%s:%u)...", _host, _port);
  if (_mqtt.connect(_clientId, _user, _mqttPass)) {
    _linkUp = true;
    log("MakerHex'e baglandi.");
    subscribeAll();
    _sendRequested = true;   // Bağlanınca tüm değerleri ve durumları hemen bildir
  } else {
    char hint[120];
    explainMqttState(_mqtt.state(), hint, sizeof(hint));
    log("Baglanamadi (kod %d): %s. 5 sn sonra tekrar.", _mqtt.state(), hint);
  }
}

void MakerHex::explainMqttState(int state, char* out, size_t size) {
  const char* msg;
  switch (state) {
    case -4: msg = "sunucu zamaninda cevap vermedi"; break;
    case -3: msg = "baglanti koptu"; break;
    case -2: msg = "sunucuya ulasilamadi (internet, port 8883 veya sertifika/saat sorunu)"; break;
    case 2:  msg = "istemci kimligi reddedildi"; break;
    case 3:  msg = "sunucu su an hizmet vermiyor"; break;
    case 4:
    case 5:  msg = "kullanici adi/sifre hatali ya da cihazin erisimi kapali (paneli kontrol et)"; break;
    default: msg = "bilinmeyen hata"; break;
  }
  mhCopy(out, size, msg);
}

// ---------------------------------------------------------------- veri

int MakerHex::findSlot(const char* key, bool create) {
  if (!key || key[0] == '\0') return -1;
  if (strlen(key) >= MAKERHEX_KEY_LEN) {
    log("HATA: '%s' adi cok uzun (en fazla %d karakter).", key, MAKERHEX_KEY_LEN - 1);
    return -1;
  }
  int freeIdx = -1;
  for (int i = 0; i < MAKERHEX_MAX_VALUES; i++) {
    if (_slots[i].used) {
      if (strcmp(_slots[i].key, key) == 0) return i;
    } else if (freeIdx < 0) {
      freeIdx = i;
    }
  }
  if (!create) return -1;
  if (freeIdx < 0) {
    log("HATA: En fazla %d degisken gonderilebilir ('%s' eklenmedi).", MAKERHEX_MAX_VALUES, key);
    return -1;
  }
  Slot& s = _slots[freeIdx];
  memset(&s, 0, sizeof(s));
  mhCopy(s.key, sizeof(s.key), key);
  s.used = true;
  return freeIdx;
}

void MakerHex::setRaw(const char* key, const char* jsonValue) {
  int i = findSlot(key, true);
  if (i < 0) return;
  mhCopy(_slots[i].value, sizeof(_slots[i].value), jsonValue);
  _slots[i].valid = true;
  _slots[i].warned = false;
}

void MakerHex::setNumber(const char* key, double value, uint8_t decimals) {
  int i = findSlot(key, true);
  if (i < 0) return;
  if (isnan(value) || isinf(value)) {
    _slots[i].valid = false;
    if (!_slots[i].warned) {
      _slots[i].warned = true;
      log("'%s' okunamadi (NaN), gonderilmiyor. Sensor baglantisini kontrol et.", key);
    }
    return;
  }
  if (decimals > 6) decimals = 6;
  char buf[MAKERHEX_VALUE_LEN];
  dtostrf(value, 1, decimals, buf);
  // dtostrf bazı sürümlerde başa boşluk koyabilir
  const char* p = buf;
  while (*p == ' ') p++;
  setRaw(key, p);
}

void MakerHex::set(const char* key, float value, uint8_t decimals) { setNumber(key, (double)value, decimals); }
void MakerHex::set(const char* key, double value, uint8_t decimals) { setNumber(key, value, decimals); }

void MakerHex::set(const char* key, int value) {
  char buf[16]; snprintf(buf, sizeof(buf), "%d", value); setRaw(key, buf);
}
void MakerHex::set(const char* key, unsigned int value) {
  char buf[16]; snprintf(buf, sizeof(buf), "%u", value); setRaw(key, buf);
}
void MakerHex::set(const char* key, long value) {
  char buf[24]; snprintf(buf, sizeof(buf), "%ld", value); setRaw(key, buf);
}
void MakerHex::set(const char* key, unsigned long value) {
  char buf[24]; snprintf(buf, sizeof(buf), "%lu", value); setRaw(key, buf);
}
void MakerHex::set(const char* key, bool value) { setRaw(key, value ? "1" : "0"); }

void MakerHex::set(const char* key, const char* text) {
  char buf[MAKERHEX_VALUE_LEN];
  size_t o = 0;
  buf[o++] = '"';
  for (const char* p = text ? text : ""; *p && o < sizeof(buf) - 3; p++) {
    char c = *p;
    if (c == '"' || c == '\\') {
      if (o >= sizeof(buf) - 4) break;
      buf[o++] = '\\';
      buf[o++] = c;
    } else if ((unsigned char)c < 0x20) {
      buf[o++] = ' ';   // kontrol karakterlerini boşlukla değiştir
    } else {
      buf[o++] = c;
    }
  }
  buf[o++] = '"';
  buf[o] = '\0';
  setRaw(key, buf);
}

void MakerHex::remove(const char* key) {
  int i = findSlot(key, false);
  if (i >= 0) _slots[i].used = false;
}

void MakerHex::location(double latitude, double longitude) {
  bool valid = !isnan(latitude) && !isnan(longitude) &&
               latitude >= -90.0 && latitude <= 90.0 &&
               longitude >= -180.0 && longitude <= 180.0 &&
               !(fabs(latitude) < 1e-6 && fabs(longitude) < 1e-6);
  if (!valid) {
    // GPS konum bulmadıysa iki anahtarı da gönderme
    int a = findSlot("enlem", false), b = findSlot("boylam", false);
    if (a >= 0) _slots[a].valid = false;
    if (b >= 0) _slots[b].valid = false;
    return;
  }
  setNumber("enlem", latitude, 6);
  setNumber("boylam", longitude, 6);
}

void MakerHex::sendNow() { _sendRequested = true; }

size_t MakerHex::buildJson(char* out, size_t size, bool& overflow) {
  size_t pos = 0;
  int count = 0;
  overflow = false;
  out[pos++] = '{';

  auto add = [&](const char* key, const char* value) {
    if (overflow) return;
    int w = snprintf(out + pos, size - pos, "%s\"%s\":%s", count ? "," : "", key, value);
    if (w < 0 || (size_t)w >= size - pos - 1) { overflow = true; return; }
    pos += (size_t)w;
    count++;
  };

  for (int i = 0; i < MAKERHEX_MAX_VALUES; i++) {
    if (_slots[i].used && _slots[i].valid) add(_slots[i].key, _slots[i].value);
  }
  for (int i = 0; i < MAKERHEX_MAX_INPUTS; i++) {
    const Input& in = _inputs[i];
    if (in.used && in.pin >= 0 && in.statusKey[0]) add(in.statusKey, in.state ? "1" : "0");
  }

  if (overflow) {
    log("HATA: Mesaj %u bayti asiyor; degisken sayisini azalt.", (unsigned)size);
    out[0] = '\0';
    return 0;
  }
  if (count == 0) { out[0] = '\0'; return 0; }
  out[pos++] = '}';
  out[pos] = '\0';
  return pos;
}

// 1: gönderildi, 0: gönderilecek değer yok, -1: hata
int MakerHex::publishData() {
  bool overflow = false;
  size_t len = buildJson(_json, sizeof(_json), overflow);
  if (overflow) return -1;
  if (len == 0) return 0;
  if (!_mqtt.publish(_dataTopic, _json)) {
    log("Gonderilemedi (baglanti veya mesaj boyutu).");
    return -1;
  }
  if (_logSends) log("Gonderildi: %s", _json);
  return 1;
}

// ---------------------------------------------------------------- komutlar

int MakerHex::findInput(const char* key, bool create) {
  if (!key || key[0] == '\0') return -1;
  if (strlen(key) >= MAKERHEX_KEY_LEN) {
    log("HATA: '%s' adi cok uzun (en fazla %d karakter).", key, MAKERHEX_KEY_LEN - 1);
    return -1;
  }
  int freeIdx = -1;
  for (int i = 0; i < MAKERHEX_MAX_INPUTS; i++) {
    if (_inputs[i].used) {
      if (strcmp(_inputs[i].key, key) == 0) return i;
    } else if (freeIdx < 0) {
      freeIdx = i;
    }
  }
  if (!create) return -1;
  if (freeIdx < 0) {
    log("HATA: En fazla %d komut degiskeni tanimlanabilir ('%s' eklenmedi).", MAKERHEX_MAX_INPUTS, key);
    return -1;
  }
  Input& in = _inputs[freeIdx];
  memset(&in, 0, sizeof(in));
  in.pin = -1;
  mhCopy(in.key, sizeof(in.key), key);
  in.used = true;
  return freeIdx;
}

bool MakerHex::output(const char* key, uint8_t pin, MakerHexRelay mode, const char* statusKey) {
  int i = findInput(key, true);
  if (i < 0) return false;
  Input& in = _inputs[i];
  in.pin = pin;
  in.mode = (uint8_t)mode;
  mhCopy(in.statusKey, sizeof(in.statusKey), statusKey);
  pinMode(pin, OUTPUT);
  writeOutput(in, false);   // Açılışta kapalı
  if (_linkUp) subscribeInput(in);
  return true;
}

bool MakerHex::onCommand(const char* key, MakerHexCommandHandler handler) {
  int i = findInput(key, true);
  if (i < 0) return false;
  _inputs[i].handler = handler;
  if (_linkUp) subscribeInput(_inputs[i]);
  return true;
}

void MakerHex::onSafeState(MakerHexSafeStateHandler handler) { _safeHandler = handler; }

bool MakerHex::outputState(const char* key) {
  int i = findInput(key, false);
  return i >= 0 ? _inputs[i].state : false;
}

void MakerHex::writeOutput(Input& in, bool on) {
  if (in.pin < 0) return;
  bool level = (in.mode == MH_ACTIVE_LOW) ? !on : on;
  digitalWrite((uint8_t)in.pin, level ? HIGH : LOW);
  in.state = on;
}

void MakerHex::applySafeState() {
  bool any = false;
  for (int i = 0; i < MAKERHEX_MAX_INPUTS; i++) {
    Input& in = _inputs[i];
    if (in.used && in.pin >= 0) {
      if (in.state) any = true;
      writeOutput(in, false);
    }
  }
  if (any) log("Guvenli durum: cikislar kapatildi.");
  if (_safeHandler) _safeHandler();
}

void MakerHex::subscribeInput(const Input& in) {
  char topic[160];
  snprintf(topic, sizeof(topic), "%s%s", _setPrefix, in.key);
  if (!_mqtt.subscribe(topic, 1)) log("Abone olunamadi: %s", topic);
}

void MakerHex::subscribeAll() {
  for (int i = 0; i < MAKERHEX_MAX_INPUTS; i++) {
    if (_inputs[i].used) subscribeInput(_inputs[i]);
  }
}

float MakerHex::parseCommand(const char* text) {
  if (mhEqualsIgnoreCase(text, "true") || mhEqualsIgnoreCase(text, "on")) return 1.0f;
  if (mhEqualsIgnoreCase(text, "false") || mhEqualsIgnoreCase(text, "off")) return 0.0f;
  if (text[0] == '\0') return NAN;
  char* end = nullptr;
  double v = strtod(text, &end);
  if (end == text) return NAN;
  while (*end == ' ') end++;
  if (*end != '\0') return NAN;
  return (float)v;
}

void MakerHex::handleMessage(char* topic, uint8_t* payload, unsigned int length) {
  size_t pl = strlen(_setPrefix);
  if (strncmp(topic, _setPrefix, pl) != 0) return;
  const char* key = topic + pl;
  int i = findInput(key, false);
  if (i < 0) return;
  Input& in = _inputs[i];

  // Gelen metni güvenli şekilde kopyala ve baştaki/sondaki boşlukları sil
  char text[MAKERHEX_TEXT_LEN];
  unsigned int n = length < sizeof(text) - 1 ? length : sizeof(text) - 1;
  memcpy(text, payload, n);
  text[n] = '\0';
  char* start = text;
  while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') start++;
  char* end = start + strlen(start);
  while (end > start && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n')) *--end = '\0';

  float number = parseCommand(start);

  if (in.pin >= 0) {
    if (isnan(number)) {
      log("Gecersiz komut '%s' = '%s' (1/0, true/false veya on/off bekleniyor).", in.key, start);
    } else {
      bool on = number != 0.0f;
      writeOutput(in, on);
      log("Komut: %s = %s", in.key, on ? "ACIK" : "KAPALI");
      _sendRequested = true;   // Yeni durumu hemen bildir
    }
  } else {
    log("Komut: %s = %s", in.key, start);
  }

  if (in.handler) in.handler(in.key, start, number);
}
