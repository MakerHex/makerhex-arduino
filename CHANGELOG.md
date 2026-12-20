# Değişiklikler

## 0.2.2

- Yeni örnek: `00_BosSablon` (kendi programın için başlangıç: bir ölçüm, bir çıkış, kart başına pin tablosu).
- Örneklerdeki ve README'deki kurulum yolu yeni "Kartıma yükle" sihirbazına göre güncellendi.

## 0.2.1
- Eşleştirmede HTTP 423 (`DEVICE_ONLINE`): aynı kart panelde hâlâ çevrimiçi görünüyorsa `MHX FAIL claim_online` yazılır, 30 sn arayla kendiliğinden tekrar denenir.

## 0.2.0 — kolay kurulum (yayın öncesi, kart testi bekliyor)
- **Bilgisiz başlatma:** `mh.begin()` — WiFi ve MakerHex bilgileri koda yazılmaz, kartta saklanır
  (ESP32: Preferences, ESP8266 ve Pico: EEPROM).
- **Eşleştirme kodu:** panelden alınan `MHX-XXXX-XXXX` koduyla kart kendini MakerHex'e tanıtır;
  MQTT bilgileri sunucudan alınır (`/api/provision/claim`). WiFi şifresi sunucuya gönderilmez.
- **Tarayıcıdan kurulum:** seri port üzerinden `MHX CFG / PING / RESET` komutları ve
  `MHX STATE` / `MHX FAIL` durum satırları (makerhex.com kurulum sayfası için).
- **Kurulum WiFi ağı:** bilgi yoksa ya da WiFi'ye 60 sn bağlanılamazsa `MakerHex-XXXX` ağı açılır
  (şifre `makerhex`); kayıtlı bilgi varsa 5 dk sonra kapanıp yeniden dener (elektrik kesintisinde modem geç açılırsa takılmaz).
- **Sıfırlama:** BOOT tuşuna 5 sn basınca bilgiler silinir (ESP32, ESP32-C3, ESP8266, Pico BOOTSEL).
- **Panele tanıtma (meta):** `sensor()`, `status()`, `info()`, `slider()`, `textInput()`, `button()`,
  `output(..., label)`; bağlanınca `{önek}/meta` mesajı. Panel değişkenleri ve bileşenleri kendisi oluşturur.
- **Raspberry Pi Pico W / Pico 2 W** ve **ESP32-C3** desteği.
- Paket aralığı eşleştirmede sunucudan alınır (`setInterval` verilmezse).
- Şifre 10 kez reddedilirse (`mqtt_auth`) deneme dakikada bire iner ve yeniden eşleştirme önerilir.
- Örnekler kolay kuruluma geçti; eski yöntem `06_ElleBilgiYazarak` örneğinde.
- Düzeltme: 03 ve 04 örneklerinde ESP8266'da bulunmayan GPIO 26 kullanılıyordu; kart başına pin tablosu eklendi.


## 0.1.0 — ilk sürüm (yayın öncesi, kart testi bekliyor)
- ESP32 ve ESP8266 desteği
- TLS (ISRG Root X1 + X2 gömülü), NTP, WiFi ve MQTT'ye otomatik yeniden bağlanma
- `set()` ile değerleri biriktirip paket aralığında tek JSON mesajında gönderme; NaN değerleri atlama
- `output()` ile panelden aç/kapa; açılışta ve bağlantı koptuğu anda güvenli (kapalı) durum
- `onCommand()` ile panelden gelen değerleri işleme; `onSafeState()` ile kendi güvenli durum işlemin
- Komut sonrası ve bağlanınca hemen bildirim (en fazla 3 mesajlık kısa esneklik payı)
- `location()` ile `enlem` / `boylam` gönderme (geçersiz konum gönderilmez)
- 5 örnek: ilk bağlantı, DHT, röle, toprak nemi + pompa, GPS
