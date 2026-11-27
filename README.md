# MakerHex Arduino Kütüphanesi

ESP32 ve ESP8266 kartlarını [MakerHex](https://makerhex.com) paneline birkaç satırla bağlayan resmi kütüphane.

> **Durum: v0.1.0, yayın öncesi.** Kod bilgisayarda test edildi; gerçek kart testleri sürüyor.

```cpp
#include <MakerHex.h>
#include <DHT.h>

MakerHex mh;
DHT dht(4, DHT11);

void setup() {
  dht.begin();
  mh.output("fan", 26, MH_ACTIVE_LOW, "fan_durum");   // panelden aç/kapa
  mh.begin("WIFI_ADI", "WIFI_SIFRE", "MQTT_KULLANICI", "MQTT_SIFRE", "TOPIC_ONEKI");
}

void loop() {
  mh.loop();
  mh.set("sicaklik", dht.readTemperature());
  mh.set("nem", dht.readHumidity());
}
```

## Neler hazır geliyor

- **Şifreli bağlantı:** `mqtt.makerhex.com:8883`, TLS ve sertifika doğrulaması. Let's Encrypt kök sertifikaları (ISRG Root X1 ve X2) kütüphanenin içinde. Sertifika doğrulamasını kapatan bir seçenek yok.
- **Saat (NTP) ve yeniden bağlanma:** WiFi koparsa 10 sn'de, MakerHex bağlantısı koparsa 5 sn'de bir yeniden dener; bağlanınca komut konularına yeniden abone olur.
- **Paketine uygun gönderim:** `set()` ile verdiğin değerleri biriktirir, paket aralığında hepsini **tek mesajda** gönderir. `loop()` içinde istediğin kadar sık `set()` çağırabilirsin; mesaj sınırını aşmazsın.
- **Okunamayan değer gönderilmez:** Sensör `NaN` döndürürse o değer atlanır ve seri porta bir kez uyarı yazılır.
- **Güvenli çıkış:** `output()` ile tanımlanan röle, pompa, fan gibi çıkışlar açılışta kapalı başlar ve **WiFi veya MakerHex bağlantısı koptuğu anda** kapanır.
- **Hızlı geri bildirim:** Panelden komut gelince yeni durum hemen bildirilir (kısa süreli esneklik payı içinde).
- **Kilitlenme yok:** Altında düz MQTT (PubSubClient) çalışır. Kütüphaneyi kullanmak zorunda değilsin; [düz MQTT örnekleri](https://makerhex.com/ornekler) geçerliliğini korur.

## Kurulum

1. Arduino IDE'de **ESP32** (Espressif Systems) veya **ESP8266** kart paketini kur.
2. **Kütüphane Yöneticisi**'nden **PubSubClient** (Nick O'Leary) kütüphanesini kur.
3. MakerHex kütüphanesini kur:
   - Kütüphane Yöneticisi'nde "MakerHex" aratarak *(kayıt tamamlanınca)*, ya da
   - Bu deponun ZIP dosyasını indirip **Taslak → Kütüphane Ekle → .ZIP Kitaplığı Ekle**.
4. **Dosya → Örnekler → MakerHex** altından bir örnek aç, en üstteki bilgileri panelden doldur ve yükle.

Bilgileri MakerHex panelinde **Cihazlar → cihazın sayfası**nda bulursun: MQTT kullanıcı adı, şifre ve Topic öneki.

## Örnekler

| Örnek | Ne yapar | Ek kütüphane |
|---|---|---|
| `01_IlkBaglanti` | Çalışma süresini gönderir, dahili LED'i panelden yakar | — |
| `02_DHT_SicaklikNem` | DHT11/DHT22 sıcaklık ve nem | DHT sensor library, Adafruit Unified Sensor |
| `03_RoleKontrol` | Telefondan röle (lamba, priz, fan) | — |
| `04_ToprakNemi_Pompa` | Toprak nemi yüzdesi + pompa rölesi | — |
| `05_GPS_Konum` | GPS konumu (harita bileşeni), yalnız ESP32 | TinyGPSPlus |

## Komutlar

| Komut | Açıklama |
|---|---|
| `mh.begin(wifiAdi, wifiSifre, mqttKullanici, mqttSifre, topicOneki)` | Bağlantıyı başlatır. `setup()` içinde, `output()`/`onCommand()` tanımlarından sonra çağır. |
| `mh.loop()` | `loop()` içinde her turda çağır. Uzun `delay()` kullanma. |
| `mh.setInterval(saniye)` | Gönderim aralığı. Ücretsiz **30**, Maker **5**, Pro ve Ultimate **1**. Varsayılan 30. |
| `mh.set("ad", deger)` | Değeri kaydeder. `float`/`double` (isteğe bağlı ondalık sayısı: `mh.set("sicaklik", t, 1)`), `int`, `long`, `unsigned long`, `bool` (1/0) ve metin. |
| `mh.location(enlem, boylam)` | `enlem` ve `boylam` değişkenlerini gönderir. Geçersiz konum (0,0) gönderilmez. |
| `mh.remove("ad")` | Değişkeni göndermeyi bırakır. |
| `mh.sendNow()` | Bekleyen değerleri ilk fırsatta gönderir. |
| `mh.output("ad", pin, MH_ACTIVE_LOW, "ad_durum")` | Pini panelden aç/kapa yapar. Durum değişkeni (isteğe bağlı) çıkışın gerçek durumunu panele bildirir. |
| `mh.onCommand("ad", fonksiyon)` | Panelden gelen değeri kendin işlersin: `void f(const char* ad, const char* metin, float sayi)`. |
| `mh.onSafeState(fonksiyon)` | Bağlantı koptuğunda kendi güvenli durum işlemin (ör. servo'yu kapat). |
| `mh.outputState("ad")` | Çıkışın şu anki durumu. |
| `mh.connected()` | WiFi ve MakerHex bağlantısı hazır mı. |
| `mh.setDebug(nullptr)` / `mh.setLogSends(false)` | Seri port mesajlarını kapatır / gönderim mesajlarını kısar. |

**Röle yönü:** Hazır röle modüllerinin çoğu LOW ile çeker → `MH_ACTIVE_LOW`. LED, transistör veya MOSFET ile sürülen çıkışlar için `MH_ACTIVE_HIGH`. Röle ters çalışıyorsa yönü değiştir.

**Panelde değişken adları:** `set()`, `output()` ve `onCommand()` içindeki adlar, paneldeki değişkenin **MQTT Topic** değeriyle birebir aynı olmalı. Komut alan değişkenler panelde **yazılabilir** olarak işaretlenmeli.

## Sınırlar (v0.1)

- En fazla 16 gönderilen değişken, 8 komut değişkeni; değişken adı en fazla 31 karakter; mesaj en fazla 1 KB. Gerekirse kütüphaneyi eklemeden önce `#define MAKERHEX_MAX_VALUES 24` gibi değiştirilebilir.
- Desteklenen kartlar: ESP32 ailesi ve ESP8266. Deneyap Kart ESP32 tabanlı olduğu için çalışması beklenir, ancak henüz test edilmedi. Raspberry Pi Pico W ve Arduino Uno R4 WiFi sonraki sürümde.
- Kodda WiFi şifresi yazmadan telefondan kurulum (WiFiManager) sonraki sürümde.

## Sorun giderme

Seri Port Ekranı'nı **115200** baud ile aç. Kütüphane her adımı `[MakerHex]` ile başlayan satırlarla yazar.

| Mesaj | Anlamı |
|---|---|
| `Saat bekleniyor (NTP)...` uzun sürüyor | İnternet erişimi yok veya NTP (UDP 123) engelli. |
| `Baglanamadi (kod -2)` | Sunucuya ulaşılamadı: internet, port 8883 engeli veya sertifika/saat sorunu. |
| `Baglanamadi (kod 4)` veya `(kod 5)` | Kullanıcı adı/şifre hatalı ya da cihazın MQTT erişimi panelde kapatılmış. |
| `'nem' okunamadi (NaN)` | Sensör bağlantısını kontrol et; değer gönderilmiyor. |
| `Mesaj ... bayti asiyor` | Çok fazla değişken veya uzun metin; azalt. |

## Geliştiriciler için

- `test/run_tests.sh`: Kütüphane mantığını bilgisayarda sahte (mock) Arduino sınıflarıyla test eder. Gerçek kart testinin yerini tutmaz.
- GitHub Actions her değişiklikte örnekleri ESP32 ve ESP8266 için gerçek derleyiciyle derler ve Arduino kütüphane kurallarını kontrol eder.

## Güvenlik notu

MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz. Kütüphanenin güvenli durum davranışı internet bağlantısına bağlı bir kolaylıktır; kritik işlemler için cihaz üzerinde yerel koruma (sigorta, sınır anahtarı, zamanlayıcı) kullan.

## Lisans

MIT — bkz. [LICENSE](LICENSE).

---

## English

Official Arduino library for [MakerHex](https://makerhex.com), a Turkish IoT dashboard. Connects ESP32 and ESP8266 boards over TLS MQTT with built-in root certificates, NTP, automatic reconnect, plan-aware batched JSON sending, panel commands and safe output state on disconnect. Plain MQTT (PubSubClient) underneath. See the examples folder; comments are in Turkish. MIT licensed.
