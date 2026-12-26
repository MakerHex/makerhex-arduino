// MakerHex — 006: Kapı ya da pencere açık mı?
// Reed anahtar ya da switch ile kapının açık olup olmadığını izler.
//
// Bağlantı (Anahtar / reed):
//   1. bacak → ESP32 D27 · C3 3 · ESP8266 D5 · Pico GP14 (pin 19) · S3 5
//   2. bacak → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   Anahtarın iki bacağının sırası önemli değil.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/006-kapi-pencere-sensoru
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define KAPI_PINI 14            // D5
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define KAPI_PINI 3             // 3
#elif defined(ARDUINO_ARCH_RP2040)
  #define KAPI_PINI 14            // GP14 (pin 19)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define KAPI_PINI 5             // 5
#else                            // ESP32 (WROOM)
  #define KAPI_PINI 27            // D27
#endif

// Reed anahtar mıknatıs yanındayken (kapı kapalı) kapanır, pin LOW olur.
// Kapı açılınca anahtar açılır, iç pull-up ile pin HIGH olur.
const int ACIKKEN = HIGH;

MakerHex mh;
bool acik = false;
unsigned long sonDegisim = 0;
long acilmaSayisi = 0;

void sifirla(const char* anahtar, const char* metin, float sayi) {
  if (sayi != 1) return;
  acilmaSayisi = 0;
  mh.set("acilma_sayisi", acilmaSayisi);
  mh.sendNow();
}

void setup() {
  Serial.begin(115200);
  pinMode(KAPI_PINI, INPUT_PULLUP);
  acik = digitalRead(KAPI_PINI) == ACIKKEN;
  mh.setExample("006-kapi-pencere-sensoru");
  mh.status("kapi", "Kapı", "Açık", "Kapalı");
  mh.sensor("acilma_sayisi", "Açılma sayısı", nullptr, 0);
  mh.button("sifirla", "Sayacı sıfırla", sifirla);
  mh.begin();
  mh.set("kapi", acik);
  mh.set("acilma_sayisi", acilmaSayisi);
}

void loop() {
  mh.loop();
  bool simdi = digitalRead(KAPI_PINI) == ACIKKEN;
  if (simdi != acik && millis() - sonDegisim >= 50) {
    sonDegisim = millis();
    acik = simdi;
    mh.set("kapi", acik);
    if (acik) {
      acilmaSayisi++;
      mh.set("acilma_sayisi", acilmaSayisi);
    }
    mh.sendNow();
  }
}
