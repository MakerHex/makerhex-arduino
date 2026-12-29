// MakerHex — 030: Akıllı ev maketi
// Akıllı ev maketi: PIR + kapı + NFC + 2'li röle + buzzer + OLED + DHT11.
// Ek kütüphane: "Adafruit PN532" + "Adafruit SSD1306" + "Adafruit GFX Library" + "DHT sensor library" + "Adafruit Unified Sensor"
// Bu bir eğitim maketidir; gerçek bir evi korumak için kullanma.
//
// Bağlantı (PIR):
//   VCC → ESP32 VIN · C3 5V · Pico VBUS (pin 40) · S3 5V
//   OUT → ESP32 D27 · C3 3 · Pico GP14 (pin 19) · S3 9
//   GND → ESP32 GND · C3 G · Pico GND (pin 38) · S3 GND
// Bağlantı (Kapı anahtarı):
//   Uç 1 → ESP32 D33 · C3 10 · Pico GP18 (pin 24) · S3 42
//   Uç 2 → ESP32 GND · C3 G · Pico GND (pin 38) · S3 GND
// Bağlantı (DHT11):
//   VCC → ESP32 3V3 · C3 3.3 · Pico 3V3(OUT) (pin 36) · S3 3V3
//   DATA → ESP32 D4 · C3 4 · Pico GP13 (pin 17) · S3 2
//   GND → ESP32 GND · C3 G · Pico GND (pin 38) · S3 GND
// Bağlantı (PN532 + OLED):
//   VCC → ESP32 3V3 · C3 3.3 · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · Pico GND (pin 38) · S3 GND
//   SDA → ESP32 D21 · C3 8 · Pico GP4 (pin 6) · S3 5
//   SCL → ESP32 D22 · C3 9 · Pico GP5 (pin 7) · S3 6
// Bağlantı (2'li röle):
//   VCC → ESP32 VIN · C3 5V · Pico VBUS (pin 40) · S3 5V
//   GND → ESP32 GND · C3 G · Pico GND (pin 38) · S3 GND
//   IN1 (lamba) → ESP32 D26 · C3 7 · Pico GP15 (pin 20) · S3 10
//   IN2 (fan) → ESP32 D25 · C3 5 · Pico GP16 (pin 21) · S3 8
// Bağlantı (Buzzer):
//   VCC → ESP32 3V3 · C3 3.3 · Pico 3V3(OUT) (pin 36) · S3 3V3
//   I/O → ESP32 D32 · C3 6 · Pico GP17 (pin 22) · S3 7
//   GND → ESP32 GND · C3 G · Pico GND (pin 38) · S3 GND
//   PN532 ve OLED aynı dört kabloya bağlanır; breadboard üstünde çoğalt. PN532 anahtarları I2C konumunda olmalı (1. ON, 2. OFF).
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/030-akilli-ev-maketi
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #error "Bu örnek yalnız ESP32, ESP32-C3, Pico 2 W, ESP32-S3 için."
#endif
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  #define PIR_PINI 3              // 3
  #define KAPI_PINI 10            // 10
  #define DHT_PINI 4              // 4
  #define LAMBA_PINI 7            // 7
  #define FAN_PINI 5              // 5
  #define BUZZER_PINI 6           // 6
#elif defined(ARDUINO_ARCH_RP2040)
  #define PIR_PINI 14             // GP14 (pin 19)
  #define KAPI_PINI 18            // GP18 (pin 24)
  #define DHT_PINI 13             // GP13 (pin 17)
  #define LAMBA_PINI 15           // GP15 (pin 20)
  #define FAN_PINI 16             // GP16 (pin 21)
  #define BUZZER_PINI 17          // GP17 (pin 22)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define PIR_PINI 9              // 9
  #define KAPI_PINI 42            // 42
  #define DHT_PINI 2              // 2
  #define LAMBA_PINI 10           // 10
  #define FAN_PINI 8              // 8
  #define BUZZER_PINI 7           // 7
#else                            // ESP32 (WROOM)
  #define PIR_PINI 27             // D27
  #define KAPI_PINI 33            // D33
  #define DHT_PINI 4              // D4
  #define LAMBA_PINI 26           // D26
  #define FAN_PINI 25             // D25
  #define BUZZER_PINI 32          // D32
#endif
// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

