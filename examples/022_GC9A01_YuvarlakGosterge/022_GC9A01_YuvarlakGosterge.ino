// MakerHex — 022: GC9A01 yuvarlak ekranda gösterge
// GC9A01 1,28" yuvarlak ekranda sıcaklık ve nem kadranı.
// Ek kütüphane: "Adafruit GC9A01A" + "Adafruit GFX Library" + "DHT sensor library" + "Adafruit Unified Sensor"
//
// Bağlantı (GC9A01 ekran):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SCL → ESP32 D18 · C3 6 · ESP8266 D5 · Pico GP10 (pin 14) · S3 12
//   SDA → ESP32 D23 · C3 7 · ESP8266 D7 · Pico GP11 (pin 15) · S3 11
//   CS → ESP32 D5 · C3 10 · ESP8266 D8 · Pico GP9 (pin 12) · S3 13
//   DC → ESP32 D17 · C3 3 · ESP8266 D0 · Pico GP8 (pin 11) · S3 14
//   RST → ESP32 D16 · C3 5 · ESP8266 3V · Pico GP7 (pin 10) · S3 21
//   BLK (varsa) → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) · S3 47
// Bağlantı (DHT11):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   DATA → ESP32 D4 · C3 4 · ESP8266 D2 · Pico GP4 (pin 6) · S3 2
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   Ekranın SCL ve SDA pinleri burada I2C değil SPI'dir (saat ve veri); kart üstündeki I2C pinlerine bağlama.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/022-gc9a01-yuvarlak-gosterge
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define EKRAN_SCK 14            // D5
  #define EKRAN_MOSI 13           // D7
  #define EKRAN_CS 15             // D8
  #define EKRAN_DC 16             // D0
  #define EKRAN_RST -1            // 3V
  #define DHT_PINI 4              // D2
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define EKRAN_SCK 6             // 6
  #define EKRAN_MOSI 7            // 7
  #define EKRAN_CS 10             // 10
  #define EKRAN_DC 3              // 3
  #define EKRAN_RST 5             // 5
  #define DHT_PINI 4              // 4
#elif defined(ARDUINO_ARCH_RP2040)
  #define EKRAN_SCK 10            // GP10 (pin 14)
  #define EKRAN_MOSI 11           // GP11 (pin 15)
  #define EKRAN_CS 9              // GP9 (pin 12)
  #define EKRAN_DC 8              // GP8 (pin 11)
  #define EKRAN_RST 7             // GP7 (pin 10)
  #define DHT_PINI 4              // GP4 (pin 6)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define EKRAN_SCK 12            // 12
  #define EKRAN_MOSI 11           // 11
  #define EKRAN_CS 13             // 13
  #define EKRAN_DC 14             // 14
  #define EKRAN_RST 21            // 21
  #define EKRAN_BLK 47            // 8 pinli ekranda arka ışık; 7 pinli ekranda boş kalır
  #define DHT_PINI 2              // 2
#else                            // ESP32 (WROOM)
  #define EKRAN_SCK 18            // D18
  #define EKRAN_MOSI 23           // D23
  #define EKRAN_CS 5              // D5
  #define EKRAN_DC 17             // D17
  #define EKRAN_RST 16            // D16
  #define DHT_PINI 4              // D4
#endif

#define DHT_TURU DHT11

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <DHT.h>

MakerHex mh;
#if defined(ARDUINO_ARCH_RP2040)
  Adafruit_GC9A01A ekran(&SPI1, EKRAN_DC, EKRAN_CS, EKRAN_RST);
#else
  Adafruit_GC9A01A ekran(EKRAN_CS, EKRAN_DC, EKRAN_RST);
#endif
DHT dht(DHT_PINI, DHT_TURU);

