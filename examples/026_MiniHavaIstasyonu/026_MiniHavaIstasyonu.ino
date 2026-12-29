// MakerHex — 026: Mini hava istasyonu
// AM2301 + BH1750 + OLED: mini hava istasyonu.
// Ek kütüphane: "DHT sensor library" + "Adafruit Unified Sensor" + "BH1750" + "Adafruit SSD1306" + "Adafruit GFX Library"
//
// Bağlantı (AM2301):
//   Kırmızı (VCC) → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   Sarı (DATA) → ESP32 D4 · C3 4 · ESP8266 D5 · Pico GP14 (pin 19) · S3 2
//   Siyah (GND) → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
// Bağlantı (BH1750):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
// Bağlantı (OLED):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
//   BH1750 ile OLED aynı SDA/SCL hattına bağlanır; breadboard üstünde çoğalt.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/026-mini-hava-istasyonu
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define DHT_PINI 14             // D5
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define DHT_PINI 4              // 4
#elif defined(ARDUINO_ARCH_RP2040)
  #define DHT_PINI 14             // GP14 (pin 19)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define DHT_PINI 2              // 2
#else                            // ESP32 (WROOM)
  #define DHT_PINI 4              // D4
#endif
// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

#include <Wire.h>
#include <DHT.h>
#include <BH1750.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

MakerHex mh;
DHT dht(DHT_PINI, DHT21);
BH1750 isikOlcer;
Adafruit_SSD1306 ekran(128, 64, &Wire, -1);
bool isikVar = false, ekranVar = false;
float enDusuk = NAN, enYuksek = NAN;
unsigned long sonOkuma = 0;

float ciyNoktasi(float t, float h) {          // Magnus formülü
  float g = log(h / 100.0) + 17.62 * t / (243.12 + t);
  return 243.12 * g / (17.62 - g);
}

const char* gunDurumu(float lx) {
  if (lx < 10) return "Gece";
  if (lx < 2000) return "Bulutlu";
  return "Güneşli";
}

void sifirlaKomut(const char* a, const char* m, float s) {
  if (s != 1) return;
  enDusuk = enYuksek = NAN;
}

void setup() {
  Serial.begin(115200);
  dht.begin();
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  Wire.begin();
  isikVar = isikOlcer.begin();
  ekranVar = ekran.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!isikVar) Serial.println("BH1750 bulunamadı: SDA/SCL'yi kontrol et.");
  if (!ekranVar) Serial.println("OLED bulunamadı: SDA/SCL'yi kontrol et.");
  mh.setExample("026-mini-hava-istasyonu");
  mh.sensor("sicaklik", "Sıcaklık", "°C", 1, -20, 50);
  mh.sensor("nem", "Nem", "%", 0, 0, 100);
  mh.sensor("isik", "Işık", "lx", 0, 0, 50000);
  mh.sensor("hissedilen", "Hissedilen", "°C", 1, -20, 55);
  mh.sensor("ciy", "Çiy noktası", "°C", 1, -20, 40);
  mh.info("gun", "Gün durumu");
  mh.sensor("en_dusuk", "En düşük", "°C", 1, -20, 50);
  mh.sensor("en_yuksek", "En yüksek", "°C", 1, -20, 50);
  mh.button("sifirla", "En düşük/en yükseği sıfırla", sifirlaKomut);
  mh.begin();
}

void loop() {
  mh.loop();
  if (millis() - sonOkuma < 3000) return;
  sonOkuma = millis();
  float t = dht.readTemperature(), h = dht.readHumidity();
  float lx = isikVar ? isikOlcer.readLightLevel() : -1;
  char satir[24];
  if (ekranVar) { ekran.clearDisplay(); ekran.setTextColor(SSD1306_WHITE); }
  if (!isnan(t) && !isnan(h)) {
    float hi = dht.computeHeatIndex(t, h, false);
    float cn = ciyNoktasi(t, h);
    if (isnan(enDusuk) || t < enDusuk) enDusuk = t;
    if (isnan(enYuksek) || t > enYuksek) enYuksek = t;
    mh.set("sicaklik", t, 1); mh.set("nem", h, 0);
    mh.set("hissedilen", hi, 1); mh.set("ciy", cn, 1);
    mh.set("en_dusuk", enDusuk, 1); mh.set("en_yuksek", enYuksek, 1);
    if (ekranVar) {
      ekran.setTextSize(3); ekran.setCursor(0, 0);
      snprintf(satir, sizeof(satir), "%.1fC", t); ekran.print(satir);
      ekran.setTextSize(1); ekran.setCursor(0, 30);
      snprintf(satir, sizeof(satir), "Nem %%%d  Cig %.0fC", (int)h, cn); ekran.print(satir);
      ekran.setCursor(0, 42);
      snprintf(satir, sizeof(satir), "Min %.0f  Max %.0f", enDusuk, enYuksek); ekran.print(satir);
    }
  }
  if (lx >= 0) {
    mh.set("isik", lx, 0);
    mh.set("gun", gunDurumu(lx));
    if (ekranVar) { ekran.setCursor(0, 54); snprintf(satir, sizeof(satir), "Isik %ld lx", (long)lx); ekran.print(satir); }
  }
  if (ekranVar) ekran.display();
}
