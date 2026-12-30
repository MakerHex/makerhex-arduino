// MakerHex Arduino kütüphanesi · MIT lisansı
#include "MakerHex.h"
#include "MakerHexCerts.h"
#include "MakerHexUtil.h"

#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char* MH_DEFAULT_HOST = "mqtt.makerhex.com";
static const unsigned long MH_WIFI_RETRY_MS = 10000;   // WiFi yeniden deneme
static const unsigned long MH_MQTT_RETRY_MS = 5000;    // MakerHex yeniden deneme
static const unsigned long MH_AUTH_RETRY_MS = 60000;   // Şifre reddedilince daha seyrek dene
static const uint8_t MH_AUTH_FAIL_LIMIT = 10;
static const unsigned long MH_WIFI_SETUP_AFTER_MS = 60000;  // Hiç bağlanamazsa kurulum sayfasını aç
static const unsigned long MH_PORTAL_RETRY_MS = 300000;     // Kayıtlı bilgi varken sayfa 5 dk açık kalır
static const time_t MH_VALID_TIME = 1700000000;        // Saat alındı mı? (Kasım 2023 sonrası)
// Sunucu cihaz başına kısa süreli 5 mesajlık esneklik tanır; güvenli tarafta kalmak için 3 kullanıyoruz.
static const uint8_t MH_MAX_TOKENS = 3;
// Sunucu cihaz başına saniyede 1 mesaj kabul ediyor; iki mesaj arasında en az bu kadar beklenir.
static const unsigned long MH_MIN_GAP_MS = 1500;
static const unsigned long MH_MIN_PERIOD_MS = 5000;

MakerHex* MakerHex::_instance = nullptr;

MakerHex::MakerHex()
#if MAKERHEX_BEARSSL
  : _certs(MAKERHEX_ROOT_CA), _tls(), _mqtt(_tls)
#else
  : _tls(), _mqtt(_tls)
#endif
{
  memset(_slots, 0, sizeof(_slots));
  memset(_inputs, 0, sizeof(_inputs));
  memset(_descs, 0, sizeof(_descs));
  memset(&_cfg, 0, sizeof(_cfg));
  for (int i = 0; i < MAKERHEX_MAX_INPUTS; i++) _inputs[i].pin = -1;
  _dataTopic[0] = _metaTopic[0] = _setPrefix[0] = _clientId[0] = _json[0] = _example[0] = '\0';
  _line[0] = '\0';
  _lineLen = 0;
  _lineOverflow = false;
  mhCopy(_cfg.host, sizeof(_cfg.host), MH_DEFAULT_HOST);
  _cfg.port = 8883;
  _intervalMs = 30000UL;
  _intervalByUser = false;
  _dbg = &Serial;
  _setupPort = &Serial;
  _logSends = true;
  _safeHandler = nullptr;
  _begun = _auto = false;
  _wifiWasUp = _wifiEverUp = false;
  _ntpStarted = _timeOk = _linkUp = false;
  _sendRequested = _metaSent = _metaOnConnect = false;
  _tokens = MH_MAX_TOKENS;
  _authFails = 0;
  _resetPin = -1;
  _resetPinSet = false;
  _resetPressedAt = _lastResetCheck = 0;
  _wifiStartedAt = _lastWifiTry = _lastMqttTry = 0;
  _mqttRetryMs = MH_MQTT_RETRY_MS;
  _lastClaimTry = 0;
  _claimRetryMs = 0;
  _lastTimeLog = _lastSend = _lastRefill = _lastPublish = 0;
  _restartAt = 0;
  _state = "";
  _portalActive = false;
  _portalStartedAt = _portalTimeoutMs = 0;
  _web = _dns = nullptr;
  _apName[0] = '\0';
  _networkCount = 0;
  _instance = this;
}

// ---------------------------------------------------------------- ayarlar

void MakerHex::setExample(const char* exampleId) { mhCopy(_example, sizeof(_example), exampleId); }

void MakerHex::setInterval(uint16_t seconds) {
  if (seconds < 1) seconds = 1;
  _intervalMs = (unsigned long)seconds * 1000UL;
  _intervalByUser = true;
}

void MakerHex::setDebug(Print* output) { _dbg = output; }
void MakerHex::setLogSends(bool enabled) { _logSends = enabled; }
void MakerHex::setSetupPort(Stream* port) { _setupPort = port; }
void MakerHex::setResetButton(int pin) { _resetPin = pin; _resetPinSet = true; }