struct Tema { const char* ad; uint16_t arka, yay, bos, yazi; };
const Tema temalar[4] = {
  {"Gece mavisi", 0x0008, 0x2E7F, 0x2104, 0xFFFF},
  {"Orman",       0x0100, 0x07E8, 0x2124, 0xFFFF},
  {"Gün batımı",  0x2000, 0xFC60, 0x4208, 0xFFFF},
  {"Kâğıt",       0xFFFF, 0x001F, 0xC618, 0x0000},
};
int tema = 0;
float sicaklik = NAN, nem = NAN;
bool yenidenCiz = true;
unsigned long sonOkuma = 0;

// Kadran: 135°'den 405°'ye (270°) 54 nokta. Değer oranı kadar nokta renkli.
void yayCiz(float oran, int yaricap, uint16_t renk, uint16_t bos) {
  for (int i = 0; i < 54; i++) {
    float aci = (135 + i * 5) * 0.0174533;
    int x = 120 + cos(aci) * yaricap, y = 120 + sin(aci) * yaricap;
    ekran.fillCircle(x, y, 4, (i < oran * 54) ? renk : bos);
  }
}

void ortalaYaz(const char* yazi, int y, int boyut, uint16_t renk, uint16_t arka) {
  ekran.setTextSize(boyut);
  ekran.setTextColor(renk, arka);
  int w = strlen(yazi) * 6 * boyut;
  ekran.setCursor(120 - w / 2, y);
  ekran.print(yazi);
}

void ciz() {
  const Tema& t = temalar[tema];
  if (yenidenCiz) { ekran.fillScreen(t.arka); yenidenCiz = false; }
  float so = isnan(sicaklik) ? 0 : constrain(sicaklik / 50.0, 0, 1);
  float no = isnan(nem) ? 0 : constrain(nem / 100.0, 0, 1);
  yayCiz(so, 108, t.yay, t.bos);
  yayCiz(no, 90, t.yazi == 0xFFFF ? 0xAFE5 : 0x8010, t.bos);
  char s[16];
  ekran.fillRect(50, 80, 140, 90, t.arka);
  if (isnan(sicaklik)) strcpy(s, "--"); else snprintf(s, sizeof(s), "%.1f", sicaklik);
  ortalaYaz(s, 90, 5, t.yazi, t.arka);
  ortalaYaz("SICAKLIK C", 134, 1, t.yazi, t.arka);
  if (isnan(nem)) strcpy(s, "Nem --"); else snprintf(s, sizeof(s), "Nem %%%d", (int)nem);
  ortalaYaz(s, 150, 2, t.yazi, t.arka);
}

void temaKomut(const char* a, const char* m, float s) {
  if (isnan(s)) return;
  tema = constrain((int)s, 1, 4) - 1;
  mh.set("tema_adi", temalar[tema].ad);
  mh.sendNow();
  yenidenCiz = true;
  ciz();
}

void setup() {
  Serial.begin(115200);
#if defined(ARDUINO_ARCH_RP2040)
  SPI1.setSCK(EKRAN_SCK);
  SPI1.setTX(EKRAN_MOSI);
#elif defined(ESP32)
  SPI.begin(EKRAN_SCK, -1, EKRAN_MOSI, EKRAN_CS);
#endif
#ifdef EKRAN_BLK
  pinMode(EKRAN_BLK, OUTPUT);
  digitalWrite(EKRAN_BLK, HIGH);
#endif
  ekran.begin();
  dht.begin();
  mh.setExample("022-gc9a01-yuvarlak-gosterge");
  mh.sensor("sicaklik", "Sıcaklık", "°C", 1, 0, 50);
  mh.sensor("nem", "Nem", "%", 0, 0, 100);
  mh.slider("tema", "Tema", 1, 4, temaKomut);
  mh.info("tema_adi", "Seçili tema");
  mh.begin();
  mh.set("tema", tema + 1);
  mh.set("tema_adi", temalar[tema].ad);
  ciz();
}

void loop() {
  mh.loop();
  if (millis() - sonOkuma < 2000) return;
  sonOkuma = millis();
  float t = dht.readTemperature(), h = dht.readHumidity();
  if (!isnan(t)) { sicaklik = t; mh.set("sicaklik", t, 1); }
  if (!isnan(h)) { nem = h; mh.set("nem", h, 0); }
  ciz();
}
