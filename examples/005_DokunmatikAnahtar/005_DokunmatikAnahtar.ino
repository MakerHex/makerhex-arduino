// MakerHex — 005: Dokunmatik anahtar ile LED
// Dokunmatik butona her dokunuşta karttaki LED yanar ya da söner.
//
// Bağlantı (Dokunmatik buton (TTP223)):
//   I/O (SIG) → ESP32 D27 · C3 3 · ESP8266 D5 · Pico GP14 (pin 19) · S3 5
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   Karttaki dahili LED kullanılır; ayrı LED gerekmez.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/005-dokunmatik-anahtar
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

#if defined(ESP8266)
  #define DOKUNMA_PINI 14         // D5
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define DOKUNMA_PINI 3          // 3
#elif defined(ARDUINO_ARCH_RP2040)
  #define DOKUNMA_PINI 14         // GP14 (pin 19)
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define DOKUNMA_PINI 5          // 5
#else                            // ESP32 (WROOM)
  #define DOKUNMA_PINI 27         // D27
#endif

#if defined(ESP8266)
  #define LED_PINI LED_BUILTIN            // D4, ters çalışır
  const bool LED_TERS = true;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define LED_PINI 8                      // SuperMini mavi LED, ters çalışır
  const bool LED_TERS = true;
#elif defined(ARDUINO_ARCH_RP2040)
  #define LED_PINI LED_BUILTIN            // Pico 2 W üstündeki LED
  const bool LED_TERS = false;
#else
  #define LED_PINI 2                      // Çoğu ESP32 kartında dahili LED
  const bool LED_TERS = false;
#endif

MakerHex mh;
bool dokunuluyor = false;
bool ledYanik = false;
unsigned long sonDegisim = 0;

void ledYaz(bool yanik) {
  ledYanik = yanik;
  digitalWrite(LED_PINI, (yanik != LED_TERS) ? HIGH : LOW);
  mh.set("led", ledYanik);
}

void ledDegistirKomut(const char* anahtar, const char* metin, float sayi) {
  if (sayi != 1) return;
  ledYaz(!ledYanik);
  mh.sendNow();
}

void setup() {
  Serial.begin(115200);
  pinMode(DOKUNMA_PINI, INPUT);
  pinMode(LED_PINI, OUTPUT);
  mh.setExample("005-dokunmatik-anahtar");
  mh.status("dokunma", "Dokunma", "Var", "Yok");
  mh.status("led", "LED", "Yanık", "Sönük");
  mh.button("led_degistir", "LED'i değiştir", ledDegistirKomut);
  mh.begin();
  ledYaz(false);
  mh.set("dokunma", false);
}

void loop() {
  mh.loop();
  bool simdi = digitalRead(DOKUNMA_PINI) == HIGH;
  if (simdi != dokunuluyor && millis() - sonDegisim >= 50) {
    sonDegisim = millis();
    dokunuluyor = simdi;
    mh.set("dokunma", dokunuluyor);
    if (dokunuluyor) ledYaz(!ledYanik);   // Her dokunuşta değiştir
    mh.sendNow();
  }
}
