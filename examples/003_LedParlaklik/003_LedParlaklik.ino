// MakerHex — 003: LED modülü: panelden parlaklık ayarla
// Paneldeki kaydırıcı LED'in parlaklığını ayarlar (PWM).
//
// Bağlantı (LED modülü):
//   S (sinyal) → ESP32 D25 · C3 5 · ESP8266 D6 · Pico GP16 (pin 21) · S3 6
//   VCC (+) → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND (−) → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   Bazı LED modüllerinde yalnız S ve − vardır; o zaman VCC bağlanmaz.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/003-led-modulu-parlaklik
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define LED_PINI 12             // D6
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define LED_PINI 5              // 5
#elif defined(ARDUINO_ARCH_RP2040)
  #define LED_PINI 16             // GP16 (pin 21)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define LED_PINI 6              // 6
#else                            // ESP32 (WROOM)
  #define LED_PINI 25             // D25
#endif

MakerHex mh;

void parlaklikYaz(int yuzde) {
  yuzde = constrain(yuzde, 0, 100);
  analogWrite(LED_PINI, map(yuzde, 0, 100, 0, 255));
  mh.set("parlaklik_durum", yuzde);
}

// Panelde kaydırıcı oynatılınca çağrılır
void parlaklikDegisti(const char* anahtar, const char* metin, float sayi) {
  if (!isnan(sayi)) parlaklikYaz((int)sayi);
}

// Bağlantı koparsa LED'i söndür
void guvenliDurum() {
  parlaklikYaz(0);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PINI, OUTPUT);
  mh.setExample("003-led-modulu-parlaklik");
  mh.slider("parlaklik", "Parlaklık", 0, 100, parlaklikDegisti, "%");
  mh.sensor("parlaklik_durum", "Parlaklık şu an", "%", 0, 0, 100);
  mh.onSafeState(guvenliDurum);
  mh.begin();
  parlaklikYaz(0);
}

void loop() {
  mh.loop();
}
