// MakerHex — 008: DHT11 / DHT22 ile sıcaklık ve nem
// Bağlantı: DHT VCC → 3V3, DATA → GPIO 4 (ESP8266'da D2, ESP32-S3'te 2), GND → GND
//           (4 bacaklı çıplak sensörde DATA–VCC arasına 10 kΩ direnç)
// Ek kütüphane: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor"
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle.
//   2) Bilgisayarda Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>
#include <DHT.h>

#if defined(CONFIG_IDF_TARGET_ESP32S3)
  #define DHT_PINI 2              // Zapikko taşıyıcı kartta 4 dokunma soketine ayrılmış
#else
  #define DHT_PINI 4
#endif
#define DHT_TURU DHT11            // DHT22 kullanıyorsan: DHT22

MakerHex mh;
DHT dht(DHT_PINI, DHT_TURU);
unsigned long sonOkuma = 0;

void setup() {
  Serial.begin(115200);
  dht.begin();
  mh.setExample("008-dht11-sicaklik-nem");
  mh.sensor("sicaklik", "Sıcaklık", "°C", 1, 0, 50);
  mh.sensor("nem", "Nem", "%", 0, 0, 100);
  mh.begin();
}

void loop() {
  mh.loop();
  // DHT sensörü en fazla 2 saniyede bir okunabilir
  if (millis() - sonOkuma >= 2000) {
    sonOkuma = millis();
    mh.set("sicaklik", dht.readTemperature(), 1);   // Okunamazsa (NaN) gönderilmez
    mh.set("nem", dht.readHumidity(), 0);
  }
}
