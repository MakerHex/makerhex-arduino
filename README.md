# MakerHex Arduino Kütüphanesi

ESP32, ESP32-C3, ESP8266 ve Raspberry Pi Pico 2 W kartlarını [MakerHex](https://makerhex.com) paneline bağlayan resmi kütüphane. Koda şifre yazmazsın; panel kendiliğinden kurulur.

> **Durum: v0.2.0, yayın öncesi.** Kod bilgisayarda test edildi; gerçek kart testleri sürüyor.

```cpp
#include <MakerHex.h>
#include <DHT.h>

MakerHex mh;
DHT dht(4, DHT11);

void setup() {
  Serial.begin(115200);
  dht.begin();
  mh.sensor("sicaklik", "Sıcaklık", "°C", 1);        // panele tanıt: etiket, birim
  mh.output("fan", 26, MH_ACTIVE_LOW, "fan_durum", "Fan");   // panelden aç/kapa
  mh.begin();                                         // bilgi yok: kurulumda girilir
}

void loop() {
  mh.loop();
  mh.set("sicaklik", dht.readTemperature());
}
```

## Üç adımda kurulum

1. **Kodu karta yükle.** Arduino IDE'de bir örnek aç ve yükle. İleride makerhex.com'da "Kartıma yükle" düğmesiyle Arduino IDE gerekmeyecek.
2. **Kartı eşleştir.** İki yoldan biri:
   - **Bilgisayarda (Chrome / Edge):** makerhex.com → Cihazlar → **Kartıma yükle** → örneği seç (kendi kodunsa **Kendi programım**) → **Kartımda MakerHex programı zaten yüklü**. Kart USB'ye takılıyken WiFi adını ve şifresini yaz; sayfa eşleştirme kodunu kendisi alır ve karta gönderir.
   - **Telefonda:** Kart ilk açılışta **`MakerHex-XXXX`** adında bir WiFi ağı açar (şifre: **`makerhex`**). Bu ağa bağlan; açılan sayfaya WiFi bilgilerini ve paneldeki **Kolay ekle** ekranından aldığın **eşleştirme kodunu** (`MHX-XXXX-XXXX`, 60 dk geçerli) yaz.
3. **Paneli aç.** Kart MakerHex'e bağlanır, değişkenler ve panel kendiliğinden oluşur.

WiFi şifren yalnız kartta saklanır, MakerHex'e gönderilmez. Kayıtlı bilgileri silmek için kartın **BOOT** tuşuna (Pico'da BOOTSEL) **5 saniye** bas.

## Neler hazır geliyor

