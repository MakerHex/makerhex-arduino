// MakerHex — 028: Toprak nemi ve sulama pompası
// Bağlantı: Kapasitif toprak nem sensörü AOUT → SENSOR_PINI, VCC → 3V3, GND → GND
//           Pompa rölesi IN → POMPA_PINI (pompa kendi adaptöründen beslenir, GND ortak)
// Otomatik sulamayı MakerHex panelindeki Otomasyonlar bölümünden kurabilirsin
// (ör. "toprak_nemi < 30 ise pompa = 1, 10 sn bekle, pompa = 0").
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle.
//   2) Bilgisayarda Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define SENSOR_PINI A0
  #define POMPA_PINI 16           // D0
  const int TAM_ARALIK = 1023;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define SENSOR_PINI 1
  #define POMPA_PINI 7
  const int TAM_ARALIK = 4095;
#elif defined(ARDUINO_ARCH_RP2040)
  #define SENSOR_PINI A0          // GPIO 26
  #define POMPA_PINI 15
  const int TAM_ARALIK = 1023;
#else
  #define SENSOR_PINI 34
  #define POMPA_PINI 26
  const int TAM_ARALIK = 4095;
#endif

// Kalibrasyon: sensör havadayken ve suyun içindeyken seri porttaki ham değeri buraya yaz.
int HAVADA = TAM_ARALIK;            // kuru
int SUDA   = TAM_ARALIK * 4 / 10;   // ıslak

MakerHex mh;
unsigned long sonOkuma = 0;

void setup() {
  Serial.begin(115200);
  mh.setExample("028-akilli-saksi");
  mh.sensor("toprak_nemi", "Toprak nemi", "%", 0, 0, 100);
  mh.output("pompa", POMPA_PINI, MH_ACTIVE_LOW, "pompa_durum", "Pompa");
  mh.begin();
}

void loop() {
  mh.loop();
  if (millis() - sonOkuma >= 1000) {
    sonOkuma = millis();
    int ham = analogRead(SENSOR_PINI);
    int yuzde = map(ham, HAVADA, SUDA, 0, 100);   // kuru → 0, ıslak → 100
    yuzde = constrain(yuzde, 0, 100);
    mh.set("toprak_nemi", yuzde);
  }
}
