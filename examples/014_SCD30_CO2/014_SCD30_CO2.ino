// MakerHex — 014: SCD30 ile CO₂ ve hava kalitesi
// SCD30 ile CO₂ (ppm), sıcaklık ve nem.
// Ek kütüphane: "SparkFun SCD30 Arduino Library"
//
// Bağlantı (SCD30):
//   VIN → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
//   SCD30'u 3,3 V'a bağla; 5 V'a bağlarsan SDA/SCL hatları 5 V'a çekilebilir.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/014-scd30-co2-hava-kalitesi
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

#include <Wire.h>
#include <SparkFun_SCD30_Arduino_Library.h>

MakerHex mh;
SCD30 co2Sensor;
bool sensorHazir = false;

const char* havaDurumu(int ppm) {
  if (ppm < 800) return "İyi";
  if (ppm < 1200) return "Orta";
  if (ppm < 2000) return "Kötü";
  return "Çok kötü";
}

void setup() {
  Serial.begin(115200);
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  Wire.begin();
#if defined(ESP8266)
  Wire.setClockStretchLimit(200000);   // SCD30 I2C hattını uzun tutar
#endif
  sensorHazir = co2Sensor.begin();
  if (!sensorHazir) Serial.println("SCD30 bulunamadı: SDA, SCL ve 3V3 bağlantısını kontrol et.");
  mh.setExample("014-scd30-co2-hava-kalitesi");
  mh.sensor("co2", "CO₂", "ppm", 0, 400, 2000);
  mh.info("hava_durumu", "Hava durumu");
  mh.sensor("sicaklik", "Sıcaklık", "°C", 1, 0, 50);
  mh.sensor("nem", "Nem", "%", 0, 0, 100);
  mh.begin();
}

void loop() {
  mh.loop();
  if (sensorHazir && co2Sensor.dataAvailable()) {   // Sensör 2 saniyede bir yeni ölçüm verir
    int ppm = co2Sensor.getCO2();
    if (ppm > 0) {
      mh.set("co2", ppm);
      mh.set("hava_durumu", havaDurumu(ppm));
    }
    mh.set("sicaklik", co2Sensor.getTemperature(), 1);
    mh.set("nem", co2Sensor.getHumidity(), 0);
  }
}
