// MakerHex — 004: Buton sayacı: kaç kez basıldı?
// Butona her basış sayılır ve panele hemen gönderilir.
//
// Bağlantı (Buton modülü):
//   S (sinyal) → ESP32 D27 · C3 3 · ESP8266 D5 · Pico GP14 (pin 19) · S3 5
//   VCC (+) → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND (−) → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   Modül yerine düz bir düğme de olur: bir bacağı sinyal pinine, diğeri GND'ye. VCC gerekmez.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/004-buton-sayaci
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define BUTON_PINI 14           // D5
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define BUTON_PINI 3            // 3
#elif defined(ARDUINO_ARCH_RP2040)
  #define BUTON_PINI 14           // GP14 (pin 19)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define BUTON_PINI 5            // 5
#else                            // ESP32 (WROOM)
  #define BUTON_PINI 27           // D27
#endif

const unsigned long TITRESIM_MS = 40;   // Butondaki titreşimi yok sayma süresi

MakerHex mh;
int bostakiSeviye = HIGH;
bool basili = false;
unsigned long sonDegisim = 0;
long sayac = 0;

void sifirla(const char* anahtar, const char* metin, float sayi) {
  if (sayi != 1) return;              // Düğme bırakılınca gelen 0'ı yok say
  sayac = 0;
  mh.set("basma_sayisi", sayac);
  mh.sendNow();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTON_PINI, INPUT_PULLUP);
  delay(50);                          // Açılışta tek seferlik kısa bekleme
  bostakiSeviye = digitalRead(BUTON_PINI);
  mh.setExample("004-buton-sayaci");
  mh.sensor("basma_sayisi", "Basma sayısı", nullptr, 0);
  mh.status("buton", "Buton", "Basılı", "Serbest");
  mh.button("sifirla", "Sayacı sıfırla", sifirla);
  mh.begin();
  mh.set("basma_sayisi", sayac);
  mh.set("buton", false);
}

void loop() {
  mh.loop();
  bool simdi = digitalRead(BUTON_PINI) != bostakiSeviye;
  if (simdi != basili && millis() - sonDegisim >= TITRESIM_MS) {
    sonDegisim = millis();
    basili = simdi;
    mh.set("buton", basili);
    if (basili) {
      sayac++;
      mh.set("basma_sayisi", sayac);
      mh.sendNow();                   // Basışı beklemeden gönder
    }
  }
}