- **Şifreli bağlantı:** `mqtt.makerhex.com:8883`, TLS ve sertifika doğrulaması. Let's Encrypt kök sertifikaları (ISRG Root X1 ve X2) kütüphanenin içinde. Doğrulamayı kapatan bir seçenek yok.
- **Kendini tanıtan cihaz:** `sensor()`, `output()`, `slider()` gibi tanımlar, bağlanınca panele bir tanıtım mesajı (`{önek}/meta`) olarak gider. Panel doğru etiketi, birimi ve bileşeni (gösterge, anahtar, kaydırıcı) kendisi seçer.
- **Saat (NTP) ve yeniden bağlanma:** WiFi koparsa 10 sn'de, MakerHex bağlantısı koparsa 5 sn'de bir yeniden dener.
- **Elektrik kesintisine dayanıklı:** Modem karttan geç açılırsa kart kurulum ağına takılı kalmaz; 5 dakika sonra kayıtlı WiFi'yi yeniden dener.
- **Paketine uygun gönderim:** `set()` ile verdiğin değerleri biriktirir, paketinin izin verdiği aralıkta hepsini **tek mesajda** gönderir. Aralık eşleştirmede sunucudan gelir.
- **Okunamayan değer gönderilmez:** Sensör `NaN` döndürürse o değer atlanır, seri porta bir kez uyarı yazılır.
- **Güvenli çıkış:** `output()` ile tanımlanan çıkışlar açılışta kapalı başlar, **WiFi veya MakerHex bağlantısı koptuğu anda** kapanır.
- **Kilitlenme yok:** Altında düz MQTT (PubSubClient) çalışır. Kütüphaneyi kullanmak zorunda değilsin; [düz MQTT örnekleri](https://makerhex.com/ornekler) geçerliliğini korur.

## Arduino IDE kurulumu

1. Kart paketini kur:
   - **ESP32 / ESP32-C3:** "esp32" (Espressif Systems). ESP32-C3'te **Araçlar → USB CDC On Boot → Enabled** seç.
   - **ESP8266:** "esp8266" (ESP8266 Community).
   - **Pico 2 W:** Tercihler'e `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json` ekle, "Raspberry Pi Pico/RP2040/RP2350" paketini kur, kart olarak **Raspberry Pi Pico 2W** seç.
2. **Kütüphane Yöneticisi**'nden **PubSubClient** (Nick O'Leary) kur.
3. MakerHex kütüphanesini kur: Kütüphane Yöneticisi'nde "MakerHex" *(kayıt tamamlanınca)* ya da ZIP dosyasıyla (**Taslak → Kütüphane Ekle → .ZIP Kitaplığı Ekle**).
4. **Dosya → Örnekler → MakerHex** altından bir örnek aç ve yükle.

## Örnekler

| Örnek | Ne yapar | Ek kütüphane |
|---|---|---|
| `000_BosSablon` | Kendi programın için başlangıç: bir ölçüm, bir çıkış | — |
| `001_IlkBaglanti` | Çalışma süresini gönderir, karttaki LED'i panelden yakar | — |
| `002_KartSagligi` | Kablo yok. Kartın Wi‑Fi sinyalini, boş belleğini ve ne kadar süredir açık olduğunu panelde izle. | — |
| `003_LedParlaklik` | Paneldeki kaydırıcıyla LED'in parlaklığını yüzde yüzde ayarla. | — |
| `004_ButonSayaci` | Butona her basışını say, panelde anında gör; panelden sayacı sıfırla. | — |
| `005_DokunmatikAnahtar` | Dokunmatik butona dokununca karttaki LED yanıp söner; durumu panelde görürsün, panelden de değiştirirsin. | — |
| `006_KapiSensoru` | Kapıya bir reed anahtar ve mıknatıs koy; açılınca panelde anında gör, kaç kez açıldığını say. | — |
| `007_UzaktanZil` | Paneldeki düğmeyle buzzer'ı üç kez öttür, tonunu kaydırıcıyla ayarla. | — |
| `008_DHT11_SicaklikNem` | DHT11/DHT22 sıcaklık ve nem | DHT sensor library, Adafruit Unified Sensor |
| `009_AM2301_DisOrtam` | Kablolu AM2301 sensörüyle balkonun ya da serinin sıcaklığını ve nemini panelde izle. | DHT sensor library (Adafruit), Adafruit Unified Sensor |
| `010_DS18B20_SuSicakligi` | DS18B20 sondasını suya ya da toprağa daldır; sıcaklığı panelde izle. | OneWire, DallasTemperature |
| `011_BH1750_Isik` | Odanın ne kadar aydınlık olduğunu lüks cinsinden ölç; karanlık mı aydınlık mı panelde gör. | BH1750 (Christopher Laws) |
| `012_ToprakNemi` | Saksının toprağı kuru mu ıslak mı? Nemi yüzde olarak panelde izle, sensörünü kendin ayarla. | — |
| `013_PIR_Hareket` | Odada biri hareket edince panelde anında gör, gün içinde kaç kez hareket olduğunu say. | — |
| `016_RoleIleLamba` | Paneldeki anahtarla röleyi aç kapa; 12 V lamba ya da LED şeridi telefondan yak. | — |
| `028_AkilliSaksi` | Toprak nemi yüzdesi + pompa rölesi | — |
| `Ekstra_GPS_Konum` | GPS konumu (harita bileşeni), yalnız ESP32 | TinyGPSPlus |
| `Ekstra_ElleBilgiYazarak` | Eşleştirme yerine bilgileri koda yazma (ayrıntılı yol) | — |

