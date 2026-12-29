// MakerHex — 020: Otomatik gece lambası
// BH1750 + PIR + röle: karanlıkta hareket olunca lamba belirli süre yanar.
// Ek kütüphane: "BH1750" (Christopher Laws)
//
// Bağlantı (BH1750):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
// Bağlantı (PIR):
//   VCC → ESP32 VIN · C3 5V · ESP8266 VIN · Pico VBUS (pin 40) · S3 5V
//   OUT → ESP32 D27 · C3 3 · ESP8266 D5 · Pico GP14 (pin 19) · S3 9
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
// Bağlantı (Röle):
//   VCC → ESP32 VIN · C3 5V · ESP8266 VIN · Pico VBUS (pin 40) · S3 5V
//   IN → ESP32 D26 · C3 7 · ESP8266 D0 · Pico GP15 (pin 20) · S3 10
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   GND ve 5 V hatlarını bir breadboard üstünde çoğaltabilirsin.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/020-otomatik-gece-lambasi
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define PIR_PINI 14             // D5
  #define ROLE_PINI 16            // D0
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define PIR_PINI 3              // 3
  #define ROLE_PINI 7             // 7
#elif defined(ARDUINO_ARCH_RP2040)
  #define PIR_PINI 14             // GP14 (pin 19)
  #define ROLE_PINI 15            // GP15 (pin 20)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define PIR_PINI 9              // 9
  #define ROLE_PINI 10            // 10
#else                            // ESP32 (WROOM)
  #define PIR_PINI 27             // D27
  #define ROLE_PINI 26            // D26
#endif
// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

const bool ROLE_TERS = true;            // Hazır röle modüllerinin çoğu LOW ile çeker

#include <Wire.h>
#include <BH1750.h>

MakerHex mh;
BH1750 isikOlcer;
bool sensorHazir = false;
bool otomatik = true;
bool lamba = false;
bool hareket = false;
float esik = 30;                        // lüks
int sureSn = 60;
float lux = 1000;
unsigned long sonHareket = 0, sonOkuma = 0;

void lambaYaz(bool ac) {
  if (ac == lamba) return;
  lamba = ac;
  digitalWrite(ROLE_PINI, (ac != ROLE_TERS) ? HIGH : LOW);
  mh.set("lamba_durum", ac);
  mh.set("lamba", ac);
  mh.sendNow();
}

void otomatikKomut(const char* a, const char* m, float s) { if (!isnan(s)) { otomatik = s != 0; mh.set("otomatik", otomatik); if (otomatik) lambaYaz(false); } }
void lambaKomut(const char* a, const char* m, float s)    { if (!isnan(s) && !otomatik) lambaYaz(s != 0); }
void esikKomut(const char* a, const char* m, float s)     { if (!isnan(s)) esik = s; }
void sureKomut(const char* a, const char* m, float s)     { if (!isnan(s)) sureSn = (int)s; }
void guvenliDurum() { lamba = false; digitalWrite(ROLE_PINI, ROLE_TERS ? HIGH : LOW); }

void setup() {
  Serial.begin(115200);
  pinMode(ROLE_PINI, OUTPUT);
  pinMode(PIR_PINI, INPUT);
  guvenliDurum();
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  Wire.begin();
  sensorHazir = isikOlcer.begin();
  if (!sensorHazir) Serial.println("BH1750 bulunamadı: SDA, SCL ve 3V3 bağlantısını kontrol et.");
  mh.setExample("020-otomatik-gece-lambasi");
  mh.sensor("isik", "Işık", "lx", 0, 0, 1000);
  mh.status("hareket", "Hareket", "Var", "Yok");
  mh.status("lamba_durum", "Lamba", "Yanık", "Sönük");
  mh.toggle("otomatik", "Otomatik mod", otomatikKomut, "Açık", "Kapalı");
  mh.toggle("lamba", "Elle lamba (otomatik kapalıyken)", lambaKomut, "Yanık", "Sönük");
  mh.slider("esik", "Karanlık eşiği", 5, 500, esikKomut, "lx");
  mh.slider("sure", "Yanma süresi", 10, 300, sureKomut, "sn");
  mh.onSafeState(guvenliDurum);
  mh.begin();
  mh.set("lamba_durum", false);
  mh.set("lamba", false);
  mh.set("otomatik", otomatik);
  mh.set("esik", esik, 0);
  mh.set("sure", sureSn);
}

void loop() {
  mh.loop();
  bool simdi = digitalRead(PIR_PINI) == HIGH;
  if (simdi != hareket) {
    hareket = simdi;
    mh.set("hareket", hareket);
    mh.sendNow();
  }
  if (sensorHazir && millis() - sonOkuma >= 1000) {
    sonOkuma = millis();
    float l = isikOlcer.readLightLevel();
    if (l >= 0) { lux = l; mh.set("isik", lux, 0); }
  }
  if (!otomatik) return;
  if (hareket && (lux < esik || lamba)) {        // Lamba yanarken ışık artsa da süre uzar
    sonHareket = millis();
    lambaYaz(true);
  }
  if (lamba && millis() - sonHareket >= (unsigned long)sureSn * 1000UL) lambaYaz(false);
}
