// MakerHex — 028: Akıllı saksı
// Toprak nem sensörü + röle + pompa ile otomatik sulama.
// Pompa açılışta ve bağlantı koptuğunda kapanır.
//
// Bağlantı (Toprak nem sensörü):
//   AOUT → ESP32 D34 · C3 1 · ESP8266 A0 · Pico GP26 (pin 31) · S3 1
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
// Bağlantı (Röle):
//   VCC → ESP32 VIN · C3 5V · ESP8266 VIN · Pico VBUS (pin 40) · S3 5V
//   IN → ESP32 D26 · C3 7 · ESP8266 D0 · Pico GP15 (pin 20) · S3 15
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   Pompa kendi 5 V adaptöründen beslenir: adaptörün + ucu rölenin COM'una, pompanın + ucu NO'ya, adaptörün − ucu doğrudan pompaya.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/028-akilli-saksi
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define SENSOR_PINI A0          // A0
  #define POMPA_PINI 16           // D0
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define SENSOR_PINI 1           // 1
  #define POMPA_PINI 7            // 7
#elif defined(ARDUINO_ARCH_RP2040)
  #define SENSOR_PINI 26          // GP26 (pin 31)
  #define POMPA_PINI 15           // GP15 (pin 20)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define SENSOR_PINI 1           // 1
  #define POMPA_PINI 15           // 15
#else                            // ESP32 (WROOM)
  #define SENSOR_PINI 34          // D34
  #define POMPA_PINI 26           // D26
#endif

// Ayar (kalibrasyon): sensör havadayken ve suya batırılmışken paneldeki "Ham değer"i buraya yaz.
#if defined(ESP8266) || defined(ARDUINO_ARCH_RP2040)
  int KURU = 820;                       // 10 bit: 0–1023
  int ISLAK = 400;
#else
  int KURU = 3000;                      // 12 bit: 0–4095
  int ISLAK = 1300;
#endif
const bool ROLE_TERS = true;            // Hazır röle modüllerinin çoğu LOW ile çeker
const unsigned long BEKLEME_MS = 10UL * 60UL * 1000UL;   // İki otomatik sulama arası en az 10 dk

MakerHex mh;
bool otomatik = true;
bool pompa = false;
int esik = 30;                          // %
int sureSn = 5;
long sulamaSayisi = 0;
int nem = -1;
unsigned long pompaAcilis = 0, sonSulama = 0, sonOkuma = 0;
bool ilkSulamaYapildi = false;

void pompaYaz(bool ac) {
  if (ac == pompa) return;
  pompa = ac;
  digitalWrite(POMPA_PINI, (ac != ROLE_TERS) ? HIGH : LOW);
  if (ac) { pompaAcilis = millis(); sonSulama = millis(); ilkSulamaYapildi = true; sulamaSayisi++; mh.set("sulama_sayisi", sulamaSayisi); }
  mh.set("pompa_durum", ac);
  mh.sendNow();
}

void otomatikKomut(const char* a, const char* m, float s) { if (!isnan(s)) { otomatik = s != 0; mh.set("otomatik", otomatik); } }
void sulaKomut(const char* a, const char* m, float s)     { if (s == 1) pompaYaz(true); }
void esikKomut(const char* a, const char* m, float s)     { if (!isnan(s)) esik = (int)s; }
void sureKomut(const char* a, const char* m, float s)     { if (!isnan(s)) sureSn = (int)s; }
void guvenliDurum() { pompa = false; digitalWrite(POMPA_PINI, ROLE_TERS ? HIGH : LOW); }

int ortalamaOku() {
  long toplam = 0;
  for (int i = 0; i < 10; i++) toplam += analogRead(SENSOR_PINI);
  return toplam / 10;
}

void setup() {
  Serial.begin(115200);
  pinMode(POMPA_PINI, OUTPUT);
  guvenliDurum();
  mh.setExample("028-akilli-saksi");
  mh.sensor("toprak_nemi", "Toprak nemi", "%", 0, 0, 100);
  mh.sensor("ham_deger", "Ham değer", nullptr, 0);
  mh.status("pompa_durum", "Pompa", "Çalışıyor", "Durdu");
  mh.toggle("otomatik", "Otomatik sulama", otomatikKomut, "Açık", "Kapalı");
  mh.button("sula", "Şimdi sula", sulaKomut);
  mh.slider("esik", "Sulama eşiği", 10, 80, esikKomut, "%");
  mh.slider("sure", "Pompa süresi", 2, 30, sureKomut, "sn");
  mh.sensor("sulama_sayisi", "Sulama sayısı", nullptr, 0);
  mh.onSafeState(guvenliDurum);
  mh.begin();
  mh.set("pompa_durum", false);
  mh.set("otomatik", otomatik);
  mh.set("esik", esik);
  mh.set("sure", sureSn);
  mh.set("sulama_sayisi", sulamaSayisi);
}

void loop() {
  mh.loop();
  if (pompa && millis() - pompaAcilis >= (unsigned long)sureSn * 1000UL) pompaYaz(false);
  if (millis() - sonOkuma < 2000) return;
  sonOkuma = millis();
  int ham = ortalamaOku();
  nem = constrain(map(ham, KURU, ISLAK, 0, 100), 0, 100);
  mh.set("ham_deger", ham);
  mh.set("toprak_nemi", nem);
  bool beklemeBitti = !ilkSulamaYapildi || millis() - sonSulama >= BEKLEME_MS;
  if (otomatik && !pompa && mh.connected() && nem < esik && beklemeBitti) pompaYaz(true);
}