void MakerHex::setServer(const char* host, uint16_t port) {
  mhCopy(_cfg.host, sizeof(_cfg.host), host ? host : MH_DEFAULT_HOST);
  _cfg.port = port;
  if (_begun) _mqtt.setServer(_cfg.host, _cfg.port);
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

const char* MakerHex::boardName() {
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  return "esp32c3";
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  return "esp32s3";
#elif defined(ESP32)
  return "esp32";
#elif defined(ESP8266)
  return "esp8266";
#elif defined(PICO_RP2350)
  return "rp2350";
#else
  return "rp2040";
#endif
}

// ---------------------------------------------------------------- başlangıç

void MakerHex::commonBegin() {
  log("Surum %s (%s)", MAKERHEX_VERSION, boardName());
#if MAKERHEX_BEARSSL
  _tls.setTrustAnchors(&_certs);
#else
  _tls.setCACert(MAKERHEX_ROOT_CA);
#endif
  _mqtt.setCallback(mqttCallback);
  _mqtt.setBufferSize(MAKERHEX_BUFFER_SIZE + 128);
  _mqtt.setKeepAlive(30);
  _mqtt.setSocketTimeout(10);

  if (!_resetPinSet) {
#if defined(CONFIG_IDF_TARGET_ESP32C3)
    _resetPin = 9;
#elif defined(ESP32) || defined(ESP8266)
    _resetPin = 0;
#else
    _resetPin = -2;   // Pico: BOOTSEL tuşu
#endif
  }
  if (_resetPin >= 0) pinMode((uint8_t)_resetPin, INPUT_PULLUP);

#if defined(ESP32) || defined(ESP8266)
  WiFi.persistent(false);   // Her açılışta flash belleğe yazmasın
#endif
  WiFi.mode(WIFI_STA);
  _begun = true;
}

// Bilgiler (_cfg) hazır olunca konu adlarını ve sunucuyu ayarlar.
void MakerHex::applyConfig() {
  size_t n = strlen(_cfg.prefix);
  while (n > 0 && _cfg.prefix[n - 1] == '/') _cfg.prefix[--n] = '\0';   // "kiraci/sera1/" -> "kiraci/sera1"
  snprintf(_dataTopic, sizeof(_dataTopic), "%s/data", _cfg.prefix);
  snprintf(_metaTopic, sizeof(_metaTopic), "%s/meta", _cfg.prefix);
  snprintf(_setPrefix, sizeof(_setPrefix), "%s/set/", _cfg.prefix);
  if (_cfg.host[0] == '\0') mhCopy(_cfg.host, sizeof(_cfg.host), MH_DEFAULT_HOST);
  if (_cfg.port == 0) _cfg.port = 8883;
  _mqtt.setServer(_cfg.host, _cfg.port);
  if (!_intervalByUser && _cfg.interval > 0) _intervalMs = (unsigned long)_cfg.interval * 1000UL;
}

void MakerHex::begin() {
  _auto = true;
  commonBegin();
  if (loadConfig()) {
    log("Kayitli bilgiler bulundu (WiFi: %s).", _cfg.ssid);
  } else {
    log("Kayitli bilgi yok: kurulum bekleniyor.");
  }
  if (_cfg.user[0]) applyConfig();
  if (_cfg.ssid[0] == '\0') {
    startPortal(0);   // Süresiz kurulum
    return;
  }
  startWifi();
}

void MakerHex::begin(const char* wifiSsid, const char* wifiPassword,
                     const char* mqttUser, const char* mqttPassword,
                     const char* topicPrefix) {
  _auto = false;
  mhCopy(_cfg.ssid, sizeof(_cfg.ssid), wifiSsid);
  mhCopy(_cfg.wifiPass, sizeof(_cfg.wifiPass), wifiPassword);
  mhCopy(_cfg.user, sizeof(_cfg.user), mqttUser);
  mhCopy(_cfg.mqttPass, sizeof(_cfg.mqttPass), mqttPassword);
  mhCopy(_cfg.prefix, sizeof(_cfg.prefix), topicPrefix);
  commonBegin();
  applyConfig();

  if (_cfg.prefix[0] == '\0' || strchr(_cfg.prefix, '#') || strchr(_cfg.prefix, '+')) {
    log("HATA: Topic oneki gecersiz. Paneldeki 'Topic oneki' degerini aynen yaz.");
  }
  if (_cfg.user[0] == '\0' || _cfg.mqttPass[0] == '\0') {
    log("HATA: MQTT kullanici adi veya sifresi bos. Paneldeki cihaz bilgilerini yaz.");
  }
  startWifi();
}

void MakerHex::startWifi() {
  unsigned long now = millis();
  _lastWifiTry = now;
  if (_wifiStartedAt == 0) _wifiStartedAt = now ? now : 1;
  log("WiFi baglaniyor: %s", _cfg.ssid);
  setState("wifi");
  WiFi.disconnect();
  WiFi.begin(_cfg.ssid, _cfg.wifiPass);
}

// ---------------------------------------------------------------- ana döngü

bool MakerHex::connected() {
  return WiFi.status() == WL_CONNECTED && _mqtt.connected();
}

void MakerHex::loop() {
  if (!_begun) return;
  unsigned long now = millis();

  pollSetupPort();                       // Tarayıcıdan gelen kurulum komutları
  if (_restartAt && (long)(now - _restartAt) >= 0) { doRestart(); return; }
  if (_auto) checkResetButton(now);

  // 1) Güvenlik önce: bağlantı koptuğu an çıkışları kapat (yeniden bağlanmayı beklemeden).
  bool wifiUp = WiFi.status() == WL_CONNECTED;
  bool linkUp = wifiUp && _mqtt.connected();
  if (_linkUp && !linkUp) {
    _linkUp = false;
    log(wifiUp ? "MakerHex baglantisi koptu." : "WiFi baglantisi koptu.");
    applySafeState();
  }

  if (_portalActive) { portalLoop(now); return; }

  // Gönderim hakkı: sunucu cihaz başına "paket aralığında 1 mesaj, en fazla 5 birikir" kuralını uygular.
  // Kart her mesajda (tanıtım, değer, komut sonrası durum) bir hak harcar; haklar paket aralığının
  // %10 fazlasında bir dolar ve en fazla MH_MAX_TOKENS birikir. Böylece sunucunun sınırına hiç ulaşılmaz.
  {
    unsigned long rate = rateMs();
    unsigned long refillMs = rate + rate / 10;
    if (_tokens >= MH_MAX_TOKENS) _lastRefill = now;
    else if (now - _lastRefill >= refillMs) { _lastRefill += refillMs; _tokens++; }
  }

  // 2) WiFi
  if (!wifiUp) {
    _wifiWasUp = false;
    if (_auto && !_wifiEverUp && now - _wifiStartedAt >= MH_WIFI_SETUP_AFTER_MS) {
      int st = WiFi.status();
      emitFail(st == 1 ? "wifi_notfound" : "wifi_auth");   // 1: WL_NO_SSID_AVAIL
      log("WiFi'ye baglanilamadi. Ag adi ve sifreyi kontrol et; kurulum agi 5 dakika acik.");
      startPortal(MH_PORTAL_RETRY_MS);
      return;
    }
    if (now - _lastWifiTry >= MH_WIFI_RETRY_MS) startWifi();
    return;
  }
  if (!_wifiWasUp) {
    _wifiWasUp = true;
    _wifiEverUp = true;
    IPAddress ip = WiFi.localIP();
    log("WiFi baglandi. IP: %u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
    if (!_ntpStarted) {
#if defined(ARDUINO_ARCH_RP2040)
      NTP.begin("pool.ntp.org", "time.google.com");
#else
      configTime(0, 0, "pool.ntp.org", "time.google.com");
#endif
      _ntpStarted = true;
    }
  }

  // 3) Saat: sertifika doğrulaması için gerekli.
  if (!_timeOk) {
    if (time(nullptr) > MH_VALID_TIME) {
      _timeOk = true;
      log("Saat internetten alindi.");
    } else {
      setState("time");
      if (now - _lastTimeLog >= 5000) {
        _lastTimeLog = now;
        log("Saat bekleniyor (NTP)...");
      }
      return;
    }
  }

  // 4) Eşleştirme: kart henüz MakerHex'e tanıtılmadıysa koddan bilgileri al.
  if (_auto && _cfg.user[0] == '\0') {
    if (_cfg.code[0] == '\0') {
      log("Eslestirme kodu yok: kurulum agi aciliyor.");
      startPortal(0);
      return;
    }
    if (_lastClaimTry == 0 || now - _lastClaimTry >= _claimRetryMs) {
      _lastClaimTry = now ? now : 1;
      claimDevice();
    }
    return;
  }

  // 5) MakerHex (MQTT)
  if (!_mqtt.connected()) {
    if (_lastMqttTry == 0 || now - _lastMqttTry >= _mqttRetryMs) {
      _lastMqttTry = now ? now : 1;
      connectMqtt();
    }
    if (!_mqtt.connected()) return;
  }

  _mqtt.loop();
  if (!_mqtt.connected()) return;   // loop() sırasında kopmuş olabilir; bir sonraki turda güvenli duruma geçer

  // 6) Gönderim: komut sonrası hemen veya paket aralığında. Her mesaj bir hak harcar,
  // her turda en fazla bir mesaj ve iki mesaj arasında en az MH_MIN_GAP_MS.
  now = millis();
  if (_tokens == 0) return;
  if (_lastPublish != 0 && now - _lastPublish < MH_MIN_GAP_MS) return;
  if (_metaOnConnect || !_metaSent) {      // bağlanınca ya da sonradan yeni tanıtım eklendiyse
    _metaOnConnect = false;
    if (publishMeta()) { spend(now); return; }
    _metaSent = true;                      // gönderilemediyse her turda denemesin
  }
  bool due = _lastSend == 0 || now - _lastSend >= periodMs();
  if (!_sendRequested && !due) return;
  int r = publishData();
  if (r > 0) spend(now);
  if (r != 0) _sendRequested = false;      // r == 0: henüz değer yok; ilk set() gelince gönderilir
  if (r != 0 || due) _lastSend = now;      // değer olmasa da aralığı koru
}

// Sunucunun bu cihaza izin verdiği aralık: kurulumda gelen paket aralığı, yoksa (elle modda) setInterval().
unsigned long MakerHex::rateMs() const {
  return _cfg.interval > 0 ? (unsigned long)_cfg.interval * 1000UL : _intervalMs;
}

// Düzenli gönderim aralığı. Kendiliğinden en az MH_MIN_PERIOD_MS: 1 sn'lik pakette her saniye
// aynı değerleri göndermek gereksiz; olaylar (sendNow, komut) yine hemen gider.
// setInterval() ile istenen aralık paketin izin verdiğinden kısa olamaz.
unsigned long MakerHex::periodMs() const {
  unsigned long rate = rateMs();
  if (_intervalByUser) return _intervalMs > rate ? _intervalMs : rate;
  return rate > MH_MIN_PERIOD_MS ? rate : MH_MIN_PERIOD_MS;
}

void MakerHex::spend(unsigned long now) {
  if (_tokens >= MH_MAX_TOKENS) _lastRefill = now;   // dolum sayacı ilk harcamadan başlar
  if (_tokens > 0) _tokens--;
  _lastPublish = now ? now : 1;
}

void MakerHex::connectMqtt() {
  if (_cfg.clientId[0]) {
    mhCopy(_clientId, sizeof(_clientId), _cfg.clientId);
  } else {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    snprintf(_clientId, sizeof(_clientId), "%s-%02X%02X%02X%02X%02X%02X",
             _cfg.user, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  }

#if MAKERHEX_BEARSSL
  _tls.setX509Time(time(nullptr));
#endif

  setState("mqtt");
  log("MakerHex'e baglaniyor (%s:%u)...", _cfg.host, _cfg.port);
  if (_mqtt.connect(_clientId, _cfg.user, _cfg.mqttPass)) {
    _linkUp = true;
    _authFails = 0;
    _mqttRetryMs = MH_MQTT_RETRY_MS;
    log("MakerHex'e baglandi.");
    setState("online");
    subscribeAll();
    _metaOnConnect = true;   // Önce tanıtım, en az MH_MIN_GAP_MS sonra değerler
    _sendRequested = true;   // Bağlanınca tüm değerleri ve durumları bildir
  } else {
    int st = _mqtt.state();
    char hint[120];
    explainMqttState(st, hint, sizeof(hint));
    if (st == 4 || st == 5) {
      if (_authFails < 255) _authFails++;
      if (_authFails == MH_AUTH_FAIL_LIMIT) {
        emitFail("mqtt_auth");
        _mqttRetryMs = MH_AUTH_RETRY_MS;
        log("Cihaz panelde silinmis ya da sifresi degismis olabilir. Yeniden eslestirmek icin");
        log("BOOT tusuna 5 sn bas ya da makerhex.com'da 'Kartimi eslestir'i kullan.");
      }
    } else {
      _authFails = 0;
    }
    log("Baglanamadi (kod %d): %s. %lu sn sonra tekrar.", st, hint, _mqttRetryMs / 1000UL);
  }
}

void MakerHex::mqttCallback(char* topic, uint8_t* payload, unsigned int length) {
  if (_instance) _instance->handleMessage(topic, payload, length);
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

// ---------------------------------------------------------------- panele tanıtma

MakerHex::Desc* MakerHex::describe(const char* key, const char* label, uint8_t type, bool writable) {
  if (!key || key[0] == '\0' || strlen(key) >= MAKERHEX_KEY_LEN) return nullptr;
  Desc* freeDesc = nullptr;
  for (int i = 0; i < MAKERHEX_MAX_DESC; i++) {
    if (_descs[i].used && strcmp(_descs[i].key, key) == 0) { freeDesc = &_descs[i]; break; }
    if (!_descs[i].used && !freeDesc) freeDesc = &_descs[i];
  }
  if (!freeDesc) {
    log("Uyari: En fazla %d degisken tanitilabilir ('%s' tanitilmadi, yine gonderilir).", MAKERHEX_MAX_DESC, key);
    return nullptr;
  }
  if (!freeDesc->used) {
    memset(freeDesc, 0, sizeof(*freeDesc));
    mhCopy(freeDesc->key, sizeof(freeDesc->key), key);
    freeDesc->minValue = NAN;
    freeDesc->maxValue = NAN;
    freeDesc->decimals = 255;
    freeDesc->used = true;
  }
  if (label) mhCopyUtf8(freeDesc->label, sizeof(freeDesc->label), label);
  freeDesc->type = type;
  freeDesc->writable = writable;
  _metaSent = false;
  return freeDesc;
}

void MakerHex::sensor(const char* key, const char* label, const char* unit,
                      uint8_t decimals, float minValue, float maxValue) {
  Desc* d = describe(key, label, DT_NUM, false);
  if (!d) return;
  if (unit) mhCopyUtf8(d->unit, sizeof(d->unit), unit);
  d->decimals = decimals;
  d->minValue = minValue;
  d->maxValue = maxValue;
}

void MakerHex::status(const char* key, const char* label, const char* onText, const char* offText) {
  Desc* d = describe(key, label, DT_BOOL, false);
  if (!d) return;
  if (onText) mhCopyUtf8(d->onText, sizeof(d->onText), onText);
  if (offText) mhCopyUtf8(d->offText, sizeof(d->offText), offText);
}

void MakerHex::info(const char* key, const char* label) { describe(key, label, DT_TEXT, false); }

size_t MakerHex::buildMeta(char* out, size_t size) {
  char esc[96];
  int w = snprintf(out, size, "{\"v\":1,\"fw\":\"makerhex-arduino/%s\",\"board\":\"%s\"", MAKERHEX_VERSION, boardName());
  if (w < 0 || (size_t)w >= size) return 0;
  size_t pos = (size_t)w;
  if (_example[0]) {
    mhJsonEscape(esc, sizeof(esc), _example);
    w = snprintf(out + pos, size - pos, ",\"example\":\"%s\"", esc);
    if (w < 0 || (size_t)w >= size - pos) return 0;
    pos += (size_t)w;
  }
  w = snprintf(out + pos, size - pos, ",\"rssi\":%d,\"keys\":[", (int)WiFi.RSSI());
  if (w < 0 || (size_t)w >= size - pos) return 0;
  pos += (size_t)w;

  int count = 0, skipped = 0;
  for (int i = 0; i < MAKERHEX_MAX_DESC; i++) {
    const Desc& d = _descs[i];
    if (!d.used) continue;
    char item[260];
    size_t ip = 0;
    static const char* types[] = {"num", "bool", "text"};
    ip += snprintf(item + ip, sizeof(item) - ip, "%s{\"k\":\"%s\",\"t\":\"%s\"", count ? "," : "", d.key, types[d.type % 3]);
    if (d.label[0]) { mhJsonEscape(esc, sizeof(esc), d.label); ip += snprintf(item + ip, sizeof(item) - ip, ",\"l\":\"%s\"", esc); }
    if (d.unit[0])  { mhJsonEscape(esc, sizeof(esc), d.unit);  ip += snprintf(item + ip, sizeof(item) - ip, ",\"u\":\"%s\"", esc); }
    if (d.writable) ip += snprintf(item + ip, sizeof(item) - ip, ",\"w\":1");
    if (d.momentary) ip += snprintf(item + ip, sizeof(item) - ip, ",\"m\":1");
    if (d.decimals != 255) ip += snprintf(item + ip, sizeof(item) - ip, ",\"d\":%u", d.decimals);
    if (!isnan(d.minValue)) { char n[24]; mhFormatNumber(n, sizeof(n), d.minValue); ip += snprintf(item + ip, sizeof(item) - ip, ",\"min\":%s", n); }
    if (!isnan(d.maxValue)) { char n[24]; mhFormatNumber(n, sizeof(n), d.maxValue); ip += snprintf(item + ip, sizeof(item) - ip, ",\"max\":%s", n); }
    if (d.onText[0])  { mhJsonEscape(esc, sizeof(esc), d.onText);  ip += snprintf(item + ip, sizeof(item) - ip, ",\"on\":\"%s\"", esc); }
    if (d.offText[0]) { mhJsonEscape(esc, sizeof(esc), d.offText); ip += snprintf(item + ip, sizeof(item) - ip, ",\"off\":\"%s\"", esc); }
    if (ip + 2 >= sizeof(item)) { skipped++; continue; }
    item[ip++] = '}';
    item[ip] = '\0';
    if (pos + ip + 3 >= size) { skipped++; continue; }   // "]}" için yer bırak
    memcpy(out + pos, item, ip + 1);
    pos += ip;
    count++;
  }
  if (skipped) log("Uyari: %d degisken tanitim mesajina sigmadi.", skipped);
  out[pos++] = ']';
  out[pos++] = '}';
  out[pos] = '\0';
  return pos;
}

bool MakerHex::publishMeta() {
  size_t len = buildMeta(_json, sizeof(_json));
  if (len == 0) return false;
  bool ok = _mqtt.publish(_metaTopic, _json);
  if (ok) _metaSent = true;
  return ok;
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

bool MakerHex::output(const char* key, uint8_t pin, MakerHexRelay mode, const char* statusKey,
                      const char* label) {
  int i = findInput(key, true);
  if (i < 0) return false;
  Input& in = _inputs[i];
  in.pin = pin;
  in.mode = (uint8_t)mode;
  mhCopy(in.statusKey, sizeof(in.statusKey), statusKey);
  pinMode(pin, OUTPUT);
  writeOutput(in, false);   // Açılışta kapalı
  describe(key, label, DT_BOOL, true);
  if (in.statusKey[0]) {
    char l[MAKERHEX_LABEL_LEN + 8];
    snprintf(l, sizeof(l), "%s durumu", label ? label : key);
    Desc* d = describe(in.statusKey, l, DT_BOOL, false);
    if (d) { mhCopyUtf8(d->onText, sizeof(d->onText), "Açık"); mhCopyUtf8(d->offText, sizeof(d->offText), "Kapalı"); }
  }
  if (_linkUp) subscribeInput(in);
  return true;
}

bool MakerHex::slider(const char* key, const char* label, float minValue, float maxValue,
                      MakerHexCommandHandler handler, const char* unit) {
  if (!onCommand(key, handler)) return false;
  Desc* d = describe(key, label, DT_NUM, true);
  if (d) {
    d->minValue = minValue;
    d->maxValue = maxValue;
    if (unit) mhCopyUtf8(d->unit, sizeof(d->unit), unit);
  }
  return true;
}

bool MakerHex::textInput(const char* key, const char* label, MakerHexCommandHandler handler) {
  if (!onCommand(key, handler)) return false;
  describe(key, label, DT_TEXT, true);
  return true;
}

bool MakerHex::button(const char* key, const char* label, MakerHexCommandHandler handler) {
  if (!onCommand(key, handler)) return false;
  Desc* d = describe(key, label, DT_BOOL, true);
  if (d) d->momentary = true;
  return true;
}

bool MakerHex::toggle(const char* key, const char* label, MakerHexCommandHandler handler,
                      const char* onText, const char* offText) {
  if (!onCommand(key, handler)) return false;
  Desc* d = describe(key, label, DT_BOOL, true);
  if (!d) return true;
  d->momentary = false;
  if (onText) mhCopyUtf8(d->onText, sizeof(d->onText), onText);
  if (offText) mhCopyUtf8(d->offText, sizeof(d->offText), offText);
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
    // Kaydırıcı ve sayı komutları: kart bu değeri zaten gönderiyorsa yeni değeri
    // hemen bildir. Böylece panel eski değere geri dönmez. Programın kendi
    // fonksiyonu değeri sınırlarsa (constrain) aşağıda mh.set ile düzeltebilir.
    if (!isnan(number) && findSlot(in.key, false) >= 0) {
      setNumber(in.key, number, (number == (double)(long)number) ? 0 : 2);
      _sendRequested = true;
    }
  }

  if (in.handler) in.handler(in.key, start, number);
}
