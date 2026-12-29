// MakerHex — 029: Mini sera
// Mini sera: AM2301 + toprak nemi + BH1750 + 2'li röle (fan, aydınlatma) + OLED.
// Ek kütüphane: "DHT sensor library" + "Adafruit Unified Sensor" + "BH1750" + "Adafruit SSD1306" + "Adafruit GFX Library"
//
// Bağlantı (AM2301):
//   VCC → ESP32 3V3 · C3 3.3 · Pico 3V3(OUT) (pin 36) · S3 3V3
//   DATA → ESP32 D4 · C3 4 · Pico GP14 (pin 19) · S3 2
//   GND → ESP32 GND · C3 G · Pico GND (pin 38) · S3 GND
// Bağlantı (Toprak sensörü):
//   AOUT → ESP32 D34 · C3 1 · Pico GP26 (pin 31) · S3 1
//   VCC → ESP32 3V3 · C3 3.3 · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · Pico GND (pin 38) · S3 GND
// Bağlantı (BH1750 + OLED):
//   VCC → ESP32 3V3 · C3 3.3 · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · Pico GND (pin 38) · S3 GND
//   SCL → ESP32 D22 · C3 9 · Pico GP5 (pin 7) · S3 6
//   SDA → ESP32 D21 · C3 8 · Pico GP4 (pin 6) · S3 5
// Bağlantı (2'li röle):
//   VCC → ESP32 VIN · C3 5V · Pico VBUS (pin 40) · S3 5V
//   GND → ESP32 GND · C3 G · Pico GND (pin 38) · S3 GND
//   IN1 (fan) → ESP32 D26 · C3 7 · Pico GP15 (pin 20) · S3 10
//   IN2 (ışık) → ESP32 D25 · C3 5 · Pico GP16 (pin 21) · S3 8
//   BH1750 ve OLED aynı dört kabloya (VCC, GND, SCL, SDA) bağlanır; breadboard üstünde çoğalt.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/029-mini-sera
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #error "Bu örnek yalnız ESP32, ESP32-C3, Pico 2 W, ESP32-S3 için."
#endif
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  #define DHT_PINI 4              // 4
  #define TOPRAK_PINI 1           // 1
  #define FAN_PINI 7              // 7
  #define ISIK_PINI 5             // 5
#elif defined(ARDUINO_ARCH_RP2040)
  #define DHT_PINI 14             // GP14 (pin 19)
  #define TOPRAK_PINI 26          // GP26 (pin 31)
  #define FAN_PINI 15             // GP15 (pin 20)
  #define ISIK_PINI 16            // GP16 (pin 21)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define DHT_PINI 2              // 2
  #define TOPRAK_PINI 1           // 1
  #define FAN_PINI 10             // 10
  #define ISIK_PINI 8             // 8
#else                            // ESP32 (WROOM)
  #define DHT_PINI 4              // D4
  #define TOPRAK_PINI 34          // D34
  #define FAN_PINI 26             // D26
  #define ISIK_PINI 25            // D25
#endif
// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

#if defined(ARDUINO_ARCH_RP2040)
  int KURU = 820, ISLAK = 400;          // 10 bit
#else
  int KURU = 3000, ISLAK = 1300;        // 12 bit
#endif
const bool ROLE_TERS = true;

#include <Wire.h>
#include <DHT.h>
#include <BH1750.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

MakerHex mh;
DHT dht(DHT_PINI, DHT21);
BH1750 isikOlcer;
Adafruit_SSD1306 ekran(128, 64, &Wire, -1);
bool isikVar = false, ekranVar = false;
bool otomatik = true, fan = false, aydinlatma = false;
float fanSicaklik = 28, karanlik = 300;
float sicaklik = NAN, nem = NAN, lux = -1;
int toprak = -1;
unsigned long sonOkuma = 0;

void roleYaz(uint8_t pin, bool ac) { digitalWrite(pin, (ac != ROLE_TERS) ? HIGH : LOW); }
void fanYaz(bool ac)   { if (ac == fan) return; fan = ac; roleYaz(FAN_PINI, ac); mh.set("fan_durum", ac); mh.set("fan", ac); mh.sendNow(); }
void isikYaz(bool ac)  { if (ac == aydinlatma) return; aydinlatma = ac; roleYaz(ISIK_PINI, ac); mh.set("isik_durum", ac); mh.set("aydinlatma", ac); mh.sendNow(); }

