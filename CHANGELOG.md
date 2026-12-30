# Değişiklikler

## 0.3.4

- Kaydırıcı ve sayı komutları: kart o değişkeni zaten gönderiyorsa panelden gelen yeni değer hemen geri bildirilir. Panel artık eski değere dönmüyor (ör. 022'de tema seçimi).
- ESP32-S3 (deneme): örneklerin pin düzeni Zapikko taşıyıcı kart v2.3'e göre.

## 0.3.3

- **Yeni: `mh.toggle(anahtar, etiket, işleyici, açıkYazısı, kapalıYazısı)`** panelde aç/kapa anahtarı. Konumunu göstermek için `mh.set(anahtar, durum)` yaz.
- **`mh.button()` artık basmalı düğme olarak tanıtılır** (tanıtım mesajında `"m":1`). Panel bunu her basışta 1 gönderen bir düğme olarak çizer; önceden aç/kapa anahtarı gibi görünüyordu.
- Örnekler buna göre: kanal, LED, termostat, otomatik mod, sesli uyarı, elle fan/aydınlatma ve salon lambası `toggle` oldu; aynı bilgiyi tekrarlayan "… durumu" göstergeleri kaldırıldı. Sıfırla, zil, kaydet, sil, sula, kur/çöz, kapıyı aç `button` olarak kaldı.

## 0.3.2

- **Mesaj tamponu 2048 bayt** (önceden 1024). Çok değişkenli örneklerde (13–14 değişken) tanıtım mesajı 1024 bayta sığmıyor, son değişkenler panele gelmiyordu. Sunucu sınırı 4096 bayt.
- 8 yeni örnek daha (parti 4): 018 PCF8574 8 giriş/çıkış, 022 GC9A01 yuvarlak gösterge, 023 MAX98357 sesli uyarı (yalnız ESP32/C3), 025 NFC kapı kilidi (maket), 026 mini hava istasyonu, 027 CO₂ trafik lambası, 029 mini sera ve 030 akıllı ev maketi (ikisi ESP8266 hariç). Böylece 30 örneğin hepsi tamam.
- Ortak pin haritasına eklenenler: SPI ekran (ESP32 SCK D18 / MOSI D23 / CS D5 / DC D17 / RST D16), I2S ses çıkışı (buzzer pini), I2C ile birlikte kullanılan DHT (ESP8266 D5, Pico GP14).
- Parti 3'teki 8 örnek: 014 SCD30 CO₂, 015 INMP441 ses seviyesi (yalnız ESP32/C3), 017 iki kanal zamanlayıcı, 019 termostat, 020 otomatik gece lambası, 021 OLED ekrana mesaj, 024 PN532 NFC kart okuma, 028 akıllı saksı (yeniden yazıldı: otomatik sulama, eşik ve süre panelden).
- Ortak pin haritasına eklenenler: ikinci röle (ESP32 D25, C3 5, ESP8266 D6, Pico GP16), I2S mikrofon (ESP32 SCK D14 / WS D13 / SD D35; C3 0 / 21 / 20).
- 000 boş şablonda ESP32-C3 analog pini 1 oldu (ortak harita).

## 0.3.1

- **Mesaj sınırına takılmaz.** Sunucu cihaz başına "paket aralığında 1 mesaj, en fazla 5 birikir" kuralını uygular. Kart artık her mesajda (tanıtım, değer, komut sonrası durum) bir gönderim hakkı harcar; haklar paket aralığının %10 fazlasında dolar. İki mesaj arasında en az 1,5 sn bekler. 0.3.0'da 1 sn'lik pakette kart sınırın tam üstünde gönderiyordu ve WiFi takılınca biriken mesajlar reddediliyordu.
- **Düzenli gönderim en az 5 sn.** 1 sn'lik pakette aynı değerleri her saniye göndermek yerine 5 sn'de bir gönderir. Düğme, kapı, hareket gibi olaylar (`sendNow()`) ve komut sonrası durum yine hemen gider. Daha sık isteyen `mh.setInterval(1)` yazabilir; paketin izin verdiğinden sık olamaz.
- Bağlanınca önce tanıtım, 1,5 sn sonra değerler gönderilir (önceden ikisi aynı anda gidiyordu).

## 0.3.0

- 12 yeni örnek: 002 kart sağlığı, 003 LED parlaklığı, 004 buton sayacı, 005 dokunmatik anahtar, 006 kapı sensörü, 007 uzaktan zil, 009 AM2301, 010 DS18B20, 011 BH1750, 012 toprak nemi, 013 PIR, 016 röle.
- Örnek adları makerhex.com/ornekler numaralarıyla aynı oldu (ör. `01_IlkBaglanti` → `001_IlkBaglanti`, `02_DHT_SicaklikNem` → `008_DHT11_SicaklikNem`, `04_ToprakNemi_Pompa` → `028_AkilliSaksi`). GPS ve elle bilgi örnekleri `Ekstra_` ile başlar.
- Ortak pin haritası: aynı rol her örnekte aynı pinde (ör. röle ESP32-C3'te 7, ESP8266'da D0). Röle ve pompa örneklerinde ESP32-C3 ve ESP8266 pinleri değişti.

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
