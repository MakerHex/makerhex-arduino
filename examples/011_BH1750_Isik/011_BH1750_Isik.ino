// MakerHex — 011: BH1750 ile ışık şiddeti (lüks)
// BH1750 ile ışık şiddeti (lüks). I2C: kartın varsayılan SDA ve SCL pinleri.
// Ek kütüphane: "BH1750" (Christopher Laws)
//
// Bağlantı (BH1750):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
//   ADDR pini boş kalır.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/011-bh1750-isik-siddeti
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

#include <Wire.h>
#include <BH1750.h>

MakerHex mh;
BH1750 isikOlcer;
bool sensorHazir = false;
unsigned long sonOkuma = 0;

const char* isikDurumu(float lux) {
  if (lux < 10) return "Karanlık";
  if (lux < 200) return "Loş";
  if (lux < 1000) return "Aydınlık";
  return "Çok parlak";
}

void setup() {
  Serial.begin(115200);
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  Wire.begin();
  sensorHazir = isikOlcer.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);
  if (!sensorHazir) Serial.println("BH1750 bulunamadı: SDA, SCL ve 3V3 bağlantısını kontrol et.");
  mh.setExample("011-bh1750-isik-siddeti");
  mh.sensor("isik", "Işık", "lx", 0, 0, 2000);
  mh.info("isik_durumu", "Işık durumu");
  mh.begin();
}

void loop() {
  mh.loop();
  if (sensorHazir && millis() - sonOkuma >= 1000) {
    sonOkuma = millis();
    float lux = isikOlcer.readLightLevel();
    if (lux >= 0) {                    // Hata olursa negatif döner
      mh.set("isik", lux, 0);
      mh.set("isik_durumu", isikDurumu(lux));
    }
  }
}
