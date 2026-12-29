// MakerHex — 018: PCF8574 ile 8 giriş/çıkış
// PCF8574 I2C genişletme: P0–P3 LED (panelden), P4–P7 düğme (panele).
// Ek kütüphane gerekmez.
//
// Bağlantı (PCF8574):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
//   LED'ler P0–P3'e bağlanır: LED'in uzun bacağı 220 Ω dirençle 3V3'e, kısa bacağı P0'a (P1, P2, P3). PCF8574 akımı çekerek yakar; pin LOW olunca LED yanar.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/018-pcf8574-8-kanal
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

#define MODUL_ADRESI 0x20               // PCF8574A ise 0x38

#include <Wire.h>

MakerHex mh;
uint8_t ledler = 0;                     // bit 0–3: LED açık mı
uint8_t sonDugmeler = 0xFF;
bool modulVar = false;
unsigned long sonOkuma = 0;

// Çıkış baytı: LED açıksa bit 0 (akım çeker), kapalıysa 1. Düğme pinleri (4–7) hep 1: giriş olarak kalır.
bool yaz() {
  Wire.beginTransmission(MODUL_ADRESI);
  Wire.write((uint8_t)(0xF0 | (~ledler & 0x0F)));
  return Wire.endTransmission() == 0;
}

int oku() {
  if (Wire.requestFrom((uint8_t)MODUL_ADRESI, (uint8_t)1) != 1) return -1;
  return Wire.read();
}

void ledKomut(const char* anahtar, const char* metin, float sayi) {
  if (isnan(sayi)) return;
  int i = anahtar[3] - '1';             // "led1" … "led4"
  if (i < 0 || i > 3) return;
  if (sayi != 0) ledler |= (1 << i); else ledler &= ~(1 << i);
  yaz();
  mh.set(anahtar, sayi != 0);            // Anahtar kendi konumunu gösterir
  mh.sendNow();
}

void hepsiniKapat() {
  ledler = 0; yaz();
  for (int i = 1; i <= 4; i++) { char ad[6]; snprintf(ad, sizeof(ad), "led%d", i); mh.set(ad, false); }
}

void setup() {
  Serial.begin(115200);
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  Wire.begin();
  modulVar = yaz();
  if (!modulVar) Serial.println("PCF8574 bulunamadı: SDA, SCL, 3V3 ve MODUL_ADRESI'ni kontrol et.");
  mh.setExample("018-pcf8574-8-kanal");
  for (int i = 1; i <= 4; i++) {
    static char ad[4][8], etiket[4][8], dug[4][10], dugEtiket[4][10];
    snprintf(ad[i-1], 8, "led%d", i);              snprintf(etiket[i-1], 8, "LED %d", i);
    mh.toggle(ad[i-1], etiket[i-1], ledKomut, "Yanık", "Sönük");
    snprintf(dug[i-1], 10, "dugme%d", i);          snprintf(dugEtiket[i-1], 10, "Düğme %d", i);
    mh.status(dug[i-1], dugEtiket[i-1], "Basılı", "Bırakıldı");
  }
  mh.status("modul", "PCF8574", "Bağlı", "Yok");
  mh.onSafeState(hepsiniKapat);
  mh.begin();
  mh.set("modul", modulVar);
}

void loop() {
  mh.loop();
  if (millis() - sonOkuma < 30) return;           // 30 ms'de bir düğmelere bak (sıçramayı da önler)
  sonOkuma = millis();
  int b = oku();
  bool var = b >= 0;
  if (var != modulVar) { modulVar = var; mh.set("modul", var); if (var) yaz(); }
  if (!var) return;
  uint8_t degisen = (b ^ sonDugmeler) & 0xF0;
  if (!degisen) return;
  sonDugmeler = b;
  for (int i = 0; i < 4; i++) {
    if (!(degisen & (0x10 << i))) continue;
    char ad[10]; snprintf(ad, sizeof(ad), "dugme%d", i + 1);
    mh.set(ad, !(b & (0x10 << i)));               // Basılıyken pin GND'ye çekilir: 0
  }
  mh.sendNow();
}
