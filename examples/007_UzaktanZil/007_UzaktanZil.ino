// MakerHex — 007: Uzaktan zil: panelden buzzer çal
// Panelden gelen komutla buzzer üç kez öter; ton panelden ayarlanır.
//
// Bağlantı (Buzzer modülü):
//   I/O (S) → ESP32 D32 · C3 6 · ESP8266 D8 · Pico GP17 (pin 22) · S3 7
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   İki bacaklı buzzer'da: + bacak sinyal pinine, − bacak GND'ye.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/007-buzzer-uzaktan-zil
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define BUZZER_PINI 15          // D8
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define BUZZER_PINI 6           // 6
#elif defined(ARDUINO_ARCH_RP2040)
  #define BUZZER_PINI 17          // GP17 (pin 22)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define BUZZER_PINI 7           // 7
#else                            // ESP32 (WROOM)
  #define BUZZER_PINI 32          // D32
#endif

const int BIP_SAYISI = 3;
const unsigned long BIP_MS = 250;      // Her ötme ve sessizlik süresi

MakerHex mh;
int ton = 2000;                        // Hz
int kalanBip = 0;
bool sesAcik = false;
unsigned long sonAdim = 0;

void sustur() {
  noTone(BUZZER_PINI);
  sesAcik = false;
  kalanBip = 0;
  mh.set("caliyor", false);
}

void zilCal(const char* anahtar, const char* metin, float sayi) {
  if (sayi != 1) return;
  kalanBip = BIP_SAYISI;
  sonAdim = millis() - BIP_MS;         // Hemen başla
  mh.set("caliyor", true);
  mh.sendNow();
}

void tonDegisti(const char* anahtar, const char* metin, float sayi) {
  if (!isnan(sayi)) ton = constrain((int)sayi, 500, 4000);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PINI, OUTPUT);
  mh.setExample("007-buzzer-uzaktan-zil");
  mh.button("zil", "Zil çal", zilCal);
  mh.slider("ton", "Ton", 500, 4000, tonDegisti, "Hz");
  mh.status("caliyor", "Zil", "Çalıyor", "Sessiz");
  mh.onSafeState(sustur);
  mh.begin();
  sustur();
}

void loop() {
  mh.loop();
  if (kalanBip > 0 && millis() - sonAdim >= BIP_MS) {
    sonAdim = millis();
    if (!sesAcik) {
      tone(BUZZER_PINI, ton);
      sesAcik = true;
    } else {
      noTone(BUZZER_PINI);
      sesAcik = false;
      if (--kalanBip == 0) mh.set("caliyor", false);
    }
  }
}
