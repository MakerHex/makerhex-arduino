// MakerHex — Ekstra: GPS ile konum (harita bileşeni)
// Yalnız ESP32. Bağlantı: GPS (NEO-6M) TX → GPIO 16, RX → GPIO 17, VCC → 3V3/5V (modüle göre), GND → GND
// Ek kütüphane: "TinyGPSPlus" (Mikal Hart)
// GPS ilk konumu açık havada birkaç dakikada bulur; bulana kadar konum gönderilmez.
// Panelde: Cihaz → Konum → "Cihazdan gelen konum": enlem ve boylam.
// Bir araç veya kişinin taşıdığı cihazın konumu kişisel veri olabilir; ilgilileri bilgilendir.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle.
//   2) Bilgisayarda Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#if !defined(ESP32)
  #error "Bu ornek yalniz ESP32 icindir."
#endif

#include <MakerHex.h>
#include <TinyGPSPlus.h>

MakerHex mh;
TinyGPSPlus gps;
HardwareSerial gpsSeri(2);

void setup() {
  Serial.begin(115200);
  gpsSeri.begin(9600, SERIAL_8N1, 16, 17);
  mh.setExample("gps-konum");
  mh.sensor("enlem", "Enlem", "°", 6);
  mh.sensor("boylam", "Boylam", "°", 6);
  mh.sensor("hiz", "Hız", "km/sa", 1, 0, 200);
  mh.sensor("uydu_sayisi", "Uydu sayısı", nullptr, 0);
  mh.begin();
}

void loop() {
  mh.loop();
  while (gpsSeri.available()) gps.encode(gpsSeri.read());
  if (gps.location.isValid() && gps.location.age() < 5000) {
    mh.location(gps.location.lat(), gps.location.lng());
    mh.set("hiz", gps.speed.kmph(), 1);
  } else {
    mh.location(0, 0);   // Geçersiz: konum gönderilmez
  }
  if (gps.satellites.isValid()) mh.set("uydu_sayisi", (int)gps.satellites.value());
}
