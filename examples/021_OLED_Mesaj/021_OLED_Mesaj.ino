// MakerHex — 021: OLED ekrana panelden mesaj
// SSD1306 128×64 I2C OLED ekrana panelden gelen mesajı yazar.
// Ek kütüphane: "Adafruit SSD1306" + "Adafruit GFX Library"
//
// Bağlantı (OLED SSD1306):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
//   Bazı OLED modüllerinde pin sırası GND, VCC, SCL, SDA'dır; modülün üstündeki yazıya göre bağla.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/021-oled-ekrana-mesaj
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

#define EKRAN_ADRESI 0x3C               // Görünmezse 0x3D dene

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

MakerHex mh;
Adafruit_SSD1306 ekran(128, 64, &Wire, -1);
bool ekranHazir = false;
char mesaj[64] = "Merhaba!";
int yaziBoyutu = 2;
bool yenile = true;
unsigned long sonCizim = 0;

// Ekranın yazı tipinde Türkçe harf yok: UTF-8 Türkçe harfleri en yakın Latin harfe çevir.
void sadelestir(const char* kaynak, char* hedef, size_t boyut) {
  size_t j = 0;
  for (size_t i = 0; kaynak[i] && j + 1 < boyut; i++) {
    uint8_t c = (uint8_t)kaynak[i];
    if (c < 0x80) { hedef[j++] = (char)c; continue; }
    uint8_t d = (uint8_t)kaynak[i + 1];
    char r = '?';
    if (c == 0xC3) {
      if (d == 0xA7) r = 'c'; else if (d == 0x87) r = 'C';
      else if (d == 0xB6) r = 'o'; else if (d == 0x96) r = 'O';
      else if (d == 0xBC) r = 'u'; else if (d == 0x9C) r = 'U';
    } else if (c == 0xC4) {
      if (d == 0x9F) r = 'g'; else if (d == 0x9E) r = 'G';
      else if (d == 0xB1) r = 'i'; else if (d == 0xB0) r = 'I';
    } else if (c == 0xC5) {
      if (d == 0x9F) r = 's'; else if (d == 0x9E) r = 'S';
    }
    hedef[j++] = r;
    while ((uint8_t)kaynak[i + 1] >= 0x80 && ((uint8_t)kaynak[i + 1] & 0xC0) == 0x80) i++;   // harfin devam baytlarını atla
  }
  hedef[j] = '\0';
}

void ciz() {
  if (!ekranHazir) return;
  char yazi[64];
  sadelestir(mesaj, yazi, sizeof(yazi));
  ekran.clearDisplay();
  ekran.setTextColor(SSD1306_WHITE);
  ekran.setTextSize(1);
  ekran.setCursor(0, 0);
  ekran.print(mh.connected() ? "MakerHex: bagli" : "Baglaniyor...");
  ekran.drawLine(0, 10, 127, 10, SSD1306_WHITE);
  ekran.setTextSize(yaziBoyutu);
  ekran.setCursor(0, 14);
  ekran.print(yazi);
  ekran.display();
}

void mesajKomut(const char* anahtar, const char* metin, float sayi) {
  strncpy(mesaj, metin, sizeof(mesaj) - 1);
  mesaj[sizeof(mesaj) - 1] = '\0';
  mh.set("ekrandaki_mesaj", mesaj);
  mh.sendNow();
  yenile = true;
}

void boyutKomut(const char* anahtar, const char* metin, float sayi) {
  if (isnan(sayi)) return;
  yaziBoyutu = constrain((int)sayi, 1, 3);
  yenile = true;
}

void setup() {
  Serial.begin(115200);
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  ekranHazir = ekran.begin(SSD1306_SWITCHCAPVCC, EKRAN_ADRESI);
  if (!ekranHazir) Serial.println("OLED bulunamadı: SDA, SCL, VCC ve EKRAN_ADRESI'ni kontrol et.");
  mh.setExample("021-oled-ekrana-mesaj");
  mh.textInput("mesaj", "Mesaj", mesajKomut);
  mh.info("ekrandaki_mesaj", "Ekrandaki mesaj");
  mh.slider("yazi_boyutu", "Yazı boyutu", 1, 3, boyutKomut);
  mh.begin();
  mh.set("ekrandaki_mesaj", mesaj);
  mh.set("yazi_boyutu", yaziBoyutu);
}

void loop() {
  mh.loop();
  if (yenile || millis() - sonCizim >= 2000) {   // Bağlantı durumu için 2 sn'de bir yenile
    yenile = false;
    sonCizim = millis();
    ciz();
  }
}