void otomatikKomut(const char* a, const char* m, float s) { if (!isnan(s)) { otomatik = s != 0; mh.set("otomatik", otomatik); } }
void fanKomut(const char* a, const char* m, float s)      { if (!isnan(s) && !otomatik) fanYaz(s != 0); }
void isikKomut(const char* a, const char* m, float s)     { if (!isnan(s) && !otomatik) isikYaz(s != 0); }
void fanSicaklikKomut(const char* a, const char* m, float s) { if (!isnan(s)) fanSicaklik = s; }
void karanlikKomut(const char* a, const char* m, float s)    { if (!isnan(s)) karanlik = s; }
void guvenliDurum() { fan = aydinlatma = false; roleYaz(FAN_PINI, false); roleYaz(ISIK_PINI, false); }

const char* toprakDurumu(int n) { return n < 30 ? "Kuru" : (n < 70 ? "Uygun" : "Islak"); }

void ekranCiz() {
  if (!ekranVar) return;
  char s[24];
  ekran.clearDisplay(); ekran.setTextColor(SSD1306_WHITE); ekran.setTextSize(1);
  ekran.setCursor(0, 0);  snprintf(s, sizeof(s), "Sicaklik %.1f C", sicaklik); ekran.print(s);
  ekran.setCursor(0, 12); snprintf(s, sizeof(s), "Nem %%%d  Toprak %%%d", (int)nem, toprak); ekran.print(s);
  ekran.setCursor(0, 24); snprintf(s, sizeof(s), "Isik %ld lx", (long)lux); ekran.print(s);
  ekran.setCursor(0, 40); ekran.print(fan ? "FAN: ACIK" : "FAN: kapali");
  ekran.setCursor(0, 52); ekran.print(aydinlatma ? "ISIK: ACIK" : "ISIK: kapali");
  ekran.setCursor(80, 52); ekran.print(otomatik ? "OTO" : "EL");
  ekran.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(FAN_PINI, OUTPUT); pinMode(ISIK_PINI, OUTPUT);
  guvenliDurum();
  dht.begin();
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  Wire.begin();
  isikVar = isikOlcer.begin();
  ekranVar = ekran.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  mh.setExample("029-mini-sera");
  mh.sensor("sicaklik", "Sıcaklık", "°C", 1, 0, 50);
  mh.sensor("nem", "Nem", "%", 0, 0, 100);
  mh.sensor("toprak", "Toprak nemi", "%", 0, 0, 100);
  mh.info("toprak_durum", "Toprak durumu");
  mh.sensor("isik", "Işık", "lx", 0, 0, 20000);
  mh.status("fan_durum", "Fan", "Çalışıyor", "Durdu");
  mh.status("isik_durum", "Aydınlatma", "Yanık", "Sönük");
  mh.toggle("otomatik", "Otomatik mod", otomatikKomut, "Açık", "Kapalı");
  mh.toggle("fan", "Elle fan (otomatik kapalıyken)", fanKomut, "Açık", "Kapalı");
  mh.toggle("aydinlatma", "Elle aydınlatma (otomatik kapalıyken)", isikKomut, "Açık", "Kapalı");
  mh.slider("fan_sicaklik", "Fan sıcaklığı", 15, 40, fanSicaklikKomut, "°C");
  mh.slider("karanlik", "Karanlık eşiği", 10, 5000, karanlikKomut, "lx");
  mh.onSafeState(guvenliDurum);
  mh.begin();
  mh.set("fan_durum", false); mh.set("isik_durum", false);
  mh.set("fan", false); mh.set("aydinlatma", false);
  mh.set("otomatik", otomatik);
  mh.set("fan_sicaklik", fanSicaklik, 0);
  mh.set("karanlik", karanlik, 0);
}

void loop() {
  mh.loop();
  if (millis() - sonOkuma < 3000) return;
  sonOkuma = millis();
  float t = dht.readTemperature(), h = dht.readHumidity();
  if (!isnan(t)) { sicaklik = t; mh.set("sicaklik", t, 1); }
  if (!isnan(h)) { nem = h; mh.set("nem", h, 0); }
  long ham = 0; for (int i = 0; i < 10; i++) ham += analogRead(TOPRAK_PINI);
  toprak = constrain(map(ham / 10, KURU, ISLAK, 0, 100), 0, 100);
  mh.set("toprak", toprak); mh.set("toprak_durum", toprakDurumu(toprak));
  if (isikVar) { float l = isikOlcer.readLightLevel(); if (l >= 0) { lux = l; mh.set("isik", l, 0); } }
  if (otomatik) {
    if (isnan(t)) fanYaz(false);
    else if (t > fanSicaklik + 0.5) fanYaz(true);
    else if (t < fanSicaklik - 0.5) fanYaz(false);
    if (lux >= 0) {
      if (lux < karanlik) isikYaz(true);
      else if (lux > karanlik * 1.5 + 50) isikYaz(false);   // Aydınlatmanın kendi ışığı söndürmesin diye geniş aralık
    }
  }
  ekranCiz();
}
