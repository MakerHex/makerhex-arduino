// MakerHex — 012: Kapasitif sensörle toprak nemi
// Kapasitif toprak nem sensörü (v1.2) ile nem yüzdesi.
//
// Bağlantı (Toprak nem sensörü v1.2):
//   AOUT → ESP32 D34 · C3 1 · ESP8266 A0 · Pico GP26 (pin 31) · S3 1
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   Sensörü yalnız çizgiye kadar toprağa göm; üstteki elektronik kısım ıslanmamalı.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/012-toprak-nemi
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define SENSOR_PINI A0          // A0
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define SENSOR_PINI 1           // 1
#elif defined(ARDUINO_ARCH_RP2040)
  #define SENSOR_PINI 26          // GP26 (pin 31)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define SENSOR_PINI 1           // 1
#else                            // ESP32 (WROOM)
  #define SENSOR_PINI 34          // D34
#endif

// Ayar (kalibrasyon): sensör havadayken ve suya batırılmışken paneldeki "Ham değer"i buraya yaz.
#if defined(ESP8266) || defined(ARDUINO_ARCH_RP2040)
  int KURU = 820;                       // 10 bit: 0–1023
  int ISLAK = 400;
#else
  int KURU = 3000;                      // 12 bit: 0–4095
  int ISLAK = 1300;
#endif

MakerHex mh;
unsigned long sonOkuma = 0;

int ortalamaOku() {
  long toplam = 0;
  for (int i = 0; i < 10; i++) toplam += analogRead(SENSOR_PINI);
  return toplam / 10;
}

const char* toprakDurumu(int yuzde) {
  if (yuzde < 30) return "Kuru";
  if (yuzde < 70) return "Nemli";
  return "Islak";
}

void setup() {
  Serial.begin(115200);
  mh.setExample("012-toprak-nemi");
  mh.sensor("toprak_nemi", "Toprak nemi", "%", 0, 0, 100);
  mh.sensor("ham_deger", "Ham değer", nullptr, 0);
  mh.info("toprak_durumu", "Toprak durumu");
  mh.begin();
}

void loop() {
  mh.loop();
  if (millis() - sonOkuma >= 2000) {
    sonOkuma = millis();
    int ham = ortalamaOku();
    int yuzde = constrain(map(ham, KURU, ISLAK, 0, 100), 0, 100);   // kuru → 0, ıslak → 100
    mh.set("ham_deger", ham);
    mh.set("toprak_nemi", yuzde);
    mh.set("toprak_durumu", toprakDurumu(yuzde));
  }
}
