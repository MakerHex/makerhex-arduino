// MakerHex — 025: NFC ile kapı kilidi (maket)
// PN532 + röle + buzzer + OLED: kayıtlı kartla kilit 3 sn açılır.
// Ek kütüphane: "Adafruit PN532" + "Adafruit SSD1306" + "Adafruit GFX Library"
// Bu bir eğitim maketidir; gerçek bir kapıyı korumak için kullanma.
//
// Bağlantı (PN532):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
// Bağlantı (OLED):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
// Bağlantı (Röle):
//   VCC → ESP32 VIN · C3 5V · ESP8266 VIN · Pico VBUS (pin 40) · S3 5V
//   IN → ESP32 D26 · C3 7 · ESP8266 D0 · Pico GP15 (pin 20) · S3 10
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
// Bağlantı (Buzzer):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   I/O → ESP32 D32 · C3 6 · ESP8266 D8 · Pico GP17 (pin 22) · S3 7
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   PN532 ile OLED aynı SDA/SCL hattına bağlanır; breadboard üstünde çoğalt.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/025-nfc-kapi-kilidi
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define KILIT_PINI 16           // D0
  #define BUZZER_PINI 15          // D8
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define KILIT_PINI 7            // 7
  #define BUZZER_PINI 6           // 6
#elif defined(ARDUINO_ARCH_RP2040)
  #define KILIT_PINI 15           // GP15 (pin 20)
  #define BUZZER_PINI 17          // GP17 (pin 22)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define KILIT_PINI 10           // 10
  #define BUZZER_PINI 7           // 7
#else                            // ESP32 (WROOM)
  #define KILIT_PINI 26           // D26
  #define BUZZER_PINI 32          // D32
#endif
// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

const bool ROLE_TERS = true;            // Hazır röle modüllerinin çoğu LOW ile çeker
const unsigned long ACIK_SURE_MS = 3000;

#include <Wire.h>
#include <Adafruit_PN532.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

MakerHex mh;
Adafruit_PN532 nfc(255, 255, &Wire);
Adafruit_SSD1306 ekran(128, 64, &Wire, -1);
bool okuyucuHazir = false, ekranHazir = false;
char kayitlar[10][15];
int kayitSayisi = 0;
bool kayitModu = false, kilitAcik = false;
long retSayisi = 0;
char sonKart[15] = "";
unsigned long acilis = 0, sonOkumaZamani = 0, sonDeneme = 0, sesBitis = 0;

void ekranaYaz(const char* ust, const char* alt) {
  if (!ekranHazir) return;
  ekran.clearDisplay();
  ekran.setTextColor(SSD1306_WHITE);
  ekran.setTextSize(1); ekran.setCursor(0, 0); ekran.print(ust);
  ekran.setTextSize(2); ekran.setCursor(0, 24); ekran.print(alt);
  ekran.display();
}

void bip(int ms) { digitalWrite(BUZZER_PINI, HIGH); sesBitis = millis() + ms; }
void roleYaz(bool ac) { digitalWrite(KILIT_PINI, (ac != ROLE_TERS) ? HIGH : LOW); }

void kilidiAc(const char* kim) {
  kilitAcik = true; acilis = millis();
  roleYaz(true); bip(120);
  mh.set("kilit", true);
  mh.set("sonuc", kim);
  mh.sendNow();
  ekranaYaz("Kapi acik", "Hos geldin");
}

void kilitle() {
  kilitAcik = false; roleYaz(false);
  mh.set("kilit", false);
  ekranaYaz("Kapi kilitli", "Kart okut");
}

void uidMetni(const uint8_t* uid, uint8_t n, char* h) {
  const char* hex = "0123456789ABCDEF";
  if (n > 7) n = 7;
  for (uint8_t i = 0; i < n; i++) { h[i * 2] = hex[uid[i] >> 4]; h[i * 2 + 1] = hex[uid[i] & 15]; }
  h[n * 2] = '\0';
}

