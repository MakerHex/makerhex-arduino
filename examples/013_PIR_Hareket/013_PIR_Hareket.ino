// MakerHex — 013: PIR ile hareket algılama
// HC-SR501 PIR sensörüyle hareket algılama.
//
// Bağlantı (PIR (HC-SR501)):
//   VCC → ESP32 VIN · C3 5V · ESP8266 VIN · Pico VBUS (pin 40) · S3 5V
//   OUT → ESP32 D27 · C3 3 · ESP8266 D5 · Pico GP14 (pin 19) · S3 5
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   HC-SR501 5 V ile çalışır, çıkışı 3,3 V'tur; kart için güvenlidir.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/013-pir-hareket-dedektoru
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define PIR_PINI 14             // D5
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define PIR_PINI 3              // 3
#elif defined(ARDUINO_ARCH_RP2040)
  #define PIR_PINI 14             // GP14 (pin 19)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define PIR_PINI 5              // 5
#else                            // ESP32 (WROOM)
  #define PIR_PINI 27             // D27
#endif

MakerHex mh;
bool hareket = false;
long hareketSayisi = 0;

void sifirla(const char* anahtar, const char* metin, float sayi) {
  if (sayi != 1) return;
  hareketSayisi = 0;
  mh.set("hareket_sayisi", hareketSayisi);
  mh.sendNow();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PINI, INPUT);
  Serial.println("PIR kendini ayarlıyor, 30-60 sn bekle.");
  mh.setExample("013-pir-hareket-dedektoru");
  mh.status("hareket", "Hareket", "Var", "Yok");
  mh.sensor("hareket_sayisi", "Hareket sayısı", nullptr, 0);
  mh.button("sifirla", "Sayacı sıfırla", sifirla);
  mh.begin();
  mh.set("hareket", false);
  mh.set("hareket_sayisi", hareketSayisi);
}

void loop() {
  mh.loop();
  bool simdi = digitalRead(PIR_PINI) == HIGH;
  if (simdi != hareket) {
    hareket = simdi;
    mh.set("hareket", hareket);
    if (hareket) {
      hareketSayisi++;
      mh.set("hareket_sayisi", hareketSayisi);
    }
    mh.sendNow();                       // Hareketi beklemeden gönder
  }
}
