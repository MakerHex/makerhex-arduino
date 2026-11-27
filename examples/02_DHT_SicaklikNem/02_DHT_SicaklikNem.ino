// MakerHex — 02: DHT11 / DHT22 ile sıcaklık ve nem
// Bağlantı: DHT VCC → 3V3, DATA → GPIO 4, GND → GND (modülde direnç yoksa DATA–VCC arasına 10 kΩ)
// Ek kütüphane: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor"
//
// Panelde değişkenler: sicaklik (°C)  ·  nem (%)
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>
#include <DHT.h>

const char* WIFI_ADI       = "WIFI_ADIN";
const char* WIFI_SIFRE     = "WIFI_SIFREN";
const char* MQTT_KULLANICI = "PANELDEKI_KULLANICI_ADI";
const char* MQTT_SIFRE     = "PANELDEKI_SIFRE";
const char* TOPIC_ONEKI    = "PANELDEKI_TOPIC_ONEKI";

#define DHT_PINI 4
#define DHT_TURU DHT11            // DHT22 kullanıyorsan: DHT22

MakerHex mh;
DHT dht(DHT_PINI, DHT_TURU);
unsigned long sonOkuma = 0;

void setup() {
  Serial.begin(115200);
  dht.begin();
  mh.setInterval(30);             // Paketine göre: Ücretsiz 30, Maker 5, Pro 1
  mh.begin(WIFI_ADI, WIFI_SIFRE, MQTT_KULLANICI, MQTT_SIFRE, TOPIC_ONEKI);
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
