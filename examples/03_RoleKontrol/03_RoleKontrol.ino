// MakerHex — 03: Telefondan röle kontrolü (lamba, priz, fan)
// Bağlantı: Röle VCC → 5V (VIN), IN → GPIO 26, GND → GND
// Röle açılışta ve WiFi/MakerHex bağlantısı koptuğu anda kendiliğinden kapanır.
//
// Panelde değişkenler: role (aç/kapa, yazılabilir)  ·  role_durum (aç/kapa, yazılamaz)
// 230 V ile çalışıyorsan bağlantıyı yetkili birine yaptır.
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

const char* WIFI_ADI       = "WIFI_ADIN";
const char* WIFI_SIFRE     = "WIFI_SIFREN";
const char* MQTT_KULLANICI = "PANELDEKI_KULLANICI_ADI";
const char* MQTT_SIFRE     = "PANELDEKI_SIFRE";
const char* TOPIC_ONEKI    = "PANELDEKI_TOPIC_ONEKI";

#define ROLE_PINI 26

MakerHex mh;

void setup() {
  Serial.begin(115200);
  mh.setInterval(30);
  // Hazır röle modüllerinin çoğu LOW ile çeker. Röle ters çalışıyorsa MH_ACTIVE_HIGH yap.
  mh.output("role", ROLE_PINI, MH_ACTIVE_LOW, "role_durum");
  mh.begin(WIFI_ADI, WIFI_SIFRE, MQTT_KULLANICI, MQTT_SIFRE, TOPIC_ONEKI);
}

void loop() {
  mh.loop();
}
