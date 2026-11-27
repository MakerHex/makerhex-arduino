// MakerHex Arduino kütüphanesi
// ESP32 ve ESP8266 kartlarını MakerHex paneline şifreli MQTT ile bağlar.
// https://makerhex.com · MIT lisansı
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#pragma once

#include <Arduino.h>

#if defined(ESP32)
  #include <WiFi.h>
  #include <WiFiClientSecure.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <WiFiClientSecureBearSSL.h>
#else
  #error "MakerHex kutuphanesi su an yalniz ESP32 ve ESP8266 kartlarini destekler."
#endif

#include <PubSubClient.h>

#define MAKERHEX_VERSION "0.1.0"

// Aşağıdaki sınırlar, kütüphaneyi eklemeden önce #define ile değiştirilebilir.
#ifndef MAKERHEX_MAX_VALUES
#define MAKERHEX_MAX_VALUES 16      // Gönderilebilecek en fazla değişken
#endif
#ifndef MAKERHEX_MAX_INPUTS
#define MAKERHEX_MAX_INPUTS 8       // Panelden komut alan en fazla değişken
#endif
#ifndef MAKERHEX_BUFFER_SIZE
#define MAKERHEX_BUFFER_SIZE 1024   // Bir mesajın en fazla boyutu (bayt)
#endif

#define MAKERHEX_KEY_LEN 32         // Değişken adı (MQTT Topic) en fazla 31 karakter
#define MAKERHEX_VALUE_LEN 48       // Bir değerin metin hali en fazla 47 karakter
#define MAKERHEX_TEXT_LEN 64        // Gelen komutun en fazla uzunluğu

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

class MakerHex {
public:
  MakerHex();

  // Bilgileri MakerHex panelinde, cihazı oluşturduktan sonra görürsün.
  void begin(const char* wifiSsid, const char* wifiPassword,
             const char* mqttUser, const char* mqttPassword,
             const char* topicPrefix);

  // loop() içinde her turda çağır. Bağlantıyı, komutları ve gönderimi yönetir.
  void loop();

  // WiFi ve MakerHex bağlantısı hazır mı?
  bool connected();

  // ---- Ayarlar ----
  // Gönderim aralığı (saniye). Paketine göre: Ücretsiz 30, Maker 5, Pro ve Ultimate 1. Varsayılan 30.
  void setInterval(uint16_t seconds);
  // Durum mesajlarını yazdıracağın yer. Varsayılan Serial; kapatmak için nullptr.
  void setDebug(Print* output);
  // Her gönderilen mesajı seri porta yazsın mı? Varsayılan: evet.
  void setLogSends(bool enabled);
  // Sunucu (yalnız test için). Varsayılan mqtt.makerhex.com:8883.
  void setServer(const char* host, uint16_t port = 8883);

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
              const char* statusKey = nullptr);
  // Panelden gelen bir değeri kendin işle (ör. hedef sıcaklık, servo açısı).
  bool onCommand(const char* key, MakerHexCommandHandler handler);
  // Bağlantı koptuğunda çağrılacak kendi fonksiyonun.
  void onSafeState(MakerHexSafeStateHandler handler);
  // output() ile tanımlı çıkışın şu anki durumu.
  bool outputState(const char* key);

private:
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

  void log(const char* fmt, ...);
  int findSlot(const char* key, bool create);
  int findInput(const char* key, bool create);
  void setNumber(const char* key, double value, uint8_t decimals);
  void setRaw(const char* key, const char* jsonValue);
  void writeOutput(Input& in, bool on);
  void applySafeState();
  void startWifi();
  void connectMqtt();
  void subscribeAll();
  void subscribeInput(const Input& in);
  void handleMessage(char* topic, uint8_t* payload, unsigned int length);
  int publishData();
  size_t buildJson(char* out, size_t size, bool& overflow);
  static float parseCommand(const char* text);
  static void explainMqttState(int state, char* out, size_t size);

#if defined(ESP8266)
  BearSSL::X509List _certs;
  BearSSL::WiFiClientSecure _tls;
#else
  WiFiClientSecure _tls;
#endif
  PubSubClient _mqtt;

  Slot _slots[MAKERHEX_MAX_VALUES];
  Input _inputs[MAKERHEX_MAX_INPUTS];

  char _ssid[33];
  char _wifiPass[65];
  char _user[64];
  char _mqttPass[96];
  char _prefix[96];
  char _dataTopic[112];
  char _setPrefix[112];
  char _clientId[96];
  char _json[MAKERHEX_BUFFER_SIZE];

  const char* _host;
  uint16_t _port;
  unsigned long _intervalMs;
  Print* _dbg;
  bool _logSends;
  MakerHexSafeStateHandler _safeHandler;

  bool _begun;
  bool _wifiWasUp;
  bool _ntpStarted;
  bool _timeOk;
  bool _linkUp;
  bool _sendRequested;
  uint8_t _tokens;
  unsigned long _lastWifiTry;
  unsigned long _lastMqttTry;
  unsigned long _lastTimeLog;
  unsigned long _lastSend;
  unsigned long _lastRefill;
};