const bool ROLE_TERS = true;
const unsigned long CIKIS_SURESI_MS = 15000;   // Alarm kurulduktan sonra çıkmak için süre

#include <Wire.h>
#include <Adafruit_PN532.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

enum Alarm { COZULU, KURULUYOR, KURULU, CALIYOR };
const char* ALARM_ADI[] = {"Çözülü", "Kuruluyor", "Kurulu", "ÇALIYOR"};
const char* ALARM_EKRAN[] = {"Cozulu", "Kuruluyor", "KURULU", "ALARM!"};

MakerHex mh;
Adafruit_PN532 nfc(255, 255, &Wire);
Adafruit_SSD1306 ekran(128, 64, &Wire, -1);
DHT dht(DHT_PINI, DHT11);
bool nfcVar = false, ekranVar = false;
Alarm durum = COZULU;
char evSahibi[15] = "";
bool kapiAcik = false, hareket = false, lamba = false, fan = false;
float fanSicaklik = 28, sicaklik = NAN;
unsigned long kurulmaZamani = 0, sonNfc = 0, sonOkuma = 0, sonEkran = 0, sonKartZamani = 0;
char sonKart[15] = "";

void roleYaz(uint8_t pin, bool ac) { digitalWrite(pin, (ac != ROLE_TERS) ? HIGH : LOW); }

void olay(const char* metin) { mh.set("olay", metin); mh.sendNow(); Serial.println(metin); }

void alarmYaz(Alarm a) {
  durum = a;
  if (a == KURULUYOR) kurulmaZamani = millis();
  if (a != CALIYOR) digitalWrite(BUZZER_PINI, LOW);
  mh.set("alarm", ALARM_ADI[a]);
  mh.set("alarm_caliyor", a == CALIYOR);
  mh.sendNow();
}

void lambaYaz(bool ac) { lamba = ac; roleYaz(LAMBA_PINI, ac); mh.set("lamba", ac); mh.sendNow(); }
void fanYaz(bool ac)   { if (ac == fan) return; fan = ac; roleYaz(FAN_PINI, ac); mh.set("fan_durum", ac); mh.sendNow(); }

void kurKomut(const char* a, const char* m, float s)   { if (s == 1 && durum == COZULU) { alarmYaz(KURULUYOR); olay("Alarm panelden kuruldu"); } }
void cozKomut(const char* a, const char* m, float s)   { if (s == 1 && durum != COZULU) { alarmYaz(COZULU); olay("Alarm panelden çözüldü"); } }
void lambaKomut(const char* a, const char* m, float s) { if (!isnan(s)) lambaYaz(s != 0); }
void fanSicaklikKomut(const char* a, const char* m, float s) { if (!isnan(s)) fanSicaklik = s; }
void guvenliDurum() { lamba = fan = false; roleYaz(LAMBA_PINI, false); roleYaz(FAN_PINI, false); digitalWrite(BUZZER_PINI, LOW); }

void kartOkundu(const char* kart) {
  mh.set("son_kart", kart);
  if (!evSahibi[0]) { strcpy(evSahibi, kart); olay("Ev sahibinin kartı kaydedildi"); return; }
  if (strcmp(kart, evSahibi) != 0) { olay("Tanınmayan kart"); return; }
  if (durum == COZULU) { alarmYaz(KURULUYOR); olay("Alarm kartla kuruldu: 15 sn içinde çık"); }
  else { alarmYaz(COZULU); olay("Alarm kartla çözüldü"); }
}

void nfcOku() {
  if (!nfcVar || millis() - sonNfc < 300) return;
  sonNfc = millis();
  uint8_t uid[7], n = 0;
  if (!nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &n, 50)) return;
  char kart[15]; const char* hex = "0123456789ABCDEF";
  if (n > 7) n = 7;
  for (uint8_t i = 0; i < n; i++) { kart[i * 2] = hex[uid[i] >> 4]; kart[i * 2 + 1] = hex[uid[i] & 15]; }
  kart[n * 2] = '\0';
  if (strcmp(kart, sonKart) == 0 && millis() - sonKartZamani < 2000) { sonKartZamani = millis(); return; }
  strcpy(sonKart, kart); sonKartZamani = millis();
  kartOkundu(kart);
}