bool kayitli(const char* uid) {
  for (int i = 0; i < kayitSayisi; i++) if (strcmp(kayitlar[i], uid) == 0) return true;
  return false;
}

void acKomut(const char* a, const char* m, float s)     { if (s == 1) kilidiAc("Panelden açıldı"); }
void kaydetKomut(const char* a, const char* m, float s) { if (s == 1) { kayitModu = true; mh.set("sonuc", "Kaydedilecek kartı okut"); ekranaYaz("Kayit", "Kart okut"); mh.sendNow(); } }
void silKomut(const char* a, const char* m, float s)    { if (s == 1) { kayitSayisi = 0; mh.set("kayitli_sayisi", 0); mh.set("sonuc", "Kayıtlar silindi"); mh.sendNow(); } }
void guvenliDurum() { kilitAcik = false; roleYaz(false); digitalWrite(BUZZER_PINI, LOW); }

void setup() {
  Serial.begin(115200);
  pinMode(KILIT_PINI, OUTPUT);
  pinMode(BUZZER_PINI, OUTPUT);
  guvenliDurum();
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  Wire.begin();
  ekranHazir = ekran.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  nfc.begin();
  okuyucuHazir = nfc.getFirmwareVersion() != 0;
  if (okuyucuHazir) nfc.SAMConfig();
  else Serial.println("PN532 bulunamadı: anahtarlar I2C konumunda mı, SDA/SCL doğru mu?");
  mh.setExample("025-nfc-kapi-kilidi");
  mh.status("kilit", "Kilit", "Açık", "Kilitli");
  mh.info("son_kart", "Son okunan kart");
  mh.info("sonuc", "Sonuç");
  mh.button("ac", "Kapıyı aç", acKomut);
  mh.button("kaydet", "Sonraki kartı kaydet", kaydetKomut);
  mh.button("sil", "Kayıtları sil", silKomut);
  mh.sensor("kayitli_sayisi", "Kayıtlı kart sayısı", nullptr, 0, 0, 10);
  mh.sensor("ret_sayisi", "Ret sayısı", nullptr, 0);
  mh.onSafeState(guvenliDurum);
  mh.begin();
  mh.set("kilit", false);
  mh.set("kayitli_sayisi", 0);
  mh.set("ret_sayisi", retSayisi);
  mh.set("sonuc", okuyucuHazir ? "Kart bekleniyor" : "Okuyucu bulunamadı");
  ekranaYaz("Kapi kilitli", okuyucuHazir ? "Kart okut" : "NFC yok");
}

void loop() {
  mh.loop();
  if (sesBitis && (long)(millis() - sesBitis) >= 0) { digitalWrite(BUZZER_PINI, LOW); sesBitis = 0; }
  if (kilitAcik && millis() - acilis >= ACIK_SURE_MS) kilitle();
  if (!okuyucuHazir || millis() - sonDeneme < 250) return;
  sonDeneme = millis();
  uint8_t uid[7], n = 0;
  if (!nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &n, 50)) return;
  char kart[15]; uidMetni(uid, n, kart);
  if (strcmp(kart, sonKart) == 0 && millis() - sonOkumaZamani < 2000) { sonOkumaZamani = millis(); return; }
  strcpy(sonKart, kart); sonOkumaZamani = millis();
  mh.set("son_kart", kart);
  if (kayitModu) {
    kayitModu = false;
    if (!kayitli(kart) && kayitSayisi < 10) strcpy(kayitlar[kayitSayisi++], kart);
    mh.set("kayitli_sayisi", kayitSayisi);
    mh.set("sonuc", "Kart kaydedildi");
    bip(60);
    ekranaYaz("Kayit", "Tamam");
  } else if (kayitli(kart)) {
    kilidiAc("İzin verildi");
  } else {
    retSayisi++;
    mh.set("ret_sayisi", retSayisi);
    mh.set("sonuc", "Kayıtsız kart: ret");
    bip(800);
    ekranaYaz("Kayitsiz kart", "RET");
  }
  mh.sendNow();
}
