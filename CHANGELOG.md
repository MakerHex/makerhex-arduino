# Değişiklikler

## 0.1.0 — ilk sürüm (yayın öncesi, kart testi bekliyor)
- ESP32 ve ESP8266 desteği
- TLS (ISRG Root X1 + X2 gömülü), NTP, WiFi ve MQTT'ye otomatik yeniden bağlanma
- `set()` ile değerleri biriktirip paket aralığında tek JSON mesajında gönderme; NaN değerleri atlama
- `output()` ile panelden aç/kapa; açılışta ve bağlantı koptuğu anda güvenli (kapalı) durum
- `onCommand()` ile panelden gelen değerleri işleme; `onSafeState()` ile kendi güvenli durum işlemin
- Komut sonrası ve bağlanınca hemen bildirim (en fazla 3 mesajlık kısa esneklik payı)
- `location()` ile `enlem` / `boylam` gönderme (geçersiz konum gönderilmez)
- 5 örnek: ilk bağlantı, DHT, röle, toprak nemi + pompa, GPS