void ekranCiz() {
  if (!ekranVar) return;
  char s[24];
  ekran.clearDisplay(); ekran.setTextColor(SSD1306_WHITE);
  ekran.setTextSize(2); ekran.setCursor(0, 0); ekran.print(ALARM_EKRAN[durum]);
  ekran.setTextSize(1);
  ekran.setCursor(0, 24); ekran.print(kapiAcik ? "Kapi: ACIK" : "Kapi: kapali");
  ekran.setCursor(0, 34); ekran.print(hareket ? "Hareket: VAR" : "Hareket: yok");
  ekran.setCursor(0, 44); if (isnan(sicaklik)) ekran.print("Sicaklik --"); else { snprintf(s, sizeof(s), "Sicaklik %.1f C", sicaklik); ekran.print(s); }
  ekran.setCursor(0, 54); ekran.print(lamba ? "Lamba ACIK" : "Lamba kapali"); ekran.print(fan ? "  Fan ACIK" : "");
  ekran.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PINI, INPUT);
  pinMode(KAPI_PINI, INPUT_PULLUP);
  pinMode(LAMBA_PINI, OUTPUT); pinMode(FAN_PINI, OUTPUT); pinMode(BUZZER_PINI, OUTPUT);
  guvenliDurum();
  dht.begin();
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  Wire.begin();
  ekranVar = ekran.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  nfc.begin();
  nfcVar = nfc.getFirmwareVersion() != 0;
  if (nfcVar) nfc.SAMConfig(); else Serial.println("PN532 bulunamadı: alarmı panelden kurup çözebilirsin.");
  mh.setExample("030-akilli-ev-maketi");
  mh.info("alarm", "Alarm");
  mh.status("alarm_caliyor", "Alarm çalıyor", "EVET", "Hayır");
  mh.button("kur", "Alarmı kur", kurKomut);
  mh.button("coz", "Alarmı çöz", cozKomut);
  mh.status("kapi", "Kapı", "Açık", "Kapalı");
  mh.status("hareket", "Hareket", "Var", "Yok");
  mh.toggle("lamba", "Salon lambası", lambaKomut, "Yanık", "Sönük");
  mh.status("fan_durum", "Fan", "Çalışıyor", "Durdu");
  mh.slider("fan_sicaklik", "Fan sıcaklığı", 18, 40, fanSicaklikKomut, "°C");
  mh.sensor("sicaklik", "Sıcaklık", "°C", 1, 0, 50);
  mh.sensor("nem", "Nem", "%", 0, 0, 100);
  mh.info("son_kart", "Son okunan kart");
  mh.info("olay", "Son olay");
  mh.onSafeState(guvenliDurum);
  mh.begin();
  alarmYaz(COZULU);
  mh.set("lamba", false); mh.set("fan_durum", false);
  mh.set("fan_sicaklik", fanSicaklik, 0);
  mh.set("olay", nfcVar ? "Ev sahibinin kartını okut" : "NFC okuyucu yok");
}

void loop() {
  mh.loop();
  nfcOku();
  bool k = digitalRead(KAPI_PINI) == HIGH;     // Mıknatıs uzaklaşınca anahtar açılır, pin HIGH
  bool h = digitalRead(PIR_PINI) == HIGH;
  if (k != kapiAcik) { kapiAcik = k; mh.set("kapi", k); mh.sendNow(); }
  if (h != hareket)  { hareket = h; mh.set("hareket", h); mh.sendNow(); }
  if (durum == KURULUYOR && millis() - kurulmaZamani >= CIKIS_SURESI_MS) { alarmYaz(KURULU); olay("Alarm kuruldu"); }
  if (durum == KURULU && (kapiAcik || hareket)) { alarmYaz(CALIYOR); olay(kapiAcik ? "ALARM: kapı açıldı" : "ALARM: hareket var"); }
  if (durum == CALIYOR) digitalWrite(BUZZER_PINI, (millis() / 250) % 2);   // kesik kesik öt
  if (millis() - sonOkuma >= 3000) {
    sonOkuma = millis();
    float t = dht.readTemperature(), hm = dht.readHumidity();
    if (!isnan(t)) { sicaklik = t; mh.set("sicaklik", t, 1); }
    if (!isnan(hm)) mh.set("nem", hm, 0);
    if (isnan(t)) fanYaz(false);
    else if (t > fanSicaklik + 0.5) fanYaz(true);
    else if (t < fanSicaklik - 0.5) fanYaz(false);
  }
  if (millis() - sonEkran >= 500) { sonEkran = millis(); ekranCiz(); }
}
