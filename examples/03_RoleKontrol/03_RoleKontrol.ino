// MakerHex — 03: Telefondan röle kontrolü (lamba, fan)
// Bağlantı: Röle VCC → 5V (VIN), IN → ROLE_PINI (aşağıdaki tablo), GND → GND
// Röle açılışta ve WiFi/MakerHex bağlantısı koptuğu anda kendiliğinden kapanır.
// Eğitimde 5–12 V lamba veya LED şerit kullan. 230 V bağlantıyı yalnız yetkili kişi yapmalı.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle.
//   2) Bilgisayarda Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define ROLE_PINI 5             // D1
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define ROLE_PINI 4
#elif defined(ARDUINO_ARCH_RP2040)
  #define ROLE_PINI 15
#else
  #define ROLE_PINI 26
#endif

MakerHex mh;

void setup() {
  Serial.begin(115200);
  mh.setExample("016-role-ile-lamba");
  // Hazır röle modüllerinin çoğu LOW ile çeker. Röle ters çalışıyorsa MH_ACTIVE_HIGH yap.
  mh.output("role", ROLE_PINI, MH_ACTIVE_LOW, "role_durum", "Lamba");
  mh.begin();
}

void loop() {
  mh.loop();
}
