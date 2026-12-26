// MakerHex — 000: Boş şablon (kendi programın için başlangıç)
// Bir analog değeri panelde gösterir, panelden bir LED yakar. Pinleri kendi kartına göre değiştir.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → "Kendi programım" → "Programımı yükledim, devam"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bütün komutlar: https://makerhex.com/kendi-programin/komutlar
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  const uint8_t ANALOG_PINI = A0;   const int ANALOG_EN_BUYUK = 1023;
  const uint8_t LED_PINI = LED_BUILTIN; const MakerHexRelay LED_YONU = MH_ACTIVE_LOW;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  const uint8_t ANALOG_PINI = 1;    const int ANALOG_EN_BUYUK = 4095;
  const uint8_t LED_PINI = 8;       const MakerHexRelay LED_YONU = MH_ACTIVE_LOW;
#elif defined(ARDUINO_ARCH_RP2040)
  const uint8_t ANALOG_PINI = 26;   const int ANALOG_EN_BUYUK = 1023;
  const uint8_t LED_PINI = LED_BUILTIN; const MakerHexRelay LED_YONU = MH_ACTIVE_HIGH;
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  const uint8_t ANALOG_PINI = 1;    const int ANALOG_EN_BUYUK = 4095;
  const uint8_t LED_PINI = LED_BUILTIN; const MakerHexRelay LED_YONU = MH_ACTIVE_HIGH;   // DevKitC: renkli LED (GPIO 48)
#else
  const uint8_t ANALOG_PINI = 34;   const int ANALOG_EN_BUYUK = 4095;   // Wi-Fi açıkken yalnız GPIO 32–39
  const uint8_t LED_PINI = 2;       const MakerHexRelay LED_YONU = MH_ACTIVE_HIGH;
#endif

MakerHex mh;

void setup() {
  Serial.begin(115200);

  // 1) Panele ne göndereceğini tanıt: anahtar, etiket, birim, ondalık, en küçük, en büyük
  mh.sensor("deger", "Ölçüm", "%", 0, 0, 100);

  // 2) Panelden kontrol edeceğin çıkış: anahtar, pin, yön, durum değişkeni, etiket
  mh.output("led", LED_PINI, LED_YONU, "led_durum", "LED");

  mh.begin();   // Wi-Fi ve MakerHex bilgileri kurulumda girilir, kartta saklanır
}

void loop() {
  mh.loop();    // Her turda çağır. delay() kullanma; bekleme için millis() kullan.

  // 3) Ölç ve kaydet. Kütüphane paketinin aralığında gönderir.
  int ham = analogRead(ANALOG_PINI);
  mh.set("deger", map(ham, 0, ANALOG_EN_BUYUK, 0, 100));
}
