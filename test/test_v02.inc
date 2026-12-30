// v0.2 testleri: kolay kurulum, eşleştirme, tanıtım mesajı, sıfırlama
// (test_main.cpp içinden, main() gövdesinde eklenir)

  std::cout << "10) JSON okuyucu\n";
  {
    char out[64]; long v = 0;
    const char* j = "{\"a\":{\"x\":\"}\"},\"s\":\"Ev \\\"Agi\\\" \\u00e7\\u011f\",\"n\":42,\"z\":null,\"b\":[1,{\"c\":2}],\"o\":8883}";
    CHECK(mhJsonGet(j, "s", out, sizeof(out)) && std::string(out) == "Ev \"Agi\" \xc3\xa7\xc4\x9f", "kacislar ve \\u -> UTF-8");
    CHECK(mhJsonGetLong(j, "n", v) && v == 42, "sayi");
    CHECK(!mhJsonGet(j, "z", out, sizeof(out)), "null bulunmadi sayilir");
    CHECK(mhJsonGetLong(j, "o", v) && v == 8883, "ic ice nesne/dizi atlandi");
    CHECK(!mhJsonGet("{\"s\":\"kapanmayan", "s", out, sizeof(out)), "bozuk JSON reddedildi");
    char e[16]; mhJsonEscape(e, 8, "\xc3\xa7\xc3\xa7\xc3\xa7\xc3\xa7");
    CHECK(strlen(e) == 6, "kacislamada yarim Turkce harf birakilmadi");
    char n[24]; mhFormatNumber(n, sizeof(n), 100.0); std::string a = n; mhFormatNumber(n, sizeof(n), -0.5);
    CHECK(a == "100" && std::string(n) == "-0.5", "sayi bicimi (100, -0.5)");
  }

  std::cout << "11) Kolay kurulum: bilgi yoksa kurulum agi acilir\n";
  {
    g_prefs.clear(); Serial.all.clear(); Serial.in.clear();
    MakerHex mh;
    mh.setExample("001-ilk-baglanti");
    mh.begin();
    CHECK(mh.inSetup(), "kurulum modu");
    CHECK(WiFi.apName == "MakerHex-BBCC" && WiFi.apPass == "makerhex", "kurulum agi MakerHex-BBCC");
    CHECK(Serial.all.find("MHX STATE setup") != std::string::npos, "tarayiciya 'setup' durumu");
    WebServer* web = WebServer::last;
    web->call("/");
    CHECK(web->body.find("Komsu&lt;b&gt;") != std::string::npos && web->body.find("<option value=\"EvAgi\">") != std::string::npos, "ag listesi HTML icin kacislandi");
    CHECK(web->body.find("option value=\"EvAgi\"><option value=\"EvAgi\"") == std::string::npos, "ayni ag bir kez");

    std::cout << "12) Seri komutlar\n";
    Serial.all.clear();
    Serial.feed("MHX PING\n");
    g_millis += 10; mh.loop();
    CHECK(Serial.all.find("MHX PONG makerhex-arduino/0.3.4 esp32 001-ilk-baglanti 24:6F:28:AA:BB:CC setup") != std::string::npos, "PING -> PONG");
    Serial.feed("MHX CFG {\"s\":\"EvAgi\",\"p\":\"1234\",\"c\":\"MHX-7K2P-9QD4\"}\n");
    g_millis += 10; mh.loop();
    CHECK(Serial.all.find("MHX ERR WIFI_PASS") != std::string::npos, "kisa WiFi sifresi reddedildi");
    Serial.feed("MHX CFG {\"s\":\"EvAgi\",\"p\":\"sifre1234\",\"c\":\"MHX-7K2P-9QO4\"}\n");
    g_millis += 10; mh.loop();
    CHECK(Serial.all.find("MHX ERR CODE_FORMAT") != std::string::npos, "'O' harfli kod reddedildi");
    Serial.feed("MHX CFG {\"s\":\"EvAgi\",\"p\":\"sifre1234\"}\n");
    g_millis += 10; mh.loop();
    CHECK(Serial.all.find("MHX ERR CODE_REQUIRED") != std::string::npos, "ilk kurulumda kod zorunlu");
    CHECK(g_prefs.empty(), "hatali kurulum kaydedilmedi");
    Serial.feed("MHX CFG {\"s\":\"Ev \\\"Agi\",\"p\":\"sifre1234\",\"c\":\"mhx 7k2p 9qd4\",\"n\":\"Sera sens\xc3\xb6r\xc3\xbc\"}\n");
    g_millis += 10; mh.loop();
    CHECK(Serial.all.find("MHX OK") != std::string::npos, "gecerli kurulum -> OK");
    CHECK(g_prefs["cfg"].find("\"c\":\"MHX-7K2P-9QD4\"") != std::string::npos, "kod duzeltilip kaydedildi");
    CHECK(g_prefs["cfg"].find("\"s\":\"Ev \\\"Agi\"") != std::string::npos, "tirnakli ag adi dogru kaydedildi");
    int r0 = ESP.restarts;
    tick(mh, 600);
    CHECK(ESP.restarts == r0 + 1, "kart yeniden basladi");
    CHECK(mh._line[0] == '\0', "seri satir bellekten silindi (sifre kalmadi)");
  }

  std::cout << "13) Yeniden baslayinca: WiFi -> esleştirme -> MakerHex\n";
  {
    Serial.all.clear();
    WiFi.up = true;
    MakerHex mh;
    mh.setExample("008-dht11");
    mh.sensor("sicaklik", "S\xc4\xb1" "cakl\xc4\xb1k", "\xc2\xb0" "C", 1, -10, 50);
    mh.status("kapi", "Kap\xc4\xb1", "A\xc3\xa7\xc4\xb1k", "Kapal\xc4\xb1");
    mh.output("led", 2, MH_ACTIVE_HIGH, "led_durum", "LED");
    mh.slider("parlaklik", "Parlakl\xc4\xb1k", 0, 100, [](const char*, const char*, float) {}, "%");
    mh._tls.response = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n\r\n"
                       "{\"host\":\"mqtt.makerhex.com\",\"port\":8883,\"username\":\"d_sera_x1\",\"password\":\"gizli\\\"sifre\","
                       "\"prefix\":\"kiraci/sera\",\"clientId\":\"d_sera_x1-246F28AABBCC\",\"interval\":5,\"device\":\"Sera sens\xc3\xb6r\xc3\xbc\"}";
    mh.begin();
    CHECK(!mh.inSetup() && WiFi.lastSsid == "Ev \"Agi" && WiFi.lastPass == "sifre1234", "kayitli WiFi ile baglaniyor");
    tick(mh, 300);
    CHECK(mh._tls.host == "makerhex.com", "esleştirme sunucusuna gidildi");
    CHECK(mh._tls.sent.find("POST /api/provision/claim HTTP/1.0") == 0, "istek satiri");
    CHECK(mh._tls.sent.find("\"code\":\"MHX-7K2P-9QD4\"") != std::string::npos && mh._tls.sent.find("\"mac\":\"24:6F:28:AA:BB:CC\"") != std::string::npos, "kod ve MAC gonderildi");
    CHECK(mh._tls.sent.find("sifre1234") == std::string::npos, "WiFi sifresi sunucuya GITMEDI");
    CHECK(strcmp(mh._cfg.mqttPass, "gizli\"sifre") == 0 && mh._cfg.code[0] == '\0', "MQTT bilgileri alindi, kod silindi");
    CHECK(g_prefs["cfg"].find("\"c\":\"\"") != std::string::npos && g_prefs["cfg"].find("d_sera_x1") != std::string::npos, "karta kaydedildi");
    CHECK(mh._intervalMs == 5000, "paket araligi sunucudan (5 sn)");
    CHECK(mh.connected() && strcmp(mh._clientId, "d_sera_x1-246F28AABBCC") == 0, "MakerHex'e baglandi (sunucunun client id'si)");
    CHECK(Serial.all.find("MHX STATE claim") != std::string::npos && Serial.all.find("MHX STATE online") != std::string::npos, "durum satirlari: claim ... online");
    std::string m = lastMeta(mh);
    CHECK(m.find("\"fw\":\"makerhex-arduino/0.3.4\"") != std::string::npos && m.find("\"example\":\"008-dht11\"") != std::string::npos, "meta: surum ve ornek");
    CHECK(m.find("{\"k\":\"sicaklik\",\"t\":\"num\",\"l\":\"S\xc4\xb1" "cakl\xc4\xb1k\",\"u\":\"\xc2\xb0" "C\",\"d\":1,\"min\":-10,\"max\":50}") != std::string::npos, "meta: sensor -> " + m);
    CHECK(m.find("{\"k\":\"led\",\"t\":\"bool\",\"l\":\"LED\",\"w\":1}") != std::string::npos, "meta: cikis yazilabilir");
    CHECK(m.find("{\"k\":\"led_durum\",\"t\":\"bool\",\"l\":\"LED durumu\",\"on\":\"A\xc3\xa7\xc4\xb1k\",\"off\":\"Kapal\xc4\xb1\"}") != std::string::npos, "meta: cikis durumu");
    CHECK(m.find("{\"k\":\"parlaklik\",\"t\":\"num\",\"l\":\"Parlakl\xc4\xb1k\",\"u\":\"%\",\"w\":1,\"min\":0,\"max\":100}") != std::string::npos, "meta: kaydirici");
    size_t metas = 0; for (auto& p : mh._mqtt.pubs) if (!isData(p)) metas++;
    mh.info("son", "Son kart");
    tick(mh, 2000);
    size_t metas2 = 0; for (auto& p : mh._mqtt.pubs) if (!isData(p)) metas2++;
    CHECK(metas2 == metas + 1 && lastMeta(mh).find("\"k\":\"son\"") != std::string::npos, "sonradan eklenen tanitim tekrar gonderildi");

    std::cout << "14) Sifre reddedilirse (cihaz panelde silinmis)\n";
    mh._mqtt.isConn = false; mh._mqtt.accept = false; Serial.all.clear();
    for (int k = 0; k < 12; k++) tick(mh, 5100, 300);
    CHECK(Serial.all.find("MHX FAIL mqtt_auth") != std::string::npos, "10 retten sonra mqtt_auth bildirildi");
    CHECK(mh._mqttRetryMs == 60000, "artik dakikada bir deneniyor");
    mh._mqtt.accept = true;

    std::cout << "15) Sifirlama tusu (BOOT, 5 sn)\n";
    int r0 = ESP.restarts;
    g_pinIn[0] = HIGH; tick(mh, 200);
    g_pinIn[0] = LOW; tick(mh, 3000);
    CHECK(!g_prefs.empty(), "3 sn: silinmedi");
    g_pinIn[0] = HIGH; tick(mh, 200);
    g_pinIn[0] = LOW; tick(mh, 5300);
    CHECK(g_prefs.empty() && mh._cfg.ssid[0] == '\0', "5 sn basili: bilgiler silindi");
    tick(mh, 400);
    CHECK(ESP.restarts == r0 + 1, "kart yeniden basladi");
    g_pinIn[0] = HIGH;
    mh._mqtt.isConn = false;
  }

  std::cout << "16) Gecersiz kod ve ag hatasi\n";
  {
    g_prefs.clear(); Serial.all.clear();
    g_prefs["cfg"] = "{\"s\":\"EvAgi\",\"p\":\"sifre1234\",\"c\":\"MHX-7K2P-9QD4\",\"n\":\"\",\"h\":\"\",\"o\":0,\"u\":\"\",\"w\":\"\",\"x\":\"\",\"ci\":\"\",\"i\":0}";
    MakerHex mh;
    mh._tls.canConnect = false;
    mh.begin();
    tick(mh, 300);
    CHECK(Serial.all.find("MHX FAIL claim_net") != std::string::npos && !mh.inSetup(), "ag hatasi: tekrar denenecek");
    int c0 = mh._tls.connects;
    tick(mh, 10000);
    CHECK(mh._tls.connects == c0, "15 sn dolmadan tekrar yok");
    mh._tls.canConnect = true;
    mh._tls.response = "HTTP/1.1 423 Locked\r\n\r\n{\"error\":\"DEVICE_ONLINE\"}";
    tick(mh, 6000);
    CHECK(Serial.all.find("MHX FAIL claim_online") != std::string::npos && mh._cfg.code[0] != '\0' && !mh.inSetup(), "423: kod korunur, kurulum agi acilmaz");
    c0 = mh._tls.connects;
    tick(mh, 20000);
    CHECK(mh._tls.connects == c0, "423: 30 sn dolmadan tekrar yok");
    mh._tls.response = "HTTP/1.1 404 Not Found\r\n\r\n{\"error\":\"CODE_INVALID\"}";
    tick(mh, 11000);
    CHECK(Serial.all.find("MHX FAIL claim_invalid") != std::string::npos, "gecersiz kod bildirildi");
    CHECK(mh.inSetup() && mh._cfg.code[0] == '\0', "kod silindi, kurulum agi acildi");
    CHECK(g_prefs["cfg"].find("\"s\":\"EvAgi\"") != std::string::npos, "WiFi bilgisi korundu");

    std::cout << "17) Kurulum sayfasindan kaydetme\n";
    WebServer* web = WebServer::last;
    web->args = {{"s", "EvAgi"}, {"p", "sifre1234"}, {"c", "kod"}};
    web->call("/kaydet");
    CHECK(web->code == 303 && web->location == "/?e=CODE_FORMAT", "hatali kod: forma geri");
    web->args = {{"s", "EvAgi"}, {"p", "sifre1234"}, {"c", "MHX-AAAA-BBBB"}, {"n", "<Sera>"}};
    web->call("/kaydet");
    CHECK(web->code == 200 && web->body.find("Kaydedildi") != std::string::npos, "kaydedildi sayfasi");
    CHECK(g_prefs["cfg"].find("MHX-AAAA-BBBB") != std::string::npos && g_prefs["cfg"].find("<Sera>") != std::string::npos, "yeni kod ve ad kaydedildi");
    int r0 = ESP.restarts;
    tick(mh, 1600);
    CHECK(ESP.restarts == r0 + 1, "kart yeniden basladi");
  }

  std::cout << "18) WiFi hic baglanamazsa kurulum agi 5 dk acilir, sonra tekrar dener\n";
  {
    g_prefs.clear(); Serial.all.clear();
    g_prefs["cfg"] = "{\"s\":\"YanlisAg\",\"p\":\"sifre1234\",\"c\":\"\",\"u\":\"u\",\"w\":\"p\",\"x\":\"k/c\",\"o\":8883,\"i\":0}";
    WiFi.up = false; WiFi.st = 1;   // ag bulunamadi
    MakerHex mh;
    mh.begin();
    tick(mh, 61000, 500);
    CHECK(Serial.all.find("MHX FAIL wifi_notfound") != std::string::npos && mh.inSetup(), "ag bulunamadi -> kurulum agi");
    tick(mh, 301000, 1000);
    CHECK(!mh.inSetup() && WiFi.mode_ == WIFI_STA, "5 dk sonra kurulum agi kapandi, WiFi tekrar deneniyor");
    WiFi.up = true;
    tick(mh, 300);
    CHECK(mh.connected(), "modem acilinca baglandi (elektrik kesintisi senaryosu)");
    mh._mqtt.isConn = false;
  }

  std::cout << "19) Elle modda CFG kabul edilmez\n";
  {
    Serial.all.clear();
    MakerHex mh;
    mh.begin("ag", "sifre", "u", "p", "k/c");
    Serial.feed("MHX CFG {\"s\":\"x\",\"p\":\"12345678\",\"c\":\"MHX-AAAA-BBBB\"}\n");
    tick(mh, 200);
    CHECK(Serial.all.find("MHX ERR MANUAL_MODE") != std::string::npos, "MANUAL_MODE hatasi");
    CHECK(Serial.all.find("MHX STATE") == std::string::npos, "elle modda durum satiri yazilmaz");
    mh._mqtt.isConn = false;
  }

  std::cout << "20) Sunucu mesaj siniri asilmaz (jeton kovasi: 5 birikir, paket araliginda 1 dolar)\n";
  {
    // Sunucudaki deviceRateLimiter ile aynı hesap.
    // Ağ gecikmesi 0-400 ms arasında değişir (sabit tohumlu), sunucu varış zamanını sayar.
    auto drops = [](const std::vector<unsigned long>& sent, unsigned long iv, bool stalls) {
      std::vector<unsigned long> t; unsigned long seed = 12345;
      // Gecikme yavaşça değişir (WiFi uyku/yoğunluk): 0-2000 ms arasında rastgele yürüyüş.
      long lat = 0;
      for (unsigned long x : sent) {
        seed = seed * 1103515245UL + 12345UL;
        lat += (long)((seed >> 8) % 401) - 200;
        if (lat < 0) lat = 0;
        if (lat > 2000) lat = 2000;
        unsigned long a = x + lat;
        if (stalls && a % 120000UL < 10000UL) a = a - a % 120000UL + 10000UL;   // her 2 dakikada 10 sn WiFi takılması: biriken mesajlar birden varır
        t.push_back(a);
      }
      std::sort(t.begin(), t.end());
      int tokens = 5, d = 0; unsigned long refillAt = t.empty() ? 0 : t[0];
      for (unsigned long now : t) {
        unsigned long refill = (now - refillAt) / iv;
        if (refill > 0) { tokens = std::min(5, tokens + (int)refill); refillAt = tokens >= 5 ? now : refillAt + refill * iv; }
        if (tokens < 1) { d++; continue; }
        tokens--;
      }
      return d;
    };
    for (int sec : {1, 5, 30}) {
      for (int sahne = 0; sahne < 2; sahne++) {
        // sahne 0: 10 dk boyunca her 700 ms'de komut + sendNow (aşırı kullanım), takılma yok
        // sahne 1: normal kullanım (iki kez 20 sn düğmeye basma), her 2 dakikada 10 sn WiFi takılması
        MakerHex mh;
        mh.output("led", 2);
        mh.begin("ag", "sifre", "u", "p", "k/c");
        mh._cfg.interval = sec;           // sunucudan gelen paket aralığı
        mh.set("deger", 1.0f);
        tick(mh, 2000);
        for (int i = 0; i < 600000 / 700; i++) {
          bool bas = sahne == 0 || (i % 400) < 28;
          if (bas) { mh._mqtt.inject("k/c/set/led", (i & 1) ? "1" : "0"); mh.sendNow(); }
          tick(mh, 700);
        }
        int d = drops(mh._mqtt.pubTimes, (unsigned long)sec * 1000UL, sahne == 1);
        CHECK(d == 0, std::string(sahne ? "normal + WiFi takilmasi" : "asiri kullanim") + ", paket " + std::to_string(sec) + " sn: ret yok (" + std::to_string(mh._mqtt.pubs.size()) + " mesaj, " + std::to_string(d) + " ret)");
        mh._mqtt.isConn = false;
      }
    }
  }

  std::cout << "21) 1 sn'lik pakette duzenli gonderim 5 sn (olaylar yine hemen)\n";
  {
    MakerHex mh;
    mh.begin("ag", "sifre", "u", "p", "k/c");
    mh._cfg.interval = 1;             // sunucudan gelen paket aralığı
    mh.set("deger", 1.0f);
    tick(mh, 3000);
    size_t n0 = mh._mqtt.pubs.size();
    tick(mh, 60000);
    size_t n = mh._mqtt.pubs.size() - n0;
    CHECK(n >= 11 && n <= 13, "60 sn'de ~12 duzenli mesaj (" + std::to_string(n) + ")");
    mh.sendNow();
    tick(mh, 200);
    CHECK(mh._mqtt.pubs.size() - n0 == n + 1, "sendNow hemen gonderildi");
    mh._mqtt.isConn = false;
  }

  std::cout << "22) Basmali dugme ve ac/kapa anahtari tanitimi\n";
  {
    MakerHex mh;
    mh.button("zil", "Zil", nullptr);
    mh.toggle("fan", "Fan", nullptr, "Açık", "Kapalı");
    char buf[1024]; size_t n = mh.buildMeta(buf, sizeof(buf)); std::string m(buf, n);
    CHECK(m.find("{\"k\":\"zil\",\"t\":\"bool\",\"l\":\"Zil\",\"w\":1,\"m\":1}") != std::string::npos, "dugme: w ve m");
    CHECK(m.find("{\"k\":\"fan\",\"t\":\"bool\",\"l\":\"Fan\",\"w\":1,\"on\":\"Açık\",\"off\":\"Kapalı\"}") != std::string::npos, "anahtar: w, on, off; m yok");
  }

  std::cout << "23) Kaydirici komutu: kartin gonderdigi deger yeni degere guncellenir\n";
  {
    MakerHex mh;
    static int gelen = -1;
    mh.slider("tema", "Tema", 1, 4, [](const char*, const char*, float s) { gelen = (int)s; });
    mh.slider("hiz", "Hiz", 0, 10, nullptr);
    mh.begin("ag", "sifre", "u", "p", "k/c");
    mh.set("tema", 1);
    tick(mh, 2000);
    mh._mqtt.inject("k/c/set/tema", "3");
    mh._mqtt.inject("k/c/set/hiz", "7");
    tick(mh, 1600);
    std::string j = lastPub(mh);
    CHECK(gelen == 3, "fonksiyon cagrildi");
    CHECK(j.find("\"tema\":3") != std::string::npos, "tema 3 olarak gonderildi -> " + j);
    CHECK(j.find("\"hiz\"") == std::string::npos, "kartin gondermedigi degisken eklenmedi -> " + j);
  }
