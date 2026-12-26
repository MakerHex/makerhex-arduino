// MakerHex — 001: İlk bağlantı
// Kartın açık kaldığı süreyi gönderir, karttaki LED'i panelden yakıp söndürür.
// Sensör gerekmez; sadece kart ve USB kablosu.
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
  const uint8_t LED_PINI = LED_BUILTIN;             // ESP8266'da dahili LED ters çalışır
  const MakerHexRelay LED_YONU = MH_ACTIVE_LOW;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  const uint8_t LED_PINI = 8;                       // ESP32-C3 SuperMini: mavi LED, ters çalışır
  const MakerHexRelay LED_YONU = MH_ACTIVE_LOW;
#elif defined(ARDUINO_ARCH_RP2040)
  const uint8_t LED_PINI = LED_BUILTIN;             // Pico 2 W üstündeki LED
  const MakerHexRelay LED_YONU = MH_ACTIVE_HIGH;
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  const uint8_t LED_PINI = LED_BUILTIN;             // ESP32-S3 DevKitC: renkli LED (GPIO 48), beyaz yanar
  const MakerHexRelay LED_YONU = MH_ACTIVE_HIGH;
#else
  const uint8_t LED_PINI = 2;                       // Çoğu ESP32 kartında dahili LED
  const MakerHexRelay LED_YONU = MH_ACTIVE_HIGH;
#endif

MakerHex mh;

void setup() {
  Serial.begin(115200);
  mh.setExample("001-ilk-baglanti");
  mh.sensor("calisma_suresi", "Çalışma süresi", "sn", 0);
  mh.output("led", LED_PINI, LED_YONU, "led_durum", "LED");   // Panelden aç/kapa
  mh.begin();
}

void loop() {
  mh.loop();                                        // Her turda çağır, delay() kullanma
  mh.set("calisma_suresi", millis() / 1000UL);
}
