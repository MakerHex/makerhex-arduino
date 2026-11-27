// MakerHex — 01: İlk bağlantı
// Kartın açık kaldığı süreyi gönderir, karttaki LED'i panelden yakıp söndürür.
// Sensör gerekmez; sadece kart ve USB kablosu.
//
// Panelde: Cihazlar → Yeni cihaz → değişkenler:
//   calisma_suresi (sayı, yazılamaz)  ·  led (aç/kapa, yazılabilir)  ·  led_durum (aç/kapa, yazılamaz)
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

// ---- Kendi bilgilerinle değiştir (MakerHex panelinde cihaz sayfasında) ----
const char* WIFI_ADI     = "WIFI_ADIN";
const char* WIFI_SIFRE   = "WIFI_SIFREN";
const char* MQTT_KULLANICI = "PANELDEKI_KULLANICI_ADI";
const char* MQTT_SIFRE   = "PANELDEKI_SIFRE";
const char* TOPIC_ONEKI  = "PANELDEKI_TOPIC_ONEKI";
// --------------------------------------------------------------------------

#if defined(ESP8266)
  const uint8_t LED_PINI = LED_BUILTIN;              // ESP8266'da dahili LED ters çalışır
  const MakerHexRelay LED_YONU = MH_ACTIVE_LOW;
#else
  const uint8_t LED_PINI = 2;                        // Çoğu ESP32 kartında dahili LED
  const MakerHexRelay LED_YONU = MH_ACTIVE_HIGH;
#endif

MakerHex mh;

void setup() {
  Serial.begin(115200);
  mh.setInterval(30);                                // Paketine göre: Ücretsiz 30, Maker 5, Pro 1
  mh.output("led", LED_PINI, LED_YONU, "led_durum"); // Panelden aç/kapa
  mh.begin(WIFI_ADI, WIFI_SIFRE, MQTT_KULLANICI, MQTT_SIFRE, TOPIC_ONEKI);
}

void loop() {
  mh.loop();                                         // Her turda çağır
  mh.set("calisma_suresi", millis() / 1000UL);       // Saniye cinsinden
}
