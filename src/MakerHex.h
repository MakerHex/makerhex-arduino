// MakerHex Arduino kütüphanesi
// ESP32, ESP8266 ve Raspberry Pi Pico 2 W kartlarını MakerHex paneline şifreli MQTT ile bağlar.
// https://makerhex.com · MIT lisansı
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#pragma once

#include <Arduino.h>

#if defined(ESP32)
  #include <WiFi.h>
  #include <WiFiClientSecure.h>
  #define MAKERHEX_BEARSSL 0
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <WiFiClientSecureBearSSL.h>
  #define MAKERHEX_BEARSSL 1
#elif defined(ARDUINO_ARCH_RP2040)
  #include <WiFi.h>
  #include <WiFiClientSecure.h>
  #define MAKERHEX_BEARSSL 1
#else
  #error "MakerHex kutuphanesi ESP32, ESP8266 ve Raspberry Pi Pico W / Pico 2 W kartlarini destekler."
#endif

#include <PubSubClient.h>

#define MAKERHEX_VERSION "0.3.3"

// Aşağıdaki sınırlar, kütüphaneyi eklemeden önce #define ile değiştirilebilir.
#ifndef MAKERHEX_MAX_VALUES
#define MAKERHEX_MAX_VALUES 16      // Gönderilebilecek en fazla değişken
#endif
#ifndef MAKERHEX_MAX_INPUTS
#define MAKERHEX_MAX_INPUTS 8       // Panelden komut alan en fazla değişken
#endif
#ifndef MAKERHEX_MAX_DESC
#define MAKERHEX_MAX_DESC 20        // Panele tanıtılan (etiketli) en fazla değişken
#endif
#ifndef MAKERHEX_BUFFER_SIZE
#define MAKERHEX_BUFFER_SIZE 2048   // Bir mesajın en fazla boyutu (bayt); sunucu sınırı 4096
#endif
// Eşleştirme sunucusu. Let's Encrypt sertifikasıyla sunulmalı (kütüphane yalnız ISRG köklerine güvenir).
#ifndef MAKERHEX_PROVISION_HOST
#define MAKERHEX_PROVISION_HOST "makerhex.com"
#endif

#define MAKERHEX_KEY_LEN 32         // Değişken adı (MQTT Topic) en fazla 31 karakter
#define MAKERHEX_VALUE_LEN 48       // Bir değerin metin hali en fazla 47 karakter
#define MAKERHEX_TEXT_LEN 64        // Gelen komutun en fazla uzunluğu
#define MAKERHEX_LABEL_LEN 28       // Paneldeki etiket (UTF-8 bayt)
#define MAKERHEX_UNIT_LEN 10

// Röle modülünün tetikleme yönü. Hazır modüllerin çoğu LOW ile çeker.
enum MakerHexRelay : uint8_t {
  MH_ACTIVE_HIGH = 0,   // Pin HIGH olunca çıkış açılır (LED, transistör, MOSFET)
  MH_ACTIVE_LOW = 1     // Pin LOW olunca çıkış açılır (çoğu röle modülü)
};

// Panelden gelen komut için çağrılan fonksiyon.
// key: değişkenin MQTT Topic adı, text: gelen metin, number: sayıya çevrilmiş hali (sayı değilse NAN)
typedef void (*MakerHexCommandHandler)(const char* key, const char* text, float number);

// Bağlantı koptuğunda çağrılan fonksiyon (kendi çıkışlarını güvenli duruma almak için).
typedef void (*MakerHexSafeStateHandler)();

// Kart ile MakerHex arasındaki bilgiler (kartta saklanır).
struct MakerHexConfig {
  char ssid[33];
  char wifiPass[65];
  char code[16];        // Henüz kullanılmamış eşleştirme kodu
  char name[41];        // Cihaz adı (eşleştirmede panele gider)
  char host[64];
  uint16_t port;
  char user[64];
  char mqttPass[96];
  char prefix[96];
  char clientId[96];
  uint16_t interval;    // Paketin izin verdiği gönderim aralığı (sn), 0: bilinmiyor
};

class MakerHex {
public:
  MakerHex();

  // ---- Başlatma ----
  // KOLAY YOL: Bilgi yazmadan başlat. WiFi ve MakerHex bilgileri ilk kurulumda
  // tarayıcıdan (makerhex.com) ya da kartın açtığı "MakerHex-XXXX" WiFi ağından girilir ve kartta saklanır.
  void begin();

  // ELLE YOL: Bilgileri koda yaz (panelde cihazın "MQTT bağlantı bilgileri" kartında).
  void begin(const char* wifiSsid, const char* wifiPassword,
             const char* mqttUser, const char* mqttPassword,
             const char* topicPrefix);

  // loop() içinde her turda çağır. Bağlantıyı, komutları ve gönderimi yönetir. delay() kullanma.
  void loop();

  // WiFi ve MakerHex bağlantısı hazır mı?
  bool connected();

