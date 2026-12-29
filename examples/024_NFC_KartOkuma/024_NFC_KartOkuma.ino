// MakerHex — 024: NFC kart okuma ve kayıt
// PN532 (I2C) ile NFC kart okuma ve kayıt.
// Ek kütüphane: "Adafruit PN532"
//
// Bağlantı (PN532):
//   VCC → ESP32 3V3 · C3 3.3 · ESP8266 3V · Pico 3V3(OUT) (pin 36) · S3 3V3
//   GND → ESP32 GND · C3 G · ESP8266 G · Pico GND (pin 38) · S3 GND
//   SDA → ESP32 D21 · C3 8 · ESP8266 D2 · Pico GP4 (pin 6) · S3 5
//   SCL → ESP32 D22 · C3 9 · ESP8266 D1 · Pico GP5 (pin 7) · S3 6
//   PN532 kartındaki iki küçük anahtarı I2C konumuna getir: 1. anahtar ON (1), 2. anahtar OFF (0).
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/024-nfc-kart-okuma
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

// I2C pinleri kartın varsayılanıdır:
//   ESP32: SDA 21, SCL 22 · ESP32-C3: SDA 8, SCL 9 · ESP8266: SDA D2, SCL D1 · Pico 2 W: SDA GP4, SCL GP5

#include <Wire.h>
#include <Adafruit_PN532.h>

MakerHex mh;
Adafruit_PN532 nfc(255, 255, &Wire);    // IRQ ve RESET bağlı değil (255 = yok)
bool okuyucuHazir = false;
char kayitlar[10][15];                  // En fazla 10 kart, UID en fazla 7 bayt = 14 harf
int kayitSayisi = 0;
bool kayitModu = false;
long okumaSayisi = 0;
char sonKart[15] = "";
unsigned long sonOkumaZamani = 0, sonDeneme = 0;

void uidMetni(const uint8_t* uid, uint8_t uzunluk, char* hedef) {
  const char* hex = "0123456789ABCDEF";
  for (uint8_t i = 0; i < uzunluk && i < 7; i++) {
    hedef[i * 2] = hex[uid[i] >> 4];
    hedef[i * 2 + 1] = hex[uid[i] & 0x0F];
  }
  hedef[(uzunluk < 7 ? uzunluk : 7) * 2] = '\0';
}

bool kayitli(const char* uid) {
  for (int i = 0; i < kayitSayisi; i++) if (strcmp(kayitlar[i], uid) == 0) return true;
  return false;
}

void kaydetKomut(const char* a, const char* m, float s) {
  if (s != 1) return;
  kayitModu = true;
  mh.set("durum", "Kaydedilecek kartı okut");
  mh.sendNow();
}

void silKomut(const char* a, const char* m, float s) {
  if (s != 1) return;
  kayitSayisi = 0;
  mh.set("kayitli_sayisi", kayitSayisi);
  mh.set("durum", "Kayıtlar silindi");
  mh.sendNow();
}

void setup() {
  Serial.begin(115200);
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setPins(5, 6);                   // Zapikko taşıyıcı kart: sensör soketi SDA 5, SCL 6
#endif
  Wire.begin();
  nfc.begin();
  okuyucuHazir = nfc.getFirmwareVersion() != 0;
  if (okuyucuHazir) nfc.SAMConfig();
  else Serial.println("PN532 bulunamadı: anahtarlar I2C konumunda mı, SDA/SCL doğru mu?");
  mh.setExample("024-nfc-kart-okuma");
  mh.info("son_kart", "Son okunan kart");
  mh.status("kayitli", "Kart kayıtlı mı", "Evet", "Hayır");
  mh.sensor("okuma_sayisi", "Okuma sayısı", nullptr, 0);
  mh.info("durum", "Durum");
  mh.button("kaydet", "Sonraki kartı kaydet", kaydetKomut);
  mh.button("sil", "Kayıtları sil", silKomut);
  mh.sensor("kayitli_sayisi", "Kayıtlı kart sayısı", nullptr, 0, 0, 10);
  mh.begin();
  mh.set("okuma_sayisi", okumaSayisi);
  mh.set("kayitli_sayisi", kayitSayisi);
  mh.set("durum", okuyucuHazir ? "Kart bekleniyor" : "Okuyucu bulunamadı");
}

void loop() {
  mh.loop();
  if (!okuyucuHazir || millis() - sonDeneme < 250) return;
  sonDeneme = millis();
  uint8_t uid[7], uzunluk = 0;
  if (!nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uzunluk, 50)) return;
  char kart[15];
  uidMetni(uid, uzunluk, kart);
  if (strcmp(kart, sonKart) == 0 && millis() - sonOkumaZamani < 2000) { sonOkumaZamani = millis(); return; }   // aynı kart üstte duruyor
  strcpy(sonKart, kart);
  sonOkumaZamani = millis();
  okumaSayisi++;
  if (kayitModu) {
    kayitModu = false;
    if (!kayitli(kart) && kayitSayisi < 10) strcpy(kayitlar[kayitSayisi++], kart);
    mh.set("kayitli_sayisi", kayitSayisi);
    mh.set("durum", kayitSayisi >= 10 ? "Kayıt dolu (10)" : "Kart kaydedildi");
  } else {
    mh.set("durum", "Kart okundu");
  }
  Serial.print("Kart: "); Serial.println(kart);
  mh.set("son_kart", kart);
  mh.set("kayitli", kayitli(kart));
  mh.set("okuma_sayisi", okumaSayisi);
  mh.sendNow();
}
