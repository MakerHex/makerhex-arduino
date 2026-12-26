// MakerHex — 009: AM2301 ile dış ortam sıcaklığı ve nemi
// Kablolu AM2301 (DHT21) sensörüyle sıcaklık ve nem.
// Ek kütüphane: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor"
//
// Bağlantı (AM2301 (DHT21)):
//   Kırmızı (VCC) → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   Sarı (DATA) → ESP32 D4 · C3 4 · ESP8266 D2 · Pico GP4 (pin 6) · S3 4
//   Siyah (GND) → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   Kablo renkleri üreticiye göre değişebilir; sensörün etiketine bak.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/009-am2301-dis-ortam
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define SENSOR_PINI 4           // D2
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define SENSOR_PINI 4           // 4
#elif defined(ARDUINO_ARCH_RP2040)
  #define SENSOR_PINI 4           // GP4 (pin 6)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define SENSOR_PINI 4           // 4
#else                            // ESP32 (WROOM)
  #define SENSOR_PINI 4           // D4
#endif

#include <DHT.h>

MakerHex mh;
DHT dht(SENSOR_PINI, DHT21);           // AM2301 = DHT21
unsigned long sonOkuma = 0;

void setup() {
  Serial.begin(115200);
  dht.begin();
  mh.setExample("009-am2301-dis-ortam");
  mh.sensor("sicaklik", "Sıcaklık", "°C", 1, -20, 50);
  mh.sensor("nem", "Nem", "%", 0, 0, 100);
  mh.begin();
}

void loop() {
  mh.loop();
  if (millis() - sonOkuma >= 2500) {   // AM2301 en fazla 2 sn'de bir okunur
    sonOkuma = millis();
    mh.set("sicaklik", dht.readTemperature(), 1);   // Okunamazsa (NaN) gönderilmez
    mh.set("nem", dht.readHumidity(), 0);
  }
}