  // ---- Ayarlar (begin'den önce çağır) ----
  // Hangi örnek? Panel, bu bilgiyle cihaz sayfasında örneği gösterir. Ör. "001-ilk-baglanti"
  void setExample(const char* exampleId);
  // Gönderim aralığı (saniye). Verilmezse paketin izin verdiği aralık kullanılır (Ücretsiz 30 sn).
  void setInterval(uint16_t seconds);
  // Durum mesajlarını yazdıracağın yer. Varsayılan Serial; kapatmak için nullptr.
  void setDebug(Print* output);
  // Her gönderilen mesajı seri porta yazsın mı? Varsayılan: evet.
  void setLogSends(bool enabled);
  // Kurulum komutlarının geldiği port (tarayıcıdan kurulum). Varsayılan Serial.
  void setSetupPort(Stream* port);
  // Kayıtlı bilgileri silen tuş (5 sn basılı tut). Varsayılan: kartın BOOT tuşu. Kapatmak için -1.
  void setResetButton(int pin);
  // Sunucu (yalnız test için). Varsayılan mqtt.makerhex.com:8883.
  void setServer(const char* host, uint16_t port = 8883);
  // Kayıtlı WiFi ve MakerHex bilgilerini sil ve kartı yeniden başlat.
  void resetSettings();

  // ---- Panele tanıtma (isteğe bağlı ama önerilir) ----
  // Panel bu bilgilerle doğru etiketi, birimi ve bileşeni (gösterge, anahtar...) kendisi seçer.
  // Ölçüm: ör. mh.sensor("sicaklik", "Sıcaklık", "°C", 1, -10, 50);
  void sensor(const char* key, const char* label, const char* unit = nullptr,
              uint8_t decimals = 1, float minValue = NAN, float maxValue = NAN);
  // Açık/kapalı durum: ör. mh.status("kapi", "Kapı", "Açık", "Kapalı");
  void status(const char* key, const char* label, const char* onText = nullptr, const char* offText = nullptr);
  // Metin bilgisi: ör. mh.info("kart", "Son okunan kart");
  void info(const char* key, const char* label);

  // ---- Veri gönderme ----
  // Değeri kaydeder; kütüphane paket aralığında hepsini tek mesajda gönderir.
  // loop() içinde istediğin kadar sık çağırabilirsin. Okunamayan değer (NaN) gönderilmez.
  void set(const char* key, float value, uint8_t decimals = 2);
  void set(const char* key, double value, uint8_t decimals = 2);
  void set(const char* key, int value);
  void set(const char* key, unsigned int value);
  void set(const char* key, long value);
  void set(const char* key, unsigned long value);
  void set(const char* key, bool value);
  void set(const char* key, const char* text);
  // Bu değişkeni artık gönderme.
  void remove(const char* key);
  // Konum: "enlem" ve "boylam" olarak gönderilir. Geçersiz konum (0,0 vb.) gönderilmez.
  void location(double latitude, double longitude);
  // Bekleyen değerleri ilk fırsatta gönder (kısa süreli esneklik payını kullanır).
  void sendNow();

  // ---- Panelden komut alma ----
  // Bir pini panelden aç/kapa yap. Açılışta ve bağlantı koptuğunda kendiliğinden kapanır.
  // statusKey verilirse çıkışın gerçek durumu bu değişkenle panele bildirilir (ör. "fan_durum").
  bool output(const char* key, uint8_t pin, MakerHexRelay mode = MH_ACTIVE_HIGH,
              const char* statusKey = nullptr, const char* label = nullptr);
  // Panelden sayı al (kaydırıcı): ör. mh.slider("parlaklik", "Parlaklık", 0, 100, parlaklikDegisti);
  bool slider(const char* key, const char* label, float minValue, float maxValue,
              MakerHexCommandHandler handler, const char* unit = nullptr);
  // Panelden metin al: ör. mh.textInput("mesaj", "Ekran mesajı", mesajGeldi);
  bool textInput(const char* key, const char* label, MakerHexCommandHandler handler);
  // Panelde basmalı düğme (her basışta 1 gelir): ör. mh.button("zil", "Zil çal", zilCal);
  bool button(const char* key, const char* label, MakerHexCommandHandler handler);
  // Panelde aç/kapa anahtarı (1/0 gelir). Anahtarın konumunu göstermek için mh.set(key, durum) yaz.
  // ör. mh.toggle("fan", "Fan", fanKomut, "Açık", "Kapalı");
  bool toggle(const char* key, const char* label, MakerHexCommandHandler handler,
              const char* onText = nullptr, const char* offText = nullptr);
  // Panelden gelen bir değeri kendin işle (tanıtım yapmadan).
  bool onCommand(const char* key, MakerHexCommandHandler handler);
  // Bağlantı koptuğunda çağrılacak kendi fonksiyonun.
  void onSafeState(MakerHexSafeStateHandler handler);
  // output() ile tanımlı çıkışın şu anki durumu.
  bool outputState(const char* key);

