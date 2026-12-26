// MakerHex — 016: Röle ile lamba (düşük gerilim)
// Panelden röle ile düşük gerilim lamba (5–12 V) kontrolü.
// Röle açılışta ve Wi-Fi/MakerHex bağlantısı koptuğu anda kendiliğinden kapanır.
//
// Bağlantı (1 kanallı röle modülü):
//   VCC → ESP32 VIN · C3 5V · ESP8266 VIN · Pico VBUS (pin 40) · S3 5V
//   IN → ESP32 D26 · C3 7 · ESP8266 D0 · Pico GP15 (pin 20) · S3 15
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   Lamba devresi rölenin vida klemensine bağlanır: adaptörün + ucu COM'a, lambanın + ucu NO'ya; adaptörün − ucu doğrudan lambaya.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/016-role-ile-lamba
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define ROLE_PINI 16            // D0
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define ROLE_PINI 7             // 7
#elif defined(ARDUINO_ARCH_RP2040)
  #define ROLE_PINI 15            // GP15 (pin 20)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define ROLE_PINI 15            // 15
#else                            // ESP32 (WROOM)
  #define ROLE_PINI 26            // D26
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
