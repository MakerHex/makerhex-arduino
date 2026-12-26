// MakerHex — 017: 2 kanal röle ve zamanlayıcı
// 2 kanallı röle: panelden aç/kapa ve süre sonunda kendiliğinden kapanma.
// Röleler açılışta ve bağlantı koptuğunda kapanır.
//
// Bağlantı (2'li röle modülü):
//   VCC → ESP32 VIN · C3 5V · ESP8266 VIN · Pico VBUS (pin 40) · S3 5V
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   IN1 → ESP32 D26 · C3 7 · ESP8266 D0 · Pico GP15 (pin 20) · S3 15
//   IN2 → ESP32 D25 · C3 5 · ESP8266 D6 · Pico GP16 (pin 21) · S3 6
//   Her kanalın lambası kendi COM ve NO klemenslerine bağlanır (016 örneğindeki gibi).
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/017-iki-kanal-zamanlayici
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define KANAL1_PINI 16          // D0
  #define KANAL2_PINI 12          // D6
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define KANAL1_PINI 7           // 7
  #define KANAL2_PINI 5           // 5
#elif defined(ARDUINO_ARCH_RP2040)
  #define KANAL1_PINI 15          // GP15 (pin 20)
  #define KANAL2_PINI 16          // GP16 (pin 21)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define KANAL1_PINI 15          // 15
  #define KANAL2_PINI 6           // 6
#else                            // ESP32 (WROOM)
  #define KANAL1_PINI 26          // D26
  #define KANAL2_PINI 25          // D25
#endif

const bool ROLE_TERS = true;            // Hazır röle modüllerinin çoğu LOW ile çeker

MakerHex mh;

struct Kanal {
  const char* ad;        // panel değişkeni
  const char* durumAd;
  const char* kalanAd;
  uint8_t pin;
  bool acik;
  int sureDk;            // 0 = süresiz
  unsigned long acilis;
};
Kanal kanallar[2] = {
  {"kanal1", "kanal1", "kanal1_kalan", KANAL1_PINI, false, 0, 0},   // anahtar kendi konumunu gösterir
  {"kanal2", "kanal2", "kanal2_kalan", KANAL2_PINI, false, 0, 0},
};

void roleYaz(Kanal& k, bool ac) {
  k.acik = ac;
  k.acilis = millis();
  digitalWrite(k.pin, (ac != ROLE_TERS) ? HIGH : LOW);
  mh.set(k.durumAd, ac);
  mh.set(k.kalanAd, ac && k.sureDk > 0 ? k.sureDk : 0);
  mh.sendNow();
}

int kanalNo(const char* anahtar) { return anahtar[5] == '2' ? 1 : 0; }   // "kanal1..." / "kanal2..."

void anahtarKomut(const char* anahtar, const char* metin, float sayi) {
  if (!isnan(sayi)) roleYaz(kanallar[kanalNo(anahtar)], sayi != 0);
}

void sureKomut(const char* anahtar, const char* metin, float sayi) {
  if (isnan(sayi)) return;
  Kanal& k = kanallar[kanalNo(anahtar)];
  k.sureDk = (int)sayi;
  k.acilis = millis();                  // Süre değişince geri sayım baştan başlar
}

void hepsiniKapat() {
  for (Kanal& k : kanallar) {
    k.acik = false;
    digitalWrite(k.pin, ROLE_TERS ? HIGH : LOW);
    mh.set(k.durumAd, false);           // Bağlantı gelince panele bildirilir
    mh.set(k.kalanAd, 0);
  }
}

void setup() {
  Serial.begin(115200);
  for (Kanal& k : kanallar) { pinMode(k.pin, OUTPUT); }
  hepsiniKapat();
  mh.setExample("017-iki-kanal-zamanlayici");
  mh.toggle("kanal1", "Kanal 1", anahtarKomut, "Açık", "Kapalı");
  mh.slider("kanal1_sure", "Kanal 1 süresi", 0, 120, sureKomut, "dk");
  mh.sensor("kanal1_kalan", "Kanal 1 kalan", "dk", 0, 0, 120);
  mh.toggle("kanal2", "Kanal 2", anahtarKomut, "Açık", "Kapalı");
  mh.slider("kanal2_sure", "Kanal 2 süresi", 0, 120, sureKomut, "dk");
  mh.sensor("kanal2_kalan", "Kanal 2 kalan", "dk", 0, 0, 120);
  mh.onSafeState(hepsiniKapat);         // Bağlantı koparsa iki röle de bırakır
  mh.begin();
  for (Kanal& k : kanallar) { mh.set(k.durumAd, false); mh.set(k.kalanAd, 0); }
}

void loop() {
  mh.loop();
  for (Kanal& k : kanallar) {
    if (!k.acik || k.sureDk <= 0) continue;
    unsigned long gecen = (millis() - k.acilis) / 60000UL;
    if (gecen >= (unsigned long)k.sureDk) roleYaz(k, false);          // Süre doldu
    else mh.set(k.kalanAd, (int)(k.sureDk - gecen));
  }
}