Örnek numaraları makerhex.com/ornekler sayfasındaki numaralarla aynıdır. Pin numaraları her örneğin başında kart başına bir tabloda (ESP32, ESP32-C3, ESP8266, Pico 2 W). 30 örneklik eğitim serisi: [makerhex.com/ornekler](https://makerhex.com/ornekler).

## Ortak pin haritası

Bütün örneklerde aynı iş aynı pindedir; böylece örnekleri birleştirirken çakışma olmaz.

| Ne | ESP32 | ESP32-C3 | ESP8266 | Pico 2 W |
|---|---|---|---|---|
| Dijital giriş (buton, anahtar, PIR, dokunmatik) | D27 | 3 | D5 | GP14 (pin 19) |
| LED / PWM çıkış | D25 | 5 | D6 | GP16 (pin 21) |
| Buzzer | D32 | 6 | D8 | GP17 (pin 22) |
| Röle | D26 | 7 | D0 | GP15 (pin 20) |
| 1-Wire (DS18B20) | D33 | 10 | D7 | GP18 (pin 24) |
| Analog giriş | D34 | 1 | A0 | GP26 (pin 31) |
| DHT11 / AM2301 | D4 | 4 | D2 | GP4 (pin 6) |
| I2C SDA | D21 | 8 | D2 | GP4 (pin 6) |
| I2C SCL | D22 | 9 | D1 | GP5 (pin 7) |

## Komutlar

**Başlatma**

| Komut | Açıklama |
|---|---|
| `mh.begin()` | Kolay yol. Bilgiler kartta saklanır; yoksa kurulum başlar. |
| `mh.begin(wifiAdi, wifiSifre, mqttKullanici, mqttSifre, topicOneki)` | Elle yol: bilgileri koda yazarsın (`Ekstra_ElleBilgiYazarak`). |
| `mh.loop()` | `loop()` içinde her turda çağır. Uzun `delay()` kullanma. |
| `mh.setExample("001-ilk-baglanti")` | Panel cihaz sayfasında hangi örnek olduğunu gösterir. |
| `mh.setInterval(saniye)` | Düzenli gönderim aralığını elle ver. Verilmezse paketinin aralığı kullanılır, en az 5 sn. Paketin izin verdiğinden kısa olamaz. Kütüphane mesaj sınırını kendisi gözetir; `sendNow()` çok sık çağrılsa da sınır aşılmaz. |
| `mh.resetSettings()` | Kayıtlı bilgileri siler ve kartı yeniden başlatır. |
| `mh.setResetButton(pin)` | Sıfırlama tuşu (varsayılan BOOT). `-1` kapatır. |

**Panele tanıtma** (isteğe bağlı ama önerilir; `begin()`'den önce)

| Komut | Paneldeki bileşen |
|---|---|
| `mh.sensor("sicaklik", "Sıcaklık", "°C", 1, -10, 50)` | Gösterge + grafik (ondalık, en az, en çok isteğe bağlı) |
| `mh.status("kapi", "Kapı", "Açık", "Kapalı")` | Durum lambası |
| `mh.info("kart", "Son okunan kart")` | Metin kartı |
| `mh.output("led", pin, MH_ACTIVE_HIGH, "led_durum", "LED")` | Anahtar + durum lambası; pin kütüphanece sürülür |
| `mh.slider("parlaklik", "Parlaklık", 0, 100, fonksiyon)` | Kaydırıcı |
| `mh.button("zil", "Zil çal", fonksiyon)` | Basmalı düğme: her basışta 1 gelir |
| `mh.toggle("fan", "Fan", fonksiyon, "Açık", "Kapalı")` | Aç/kapa anahtarı: 1 ya da 0 gelir; konumu `mh.set("fan", durum)` ile göster |
| `mh.textInput("mesaj", "Ekran mesajı", fonksiyon)` | Metin gönderme kutusu |

Fonksiyon biçimi: `void f(const char* ad, const char* metin, float sayi)`. Tanıtılmayan değişkenler de gönderilir; panel onları sade değer kartı olarak ekler.

**Veri ve komut**

| Komut | Açıklama |
|---|---|
| `mh.set("ad", deger)` | Değeri kaydeder: `float`/`double` (ondalık: `mh.set("sicaklik", t, 1)`), `int`, `long`, `unsigned long`, `bool` (1/0), metin. |
| `mh.location(enlem, boylam)` | `enlem` ve `boylam` gönderir. Geçersiz konum (0,0) gönderilmez. |
| `mh.remove("ad")` / `mh.sendNow()` | Göndermeyi bırak / bekleyenleri ilk fırsatta gönder. |
| `mh.onCommand("ad", fonksiyon)` | Panelden gelen değeri tanıtım yapmadan işle. |
| `mh.onSafeState(fonksiyon)` | Bağlantı koptuğunda kendi güvenli durum işlemin. |
| `mh.outputState("ad")` / `mh.connected()` / `mh.inSetup()` | Çıkış durumu / bağlı mı / kurulumda mı. |
| `mh.setDebug(nullptr)` / `mh.setLogSends(false)` | Seri port mesajlarını kapatır / gönderim mesajlarını kısar. |

**Röle yönü:** Hazır röle modüllerinin çoğu LOW ile çeker → `MH_ACTIVE_LOW`. LED, transistör veya MOSFET için `MH_ACTIVE_HIGH`.

## Sınırlar

- En fazla 16 gönderilen değişken, 8 komut değişkeni, 20 tanıtılan değişken; değişken adı en fazla 31 karakter (`a-z`, `0-9`, `_`); mesaj en fazla 1 KB. Gerekirse kütüphaneyi eklemeden önce `#define MAKERHEX_MAX_VALUES 24` gibi değiştirilebilir.
- ESP8266 ve Pico'da bilgiler EEPROM alanında (ilk 1100 bayt) saklanır; programın EEPROM kullanıyorsa bu alanın dışında kal.
- Sıfırlama tuşu ESP32 ve ESP8266'da GPIO 0, ESP32-C3'te GPIO 9. Bu pinlere başka bir şey bağlıyorsan `mh.setResetButton(-1)`.
- Deneyap Kart ESP32 tabanlıdır, çalışması beklenir ama henüz test edilmedi. Arduino Uno R4 WiFi sonraki sürümde.
- Kurulum sayfasını istemiyorsan (daha küçük program): kütüphaneyi eklemeden önce `#define MAKERHEX_NO_PORTAL`. Bu durumda kurulum yalnız tarayıcıdan, USB ile yapılır.

## Sorun giderme

Seri Port Ekranı'nı **115200** baud ile aç. Kütüphane her adımı `[MakerHex]` ile başlayan satırlarla yazar.

| Mesaj | Anlamı |
|---|---|
| `KURULUM: ... 'MakerHex-XXXX' WiFi agina baglan` | Kayıtlı bilgi yok; yukarıdaki "Kartı eşleştir" adımı. |
| `WiFi'ye baglanilamadi` | Ağ adı veya şifre yanlış ya da modem kapalı. Kurulum ağı 5 dk açılır, sonra kart yeniden dener. ESP kartları yalnız 2,4 GHz ağlara bağlanır. |
| `Saat bekleniyor (NTP)...` uzun sürüyor | İnternet erişimi yok veya NTP (UDP 123) engelli. |
| `Eslestirme kodu gecersiz ya da suresi dolmus` | Panelden yeni kod al (60 dk geçerli, tek kullanımlık). |
| `Bu kart panelde hala cevrimici gorunuyor` | Aynı kart az önce bağlıydı. Kart birkaç dakika içinde kendiliğinden tekrar dener; bir şey yapman gerekmez. |
| `Paketindeki cihaz siniri dolu` | Panelde bir cihazı sil ya da paketini yükselt. |
| `Baglanamadi (kod -2)` | Sunucuya ulaşılamadı: internet, port 8883 engeli veya sertifika/saat sorunu. |
| `Baglanamadi (kod 4)` veya `(kod 5)` | Şifre reddedildi: cihaz panelde silinmiş ya da erişimi kapatılmış. BOOT tuşuna 5 sn basıp yeniden eşleştir. |
| `'nem' okunamadi (NaN)` | Sensör bağlantısını kontrol et; değer gönderilmiyor. |

## Tarayıcıdan kurulum protokolü (geliştiriciler için)

Kart seri portta (115200 baud) şu satırları anlar. makerhex.com kurulum sayfası bunları Web Serial ile gönderir.

| Gelen satır | Yanıt |
|---|---|
| `MHX PING` | `MHX PONG makerhex-arduino/0.2.0 <kart> <örnek> <MAC> <durum>` |
| `MHX CFG {"s":"WiFi","p":"şifre","c":"MHX-XXXX-XXXX","n":"Cihaz adı"}` | `MHX OK` (kart kaydeder ve yeniden başlar) ya da `MHX ERR <WIFI_SSID / WIFI_PASS / CODE_FORMAT / CODE_REQUIRED / MANUAL_MODE / STORAGE / TOO_LONG>` |
| `MHX RESET` | `MHX OK`, bilgiler silinir, kart yeniden başlar |

Kart ilerledikçe `MHX STATE <setup|wifi|time|claim|mqtt|online>` ve hata olunca `MHX FAIL <wifi_auth|wifi_notfound|claim_invalid|claim_limit|claim_online|claim_net|mqtt_auth>` yazar. Kod `c` verilmezse yalnız WiFi bilgisi değişir (kart daha önce eşleştirildiyse).

## Geliştiriciler için

- `test/run_tests.sh`: Kütüphane mantığını bilgisayarda sahte (mock) Arduino sınıflarıyla test eder (86 kontrol). Gerçek kart testinin yerini tutmaz.
- GitHub Actions her değişiklikte örnekleri ESP32, ESP32-C3, ESP8266 ve Pico 2 W için gerçek derleyiciyle derler ve Arduino kütüphane kurallarını kontrol eder.

## Güvenlik notu

MakerHex hayati veya kritik güvenlik gerektiren sistemlerin kontrolünde kullanılamaz. Kütüphanenin güvenli durum davranışı internet bağlantısına bağlı bir kolaylıktır; kritik işlemler için cihaz üzerinde yerel koruma (sigorta, sınır anahtarı, zamanlayıcı) kullan. Kurulum ağının şifresi (`makerhex`) herkesçe bilinir; ağ yalnız kurulum sırasında açıktır.

## Lisans

MIT — bkz. [LICENSE](LICENSE).

---

## English

Official Arduino library for [MakerHex](https://makerhex.com), a Turkish IoT dashboard. Supports ESP32, ESP32-C3, ESP8266 and Raspberry Pi Pico (2) W. No credentials in code: the board is set up from the browser over USB (Web Serial) or through a `MakerHex-XXXX` captive portal with a one-time pairing code, and stores its settings on the board. Variables describe themselves (`sensor()`, `output()`, `slider()`...) so the dashboard builds itself. TLS MQTT with built-in root certificates, NTP, automatic reconnect, plan-aware batched JSON sending and safe output state on disconnect. Plain MQTT (PubSubClient) underneath. Examples are commented in Turkish. MIT licensed.
