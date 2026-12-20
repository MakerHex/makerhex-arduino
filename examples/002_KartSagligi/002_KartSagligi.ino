// MakerHex — 002: Kartın sağlık raporu: Wi‑Fi sinyali ve bellek
// Kart kendi durumunu gönderir: Wi‑Fi sinyali, boş bellek, çalışma süresi.
// Bağlantı: yok, yalnız kart.
//
// KURULUM (bir kez, kod yazmadan):
//   1) Bu kodu karta yükle. Seri Port Ekranı açıksa kapat.
//   2) Chrome/Edge ile makerhex.com → Cihazlar → "Kartıma yükle" → bu örneği seç → "Kartımda MakerHex programı zaten yüklü"
//      YA DA telefonla "MakerHex-XXXX" WiFi ağına bağlan (şifre: makerhex) ve açılan sayfayı doldur.
//   3) Değişkenler ve panel kendiliğinden oluşur. Bilgileri silmek için BOOT tuşuna 5 sn bas.
//
// Bağlantı şeması ve anlatım: https://makerhex.com/ornekler/002-kart-sagligi
// MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz.

#include <MakerHex.h>

MakerHex mh;
unsigned long sonOlcum = 0;

#if defined(ARDUINO_ARCH_RP2040)
  #define BOS_BELLEK() rp2040.getFreeHeap()
#else
  #define BOS_BELLEK() ESP.getFreeHeap()
#endif

const char* sinyalDurumu(int dbm) {
  if (dbm >= -60) return "Çok iyi";
  if (dbm >= -70) return "İyi";
  if (dbm >= -80) return "Zayıf";
  return "Çok zayıf";
}

void setup() {
  Serial.begin(115200);
  mh.setExample("002-kart-sagligi");
  mh.sensor("wifi_sinyal", "Wi-Fi sinyali", "dBm", 0, -100, -30);
  mh.info("sinyal_durumu", "Sinyal durumu");
  mh.sensor("bos_bellek", "Boş bellek", "KB", 0);
  mh.sensor("calisma_suresi", "Çalışma süresi", "dk", 0);
  mh.begin();
}

void loop() {
  mh.loop();
  if (millis() - sonOlcum >= 5000) {
    sonOlcum = millis();
    if (mh.connected()) {
      int dbm = WiFi.RSSI();
      mh.set("wifi_sinyal", dbm);
      mh.set("sinyal_durumu", sinyalDurumu(dbm));
    }
    mh.set("bos_bellek", (long)(BOS_BELLEK() / 1024));
    mh.set("calisma_suresi", (long)(millis() / 60000UL));
  }
}
