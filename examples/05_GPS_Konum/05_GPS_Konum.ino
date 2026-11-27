// MakerHex — 05: GPS ile konum (harita bileşeni)
// Yalnız ESP32. Bağlantı: GPS (NEO-6M) TX → GPIO 16, RX → GPIO 17, VCC → 3V3/5V (modüle göre), GND → GND
// Ek kütüphane: "TinyGPSPlus" (Mikal Hart)
// GPS ilk konumu açık havada birkaç dakikada bulur; bulana kadar konum gönderilmez.
//
// Panelde: Cihaz → Konum → "Cihazdan gelen konum": enlem ve boylam değişkenlerini seç.
// Değişkenler: enlem · boylam · uydu_sayisi · hiz (km/sa)
// Bir araç veya kişinin taşıdığı cihazın konumu kişisel veri olabilir; ilgilileri bilgilendir.
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#if !defined(ESP32)
  #error "Bu ornek yalniz ESP32 icindir."
#endif

#include <MakerHex.h>
#include <TinyGPSPlus.h>

const char* WIFI_ADI       = "WIFI_ADIN";
const char* WIFI_SIFRE     = "WIFI_SIFREN";
const char* MQTT_KULLANICI = "PANELDEKI_KULLANICI_ADI";
const char* MQTT_SIFRE     = "PANELDEKI_SIFRE";
const char* TOPIC_ONEKI    = "PANELDEKI_TOPIC_ONEKI";

MakerHex mh;
TinyGPSPlus gps;
HardwareSerial gpsSeri(2);

void setup() {
  Serial.begin(115200);
  gpsSeri.begin(9600, SERIAL_8N1, 16, 17);
  mh.setInterval(30);
  mh.begin(WIFI_ADI, WIFI_SIFRE, MQTT_KULLANICI, MQTT_SIFRE, TOPIC_ONEKI);
}

void loop() {
  mh.loop();

  while (gpsSeri.available()) gps.encode(gpsSeri.read());

  if (gps.location.isValid() && gps.location.age() < 5000) {
    mh.location(gps.location.lat(), gps.location.lng());
    mh.set("hiz", gps.speed.kmph(), 1);
  } else {
    mh.location(0, 0);   // Geçersiz: konum gönderilmez
  }
  if (gps.satellites.isValid()) mh.set("uydu_sayisi", (int)gps.satellites.value());
}
