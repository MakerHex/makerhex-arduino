// MakerHex — 04: Toprak nemi ve sulama pompası
// Bağlantı: Kapasitif toprak nem sensörü AOUT → GPIO 34 (ESP32) / A0 (ESP8266), VCC → 3V3, GND → GND
//           Pompa rölesi IN → GPIO 26 (pompa kendi adaptöründen beslenir, GND ortak)
// Otomatik sulamayı MakerHex panelindeki Otomasyonlar bölümünden kurabilirsin
// (ör. "toprak_nemi < 30 ise pompa = 1, 10 sn bekle, pompa = 0").
//
// Panelde değişkenler: toprak_nemi (%)  ·  pompa (aç/kapa, yazılabilir)  ·  pompa_durum (aç/kapa)
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

const char* WIFI_ADI       = "WIFI_ADIN";
const char* WIFI_SIFRE     = "WIFI_SIFREN";
const char* MQTT_KULLANICI = "PANELDEKI_KULLANICI_ADI";
const char* MQTT_SIFRE     = "PANELDEKI_SIFRE";
const char* TOPIC_ONEKI    = "PANELDEKI_TOPIC_ONEKI";

#if defined(ESP8266)
  #define SENSOR_PINI A0
  const int TAM_ARALIK = 1023;
#else
  #define SENSOR_PINI 34
  const int TAM_ARALIK = 4095;
#endif
#define POMPA_PINI 26

// Kalibrasyon: sensör havadayken ve suyun içindeyken seri porttaki ham değeri buraya yaz.
int HAVADA = TAM_ARALIK;       // kuru
int SUDA   = TAM_ARALIK * 4 / 10;  // ıslak

MakerHex mh;
unsigned long sonOkuma = 0;

void setup() {
  Serial.begin(115200);
  mh.setInterval(30);
  mh.output("pompa", POMPA_PINI, MH_ACTIVE_LOW, "pompa_durum");
  mh.begin(WIFI_ADI, WIFI_SIFRE, MQTT_KULLANICI, MQTT_SIFRE, TOPIC_ONEKI);
}

void loop() {
  mh.loop();

  if (millis() - sonOkuma >= 1000) {
    sonOkuma = millis();
    int ham = analogRead(SENSOR_PINI);
    int yuzde = map(ham, HAVADA, SUDA, 0, 100);   // kuru → 0, ıslak → 100
    yuzde = constrain(yuzde, 0, 100);
    mh.set("toprak_nemi", yuzde);
  }
}
