// MakerHex — Ekstra: Bilgileri koda yazarak bağlanma (ayrıntılı yol)
// Eşleştirme kodu yerine bilgileri doğrudan koda yazmak isteyenler için.
// Bilgiler: Panelde cihazı "Gelişmiş" sekmesiyle oluştur → cihaz sayfasındaki "MQTT bağlantı bilgileri".
// Bu yolda değişkenleri panelde kendin tanımlayabilir ya da cihazda "otomatik değişken" açık bırakabilirsin.
// UYARI: Bu dosyayı paylaşırken (video, forum, yapay zeka) şifreleri sil.
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

// ---- Kendi bilgilerinle değiştir ----
const char* WIFI_ADI       = "WIFI_ADIN";
const char* WIFI_SIFRE     = "WIFI_SIFREN";
const char* MQTT_KULLANICI = "PANELDEKI_KULLANICI_ADI";
const char* MQTT_SIFRE     = "PANELDEKI_SIFRE";
const char* TOPIC_ONEKI    = "PANELDEKI_TOPIC_ONEKI";
// -------------------------------------

MakerHex mh;

void setup() {
  Serial.begin(115200);
  mh.setInterval(30);                     // Paketine göre: Ücretsiz 30, Maker 5, Pro 1
  mh.sensor("calisma_suresi", "Çalışma süresi", "sn", 0);
  mh.begin(WIFI_ADI, WIFI_SIFRE, MQTT_KULLANICI, MQTT_SIFRE, TOPIC_ONEKI);
}

void loop() {
  mh.loop();
  mh.set("calisma_suresi", millis() / 1000UL);
}
