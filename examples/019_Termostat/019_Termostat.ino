// MakerHex — 019: Termostat: sıcaklığa göre röle
// DHT11 ve röle ile termostat. Hedef sıcaklık panelden ayarlanır.
// Ek kütüphane: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor"
//
// Bağlantı (DHT11):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   DATA → ESP32 D4 · C3 4 · ESP8266 D2 · Pico GP4 (pin 6) · S3 4
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
// Bağlantı (Röle):
//   VCC → ESP32 VIN · C3 5V · ESP8266 VIN · Pico VBUS (pin 40) · S3 5V
//   IN → ESP32 D26 · C3 7 · ESP8266 D0 · Pico GP15 (pin 20) · S3 15
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   Eğitimde ısıtıcı yerine 12 V bir lamba kullan: lamba yanınca "ısıtıcı çalışıyor" demektir.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/019-termostat
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define DHT_PINI 4              // D2
  #define ROLE_PINI 16            // D0
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define DHT_PINI 4              // 4
  #define ROLE_PINI 7             // 7
#elif defined(ARDUINO_ARCH_RP2040)
  #define DHT_PINI 4              // GP4 (pin 6)
  #define ROLE_PINI 15            // GP15 (pin 20)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define DHT_PINI 4              // 4
  #define ROLE_PINI 15            // 15
#else                            // ESP32 (WROOM)
  #define DHT_PINI 4              // D4
  #define ROLE_PINI 26            // D26
#endif

#define DHT_TURU DHT11                  // DHT22 kullanıyorsan: DHT22
const bool ROLE_TERS = true;            // Hazır röle modüllerinin çoğu LOW ile çeker
const float FARK = 0.5;                 // Hedefin bu kadar altında açar, üstünde kapatır

#include <DHT.h>

MakerHex mh;
DHT dht(DHT_PINI, DHT_TURU);
float hedef = 22;
bool termostatAcik = true;
bool isitici = false;
unsigned long sonOkuma = 0;

void isiticiYaz(bool ac) {
  if (ac == isitici) return;
  isitici = ac;
  digitalWrite(ROLE_PINI, (ac != ROLE_TERS) ? HIGH : LOW);
  mh.set("isitici", ac);
  mh.sendNow();
}

void hedefKomut(const char* anahtar, const char* metin, float sayi) {
  if (!isnan(sayi)) hedef = sayi;
}

void termostatKomut(const char* anahtar, const char* metin, float sayi) {
  if (isnan(sayi)) return;
  termostatAcik = sayi != 0;
  mh.set("termostat", termostatAcik);
  if (!termostatAcik) isiticiYaz(false);
}

void guvenliDurum() {
  isitici = false;
  digitalWrite(ROLE_PINI, ROLE_TERS ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(ROLE_PINI, OUTPUT);
  guvenliDurum();
  dht.begin();
  mh.setExample("019-termostat");
  mh.sensor("sicaklik", "Sıcaklık", "°C", 1, 0, 40);
  mh.slider("hedef", "Hedef sıcaklık", 10, 35, hedefKomut, "°C");
  mh.toggle("termostat", "Termostat", termostatKomut, "Açık", "Kapalı");
  mh.status("isitici", "Isıtıcı", "Çalışıyor", "Durdu");
  mh.onSafeState(guvenliDurum);
  mh.begin();
  mh.set("hedef", hedef, 1);
  mh.set("termostat", termostatAcik);
  mh.set("isitici", false);
}

void loop() {
  mh.loop();
  if (millis() - sonOkuma < 2000) return;
  sonOkuma = millis();
  float t = dht.readTemperature();
  if (isnan(t)) { isiticiYaz(false); return; }      // Sensör yoksa güvenli tarafta kal
  mh.set("sicaklik", t, 1);
  if (!termostatAcik || !mh.connected()) { isiticiYaz(false); return; }
  if (t < hedef - FARK) isiticiYaz(true);
  else if (t > hedef + FARK) isiticiYaz(false);
}