  // ---- Durum ----
  // Kurulum modunda mı (WiFi ağı "MakerHex-XXXX" açık)?
  bool inSetup() const { return _portalActive; }

private:
  enum DescType : uint8_t { DT_NUM = 0, DT_BOOL = 1, DT_TEXT = 2 };
  struct Slot {
    char key[MAKERHEX_KEY_LEN];
    char value[MAKERHEX_VALUE_LEN];   // JSON'a hazır metin (sayı veya tırnaklı metin)
    bool used;
    bool valid;
    bool warned;
  };
  struct Input {
    char key[MAKERHEX_KEY_LEN];
    char statusKey[MAKERHEX_KEY_LEN];
    int16_t pin;                      // -1: pin yok, yalnız onCommand
    uint8_t mode;
    bool state;
    bool used;
    MakerHexCommandHandler handler;
  };
  struct Desc {
    char key[MAKERHEX_KEY_LEN];
    char label[MAKERHEX_LABEL_LEN];
    char unit[MAKERHEX_UNIT_LEN];
    char onText[12];
    char offText[12];
    float minValue;
    float maxValue;
    uint8_t type;
    uint8_t decimals;
    bool writable;
    bool momentary;
    bool used;
  };

  // MakerHex.cpp
  void log(const char* fmt, ...);
  int findSlot(const char* key, bool create);
  int findInput(const char* key, bool create);
  Desc* describe(const char* key, const char* label, uint8_t type, bool writable);
  void setNumber(const char* key, double value, uint8_t decimals);
  void setRaw(const char* key, const char* jsonValue);
  void writeOutput(Input& in, bool on);
  void applySafeState();
  void commonBegin();
  void applyConfig();
  void startWifi();
  void connectMqtt();
  void subscribeAll();
  void subscribeInput(const Input& in);
  void handleMessage(char* topic, uint8_t* payload, unsigned int length);
  static void mqttCallback(char* topic, uint8_t* payload, unsigned int length);
  int publishData();
  bool publishMeta();
  void spend(unsigned long now);
  unsigned long rateMs() const;
  unsigned long periodMs() const;
  size_t buildJson(char* out, size_t size, bool& overflow);
  size_t buildMeta(char* out, size_t size);
  static float parseCommand(const char* text);
  static void explainMqttState(int state, char* out, size_t size);
  static const char* boardName();

  // MakerHexSetup.cpp
  bool loadConfig();
  bool saveConfig();
  void clearConfig();
  size_t configToJson(char* out, size_t size) const;
  bool configFromJson(const char* json);
  void pollSetupPort();
  void handleSetupLine(char* line);
  bool applySetupJson(const char* json, const char** err);
  void setState(const char* state);
  void emitFail(const char* code);
  void restartSoon(unsigned long ms);
  void doRestart();
  void checkResetButton(unsigned long now);
  int claimDevice();
  void macString(char* out, size_t size);
  void startPortal(unsigned long timeoutMs);
  void stopPortal();
  void portalLoop(unsigned long now);
  void portalSendPage();
  void portalSave();

#if MAKERHEX_BEARSSL
  BearSSL::X509List _certs;
  BearSSL::WiFiClientSecure _tls;
#else
  WiFiClientSecure _tls;
#endif
  PubSubClient _mqtt;

  Slot _slots[MAKERHEX_MAX_VALUES];
  Input _inputs[MAKERHEX_MAX_INPUTS];
  Desc _descs[MAKERHEX_MAX_DESC];
  MakerHexConfig _cfg;

  char _dataTopic[112];
  char _metaTopic[112];
  char _setPrefix[112];
  char _clientId[96];
  char _example[40];
  char _json[MAKERHEX_BUFFER_SIZE];
  char _line[600];
  size_t _lineLen;
  bool _lineOverflow;

  unsigned long _intervalMs;
  bool _intervalByUser;
  Print* _dbg;
  Stream* _setupPort;
  bool _logSends;
  MakerHexSafeStateHandler _safeHandler;

  bool _begun;
  bool _auto;              // begin() ile (kayıtlı bilgilerle) mi başladı?
  bool _wifiWasUp;
  bool _wifiEverUp;
  bool _ntpStarted;
  bool _timeOk;
  bool _linkUp;
  bool _sendRequested;
  bool _metaSent;
  bool _metaOnConnect;    // bağlanınca tanıtım bir kez, sonra değerler (aralarında en az MH_MIN_GAP_MS)
  uint8_t _tokens;
  uint8_t _authFails;
  int _resetPin;
  bool _resetPinSet;
  unsigned long _resetPressedAt;
  unsigned long _lastResetCheck;
  unsigned long _wifiStartedAt;
  unsigned long _lastWifiTry;
  unsigned long _lastMqttTry;
  unsigned long _mqttRetryMs;
  unsigned long _lastClaimTry;
  unsigned long _claimRetryMs;
  unsigned long _lastTimeLog;
  unsigned long _lastSend;
  unsigned long _lastPublish;   // herhangi bir mesajın son gönderimi (sunucu: cihaz başına saniyede 1 mesaj)
  unsigned long _lastRefill;
  unsigned long _restartAt;
  const char* _state;

  // Kurulum sayfası
  bool _portalActive;
  unsigned long _portalStartedAt;
  unsigned long _portalTimeoutMs;
  void* _web;              // Web sunucusu (yalnız kurulumda oluşturulur)
  void* _dns;
  char _apName[20];
  char _networks[8][33];
  uint8_t _networkCount;

  static MakerHex* _instance;
};
