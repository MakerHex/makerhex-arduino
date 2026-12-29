// MakerHex — 027: Sınıf için CO₂ trafik lambası
// SCD30 + 3 LED + buzzer: CO₂ trafik lambası.
// Ek kütüphane: "SparkFun SCD30 Arduino Library"
//
// Bağlantı (SCD30):
//   VIN → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
// Bağlantı (LED'ler):
//   Yeşil → ESP32 D25 · C3 5 · ESP8266 D6 · Pico GP16 (pin 21) · S3 8
//   Sarı → ESP32 D26 · C3 7 · ESP8266 D0 · Pico GP15 (pin 20) · S3 10
//   Kırmızı → ESP32 D27 · C3 3 · ESP8266 D5 · Pico GP14 (pin 19) · S3 9
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
// Bağlantı (Buzzer):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   I/O → ESP32 D32 · C3 6 · ESP8266 D8 · Pico GP17 (pin 22) · S3 7
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   LED'lerin uzun bacağı karttaki pine, kısa bacağı 220 Ω dirençle GND'ye. Hazır trafik lambası modülünde direnç vardır.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/027-co2-trafik-lambasi
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define YESIL_PINI 12           // D6
  #define SARI_PINI 16            // D0
  #define KIRMIZI_PINI 14         // D5
  #define BUZZER_PINI 15          // D8
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define YESIL_PINI 5            // 5
  #define SARI_PINI 7             // 7
  #define KIRMIZI_PINI 3          // 3
  #define BUZZER_PINI 6           // 6
#elif defined(ARDUINO_ARCH_RP2040)
  #define YESIL_PINI 16           // GP16 (pin 21)
  #define SARI_PINI 15            // GP15 (pin 20)
  #define KIRMIZI_PINI 14         // GP14 (pin 19)
  #define BUZZER_PINI 17          // GP17 (pin 22)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define YESIL_PINI 8            // 8
  #define SARI_PINI 10            // 10
  #define KIRMIZI_PINI 9          // 9
  #define BUZZER_PINI 7           // 7
#else                            // ESP32 (WROOM)
  #define YESIL_PINI 25           // D25
  #define SARI_PINI 26            // D26
  #define KIRMIZI_PINI 27         // D27
  #define BUZZER_PINI 32          // D32
#endif
// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

#include <Wire.h>
#include <SparkFun_SCD30_Arduino_Library.h>

MakerHex mh;
SCD30 co2Sensor;
bool sensorHazir = false;
int sariSinir = 1000, kirmiziSinir = 1400;
bool sesAcik = true;
int renk = -1;                          // 0 yeşil, 1 sarı, 2 kırmızı
int bipSayisi = 0;
unsigned long bipZamani = 0, sonHatirlatma = 0;
const char* RENK_ADI[] = {"Yeşil", "Sarı", "Kırmızı"};

void lambalar(int r) {
  digitalWrite(YESIL_PINI, r == 0);
  digitalWrite(SARI_PINI, r == 1);
  digitalWrite(KIRMIZI_PINI, r == 2);
}

void sariKomut(const char* a, const char* m, float s)    { if (!isnan(s)) sariSinir = (int)s; }
void kirmiziKomut(const char* a, const char* m, float s) { if (!isnan(s)) kirmiziSinir = (int)s; }
void sesKomut(const char* a, const char* m, float s)     { if (!isnan(s)) { sesAcik = s != 0; mh.set("ses", sesAcik); if (!sesAcik) bipSayisi = 0; } }

void setup() {
  Serial.begin(115200);
  pinMode(YESIL_PINI, OUTPUT); pinMode(SARI_PINI, OUTPUT); pinMode(KIRMIZI_PINI, OUTPUT); pinMode(BUZZER_PINI, OUTPUT);
  lambalar(-1); digitalWrite(BUZZER_PINI, LOW);
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  Wire.begin();
#if defined(ESP8266)
  Wire.setClockStretchLimit(200000);
#endif
  sensorHazir = co2Sensor.begin();
  if (!sensorHazir) Serial.println("SCD30 bulunamadı: SDA, SCL ve 3V3 bağlantısını kontrol et.");
  mh.setExample("027-co2-trafik-lambasi");
  mh.sensor("co2", "CO₂", "ppm", 0, 400, 2500);
  mh.info("isik", "Işık");
  mh.slider("sari_sinir", "Sarı sınır", 600, 1500, sariKomut, "ppm");
  mh.slider("kirmizi_sinir", "Kırmızı sınır", 800, 2500, kirmiziKomut, "ppm");
  mh.toggle("ses", "Sesli uyarı", sesKomut, "Açık", "Kapalı");
  mh.sensor("sicaklik", "Sıcaklık", "°C", 1, 0, 50);
  mh.sensor("nem", "Nem", "%", 0, 0, 100);
  mh.begin();
  mh.set("sari_sinir", sariSinir);
  mh.set("kirmizi_sinir", kirmiziSinir);
  mh.set("ses", sesAcik);
}

void loop() {
  mh.loop();
  // Buzzer: bipSayisi kadar 200 ms öt, 200 ms sus
  if (bipSayisi > 0 && millis() - bipZamani >= 200) {
    bipZamani = millis();
    bool calsin = !digitalRead(BUZZER_PINI);
    digitalWrite(BUZZER_PINI, calsin);
    if (!calsin) bipSayisi--;
  }
  if (!sensorHazir || !co2Sensor.dataAvailable()) return;
  int ppm = co2Sensor.getCO2();
  mh.set("sicaklik", co2Sensor.getTemperature(), 1);
  mh.set("nem", co2Sensor.getHumidity(), 0);
  if (ppm <= 0) return;
  mh.set("co2", ppm);
  int yeni = ppm >= kirmiziSinir ? 2 : (ppm >= sariSinir ? 1 : 0);
  if (yeni != renk) {
    if (yeni == 2 && sesAcik) { bipSayisi = 3; sonHatirlatma = millis(); }
    renk = yeni;
    lambalar(renk);
    mh.set("isik", RENK_ADI[renk]);
    mh.sendNow();
  } else if (renk == 2 && sesAcik && millis() - sonHatirlatma >= 600000UL) {
    bipSayisi = 1; sonHatirlatma = millis();      // 10 dakikada bir hatırlat
  }
}
