// MakerHex — 023: Hoparlörden sesli uyarı
// MAX98357 I2S amplifikatörle zil, alarm ve melodi. Yalnız ESP32 ve ESP32-C3.
//
// Bağlantı (MAX98357):
//   VIN → ESP32 VIN · C3 5V · S3 5V
//   GND → ESP32 GND · C3 G · S3 GND
//   BCLK → ESP32 D14 · C3 0 · S3 15
//   LRC → ESP32 D13 · C3 21 · S3 16
//   DIN → ESP32 D32 · C3 6 · S3 17
//   SD → (yalnız S3, Zapikko taşıyıcı kart) 18
//   Hoparlörü MAX98357'nin + ve − vidalı uçlarına bağla.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/023-sesli-uyari-hoparlor
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266) || defined(ARDUINO_ARCH_RP2040)
  #error "Bu örnek yalnız ESP32, ESP32-C3, ESP32-S3 için."
#endif
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  #define SES_BCLK 0              // 0
  #define SES_LRC 21              // 21
  #define SES_DIN 6               // 6
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define SES_BCLK 15             // 15
  #define SES_LRC 16              // 16
  #define SES_DIN 17              // 17
  #define SES_SD 18               // amfi açık/kapalı; HIGH = açık
#else                            // ESP32 (WROOM)
  #define SES_BCLK 14             // D14
  #define SES_LRC 13              // D13
  #define SES_DIN 32              // D32
#endif

#if !defined(ESP32)
  #error "Bu örnek yalnız ESP32 ve ESP32-C3'te çalışır."
#endif
#include <ESP_I2S.h>
#include <math.h>

const int ORNEK_HIZI = 16000;

MakerHex mh;
I2SClass hoparlor;
int16_t tampon[256];

struct Nota { uint16_t frekans; uint16_t ms; };   // frekans 0 = sessizlik
const Nota ZIL[]    = {{1319, 180}, {0, 60}, {988, 400}};
const Nota ALARM[]  = {{1760, 150}, {880, 150}, {1760, 150}, {880, 150}, {1760, 150}, {880, 150}, {1760, 150}, {880, 150}};
const Nota MELODI[] = {{523, 200}, {587, 200}, {659, 200}, {698, 200}, {784, 400}, {0, 100}, {784, 400}, {0, 100},
                       {880, 200}, {880, 200}, {880, 200}, {880, 200}, {784, 600}};

const Nota* calan = nullptr;
int notaSayisi = 0, notaNo = 0;
long kalanOrnek = 0;
double faz = 0;
float ses = 0.25;

void cal(const Nota* liste, int adet, const char* ad) {
  calan = liste; notaSayisi = adet; notaNo = -1; kalanOrnek = 0;
  mh.set("calan", ad);
  mh.sendNow();
}

void zilKomut(const char* a, const char* m, float s)    { if (s == 1) cal(ZIL, 3, "Zil"); }
void alarmKomut(const char* a, const char* m, float s)  { if (s == 1) cal(ALARM, 8, "Alarm"); }
void melodiKomut(const char* a, const char* m, float s) { if (s == 1) cal(MELODI, 13, "Melodi"); }
void susturKomut(const char* a, const char* m, float s) { if (s == 1) { calan = nullptr; mh.set("calan", "Sessiz"); mh.sendNow(); } }
void sesKomut(const char* a, const char* m, float s)    { if (!isnan(s)) ses = constrain(s, 0, 100) / 100.0; }

void setup() {
#ifdef SES_SD
  pinMode(SES_SD, OUTPUT);
  digitalWrite(SES_SD, HIGH);           // Zapikko taşıyıcı kartta amfinin SD pini 18'e bağlı
#endif
  Serial.begin(115200);
  hoparlor.setPins(SES_BCLK, SES_LRC, SES_DIN);
  if (!hoparlor.begin(I2S_MODE_STD, ORNEK_HIZI, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("Amplifikatör başlatılamadı: BCLK, LRC ve DIN bağlantısını kontrol et.");
  }
  mh.setExample("023-sesli-uyari-hoparlor");
  mh.button("zil", "Zil", zilKomut);
  mh.button("alarm", "Alarm", alarmKomut);
  mh.button("melodi", "Melodi", melodiKomut);
  mh.button("sustur", "Sustur", susturKomut);
  mh.slider("ses", "Ses seviyesi", 0, 100, sesKomut, "%");
  mh.info("calan", "Çalan ses");
  mh.onSafeState([]() { calan = nullptr; });
  mh.begin();
  mh.set("ses", (int)(ses * 100));
  mh.set("calan", "Sessiz");
}

void loop() {
  mh.loop();
  // Her turda 256 örnek (16 ms) üret ve gönder; çalan bir şey yoksa sessizlik gönder.
  for (int i = 0; i < 256; i++) {
    if (calan && kalanOrnek <= 0) {
      notaNo++;
      if (notaNo >= notaSayisi) { calan = nullptr; mh.set("calan", "Sessiz"); }
      else kalanOrnek = (long)calan[notaNo].ms * ORNEK_HIZI / 1000;
    }
    int16_t deger = 0;
    if (calan && calan[notaNo].frekans) {
      faz += 2 * M_PI * calan[notaNo].frekans / ORNEK_HIZI;
      if (faz > 2 * M_PI) faz -= 2 * M_PI;
      float zarf = kalanOrnek < 320 ? kalanOrnek / 320.0 : 1.0;   // notanın sonunda tık sesini önle
      deger = (int16_t)(sin(faz) * 32767 * ses * zarf);
    }
    if (calan) kalanOrnek--;
    tampon[i] = deger;
  }
  hoparlor.write((uint8_t*)tampon, sizeof(tampon));
}
