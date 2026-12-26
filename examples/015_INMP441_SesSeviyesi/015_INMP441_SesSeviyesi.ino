// MakerHex — 015: Mikrofonla ortam ses seviyesi
// INMP441 I2S mikrofonla ses seviyesi (dB). Yalnız ESP32 ve ESP32-C3.
//
// Bağlantı (INMP441):
//   VDD → ESP32 3V3 · C3 3.3 · S3 3V3
//   GND → ESP32 GND · C3 G · S3 GND
//   L/R → ESP32 GND · C3 G · S3 GND
//   SCK → ESP32 D14 · C3 0 · S3 39
//   WS → ESP32 D13 · C3 21 · S3 40
//   SD → ESP32 D35 · C3 20 · S3 41
//   L/R pini GND'ye bağlanır (sol kanal). Boş bırakırsan ses gelmez.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/015-ses-seviyesi
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(CONFIG_IDF_TARGET_ESP32C3)
  #define MIK_SCK 0               // 0
  #define MIK_WS 21               // 21
  #define MIK_SD 20               // 20
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define MIK_SCK 39              // 39
  #define MIK_WS 40               // 40
  #define MIK_SD 41               // 41
#else                            // ESP32 (WROOM)
  #define MIK_SCK 14              // D14
  #define MIK_WS 13               // D13
  #define MIK_SD 35               // D35
#endif

const float DB_DUZELTME = 0;           // Ölçtüğün değer bir ses ölçerden farklıysa farkı buraya yaz

#if !defined(ESP32)
  #error "Bu örnek yalnız ESP32 ve ESP32-C3'te çalışır."
#endif
#include <ESP_I2S.h>
#include <math.h>

MakerHex mh;
I2SClass mikrofon;
int32_t ornekler[256];
double kareToplam = 0, ortalama = 0;
long ornekSayisi = 0;
double tepeGenlik = 0;
float uyariSiniri = 75;
unsigned long sonRapor = 0;

// INMP441: 94 dB ses, tam ölçeğin −26 dB'si. 24 bit tam ölçek = 8388607.
float desibel(double rms) {
  if (rms < 1) rms = 1;
  return 20.0 * log10(rms / 8388607.0) + 120.0 + DB_DUZELTME;
}

const char* ortam(float db) {
  if (db < 45) return "Sessiz";
  if (db < 65) return "Normal";
  if (db < 80) return "Gürültülü";
  return "Çok gürültülü";
}

void sinirDegisti(const char* anahtar, const char* metin, float sayi) {
  if (!isnan(sayi)) uyariSiniri = sayi;
}

void setup() {
  Serial.begin(115200);
  mikrofon.setPins(MIK_SCK, MIK_WS, -1, MIK_SD);
  if (!mikrofon.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    Serial.println("Mikrofon başlatılamadı: SCK, WS ve SD bağlantısını kontrol et.");
  }
  mh.setExample("015-ses-seviyesi");
  mh.sensor("ses", "Ses seviyesi", "dB", 0, 30, 100);
  mh.sensor("ses_tepe", "En yüksek ses", "dB", 0, 30, 110);
  mh.info("ortam", "Ortam");
  mh.slider("uyari_siniri", "Uyarı sınırı", 40, 100, sinirDegisti, "dB");
  mh.status("gurultu", "Gürültü uyarısı", "Var", "Yok");
  mh.begin();
  mh.set("uyari_siniri", uyariSiniri, 0);
}

void loop() {
  mh.loop();
  size_t okunan = mikrofon.readBytes((char*)ornekler, sizeof(ornekler));   // ~16 ms
  int adet = okunan / sizeof(int32_t);
  for (int i = 0; i < adet; i++) {
    double s = ornekler[i] >> 8;                  // 24 bit örnek
    ortalama += (s - ortalama) * 0.001;           // Sabit kaymayı (DC) çıkar
    double a = s - ortalama;
    kareToplam += a * a;
    ornekSayisi++;
    if (fabs(a) > tepeGenlik) tepeGenlik = fabs(a);
  }
  if (millis() - sonRapor >= 1000 && ornekSayisi > 0) {
    sonRapor = millis();
    float db = desibel(sqrt(kareToplam / ornekSayisi));
    mh.set("ses", db, 0);
    mh.set("ses_tepe", desibel(tepeGenlik * 0.7071), 0);
    mh.set("ortam", ortam(db));
    mh.set("gurultu", db >= uyariSiniri);
    kareToplam = 0; ornekSayisi = 0; tepeGenlik = 0;
  }
}
