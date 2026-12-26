// MakerHex — 010: Su geçirmez sondayla su sıcaklığı
// DS18B20 su geçirmez sonda ile sıcaklık.
// Ek kütüphane: "OneWire" + "DallasTemperature"
//
// Bağlantı (DS18B20 sondası):
//   Kırmızı (VCC) → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   Sarı (DATA) → ESP32 D33 · C3 10 · ESP8266 D7 · Pico GP18 (pin 24) · S3 17
//   Siyah (GND) → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   DATA ile VCC arasına 4,7 kΩ direnç şart. Sondanın küçük adaptör kartı varsa direnç zaten üzerindedir.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/010-ds18b20-su-sicakligi
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define SONDA_PINI 13           // D7
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define SONDA_PINI 10           // 10
#elif defined(ARDUINO_ARCH_RP2040)
  #define SONDA_PINI 18           // GP18 (pin 24)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define SONDA_PINI 17           // 17
#else                            // ESP32 (WROOM)
  #define SONDA_PINI 33           // D33
#endif

#include <OneWire.h>
#include <DallasTemperature.h>

MakerHex mh;
OneWire tekTel(SONDA_PINI);
DallasTemperature sonda(&tekTel);
unsigned long istekZamani = 0;

void setup() {
  Serial.begin(115200);
  sonda.begin();
  sonda.setWaitForConversion(false);   // Ölçümü beklerken kart takılmasın
  sonda.requestTemperatures();
  istekZamani = millis();
  mh.setExample("010-ds18b20-su-sicakligi");
  mh.sensor("su_sicakligi", "Su sıcaklığı", "°C", 1, 0, 100);
  mh.status("sonda", "Sonda", "Bağlı", "Yok");
  mh.begin();
}

void loop() {
  mh.loop();
  if (millis() - istekZamani >= 1000) {   // Ölçüm 750 ms sürer
    float c = sonda.getTempCByIndex(0);
    bool bagli = c != DEVICE_DISCONNECTED_C;
    mh.set("sonda", bagli);
    if (bagli) mh.set("su_sicakligi", c, 1);
    sonda.requestTemperatures();         // Bir sonraki ölçümü başlat
    istekZamani = millis();
  }
}
