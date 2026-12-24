#include <algorithm>
// Bilgisayarda çalışan birim testleri (gerçek kart testi değildir).
// Derleme: test/run_tests.sh
#define private public
#include "../src/MakerHex.h"
#include "../src/MakerHexUtil.h"
#include <WebServer.h>
#undef private
#include <map>
#include <cassert>
#include <iostream>

unsigned long g_millis = 1000;
int g_pin[64];
int g_pinMode[64];
int g_pinIn[64];
MockSerial Serial;
WiFiClass WiFi;
MockESP ESP;
std::map<std::string, std::string> g_prefs;
WebServer* WebServer::last = nullptr;

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::cout << "  HATA: " << msg << "\n"; failures++; } else { std::cout << "  ok: " << msg << "\n"; } } while (0)

static void tick(MakerHex& mh, unsigned long ms, unsigned long step = 100) {
  for (unsigned long t = 0; t < ms; t += step) { g_millis += step; mh.loop(); }
}
static bool isData(const std::pair<std::string,std::string>& p) { return p.first.size() >= 5 && p.first.compare(p.first.size() - 5, 5, "/data") == 0; }
static size_t dataCount(MakerHex& mh) { size_t n = 0; for (auto& p : mh._mqtt.pubs) if (isData(p)) n++; return n; }
static std::string lastPub(MakerHex& mh) { for (auto it = mh._mqtt.pubs.rbegin(); it != mh._mqtt.pubs.rend(); ++it) if (isData(*it)) return it->second; return ""; }
static std::string lastMeta(MakerHex& mh) { for (auto it = mh._mqtt.pubs.rbegin(); it != mh._mqtt.pubs.rend(); ++it) if (!isData(*it)) return it->second; return ""; }

int main() {
  for (int i = 0; i < 64; i++) g_pinIn[i] = HIGH;   // tuslar dirençle HIGH (basili degil)
  std::cout << "1) Baglanti, abonelik, ilk gonderim\n";
  {
    MakerHex mh;
    mh.output("fan", 26, MH_ACTIVE_LOW, "fan_durum");
    CHECK(g_pin[26] == HIGH, "aktif-dusuk role acilista KAPALI (pin HIGH)");
    mh.begin("ag", "sifre", "d_sera1_abc", "gizli", "kiraci/sera1/");
    CHECK(strcmp(mh._dataTopic, "kiraci/sera1/data") == 0, "sondaki / silindi, data konusu dogru");
    mh.set("sicaklik", 24.567f);
    mh.set("nem", (float)NAN);
    mh.set("nem", (float)NAN);
    tick(mh, 2000);   // önce meta, en az 1,5 sn sonra veri (sunucu: saniyede 1 mesaj)
    CHECK(mh.connected(), "baglandi");
    CHECK(mh._mqtt.subs.size() == 1 && mh._mqtt.subs[0] == "kiraci/sera1/set/fan", "set/fan konusuna abone");
    CHECK(strstr(mh._clientId, "d_sera1_abc-246F28AABBCC") != nullptr, "client id = kullanici + MAC");
    CHECK(dataCount(mh) == 1, "baglaninca hemen bir veri mesaji");
    CHECK(mh._mqtt.pubs[0].first == "kiraci/sera1/meta", "once tanitim (meta) mesaji");
    CHECK(lastPub(mh) == "{\"sicaklik\":24.57,\"fan_durum\":0}", "JSON: NaN yok, durum var -> " + lastPub(mh));
    size_t warn = 0, pos = 0; while ((pos = Serial.all.find("'nem' okunamadi", pos)) != std::string::npos) { warn++; pos++; }
    CHECK(warn == 1, "NaN uyarisi bir kez yazildi");

    std::cout << "1b) Iki mesaj arasinda en az 1,5 sn\n";
    CHECK(mh._mqtt.pubs.size() >= 2 && mh._mqtt.pubTimes[1] - mh._mqtt.pubTimes[0] >= 1500, "meta ile veri arasinda en az 1,5 sn");

    std::cout << "2) Paket araligi (30 sn)\n";
    size_t before = dataCount(mh);
    tick(mh, 29000);
    CHECK(dataCount(mh) == before, "30 sn dolmadan gonderim yok");
    tick(mh, 1500);
    CHECK(dataCount(mh) == before + 1, "30 sn'de bir gonderim");

    std::cout << "3) Komut ve hemen durum bildirimi\n";
    before = dataCount(mh);
    mh._mqtt.inject("kiraci/sera1/set/fan", " 1\n");
    CHECK(g_pin[26] == LOW && mh.outputState("fan"), "fan ACIK (aktif-dusuk: pin LOW)");
    tick(mh, 1600);   // son mesajdan 1,5 sn geçmeden ikinci mesaj gönderilmez
    CHECK(dataCount(mh) == before + 1 && lastPub(mh).find("\"fan_durum\":1") != std::string::npos, "durum hemen gonderildi");
    { bool ok = true; auto& t = mh._mqtt.pubTimes; for (size_t i = 1; i < t.size(); i++) if (t[i] - t[i-1] < 1500) ok = false;
      CHECK(ok, "hicbir iki mesaj arasi 1,5 sn'den kisa degil"); }
    mh._mqtt.inject("kiraci/sera1/set/fan", "off");
    CHECK(g_pin[26] == HIGH && !mh.outputState("fan"), "'off' ile KAPALI");
    mh._mqtt.inject("kiraci/sera1/set/fan", "abc");
    CHECK(g_pin[26] == HIGH, "gecersiz komut cikisi degistirmez");

    std::cout << "4) Esneklik payi: art arda komutlarda en fazla 3 hizli mesaj\n";
    tick(mh, 30000);  // payi yenile
    tick(mh, 30000);
    tick(mh, 30000);
    before = dataCount(mh);
    for (int k = 0; k < 6; k++) { mh._mqtt.inject("kiraci/sera1/set/fan", (k % 2) ? "0" : "1"); tick(mh, 200); }
    size_t fast = dataCount(mh) - before;
    CHECK(fast <= 3, "6 komutta en fazla 3 hizli gonderim (" + std::to_string(fast) + ")");

    std::cout << "5) Guvenli durum: MQTT koparsa\n";
    mh._mqtt.inject("kiraci/sera1/set/fan", "1");
    CHECK(g_pin[26] == LOW, "fan acik");
    mh._mqtt.isConn = false;
    mh._mqtt.accept = false;
    g_millis += 10; mh.loop();
    CHECK(g_pin[26] == HIGH && !mh.outputState("fan"), "MQTT kopunca fan hemen KAPANDI");

    std::cout << "6) Yeniden baglanma\n";
    mh._mqtt.accept = true;
    int c0 = mh._mqtt.connects;
    tick(mh, 6000);
    CHECK(mh.connected() && mh._mqtt.connects > c0, "5 sn sonra yeniden baglandi");
    CHECK(mh._mqtt.subs.back() == "kiraci/sera1/set/fan", "yeniden abone oldu");
  }

  std::cout << "7) Guvenli durum: WiFi koparsa + kullanici fonksiyonu\n";
  {
    static bool called = false;
    MakerHex mh;
    WiFi.up = true;
    mh.output("pompa", 27, MH_ACTIVE_HIGH);
    mh.onSafeState([]() { called = true; });
    mh.begin("ag", "sifre", "u", "p", "k/c");
    tick(mh, 300);
    mh._mqtt.inject("k/c/set/pompa", "true");
    CHECK(g_pin[27] == HIGH, "pompa acik (aktif-yuksek)");
    WiFi.up = false;
    g_millis += 10; mh.loop();
    CHECK(g_pin[27] == LOW && called, "WiFi kopunca pompa KAPANDI ve onSafeState cagrildi");
    WiFi.up = true;
    mh._mqtt.isConn = false;
  }

  std::cout << "8) Konum, metin, onCommand, sayi turleri\n";
  {
    MakerHex mh;
    static float got = 0;
    mh.onCommand("hedef", [](const char*, const char*, float n) { got = n; });
    mh.begin("ag", "sifre", "u", "p", "k/c");
    mh.location(0.0, 0.0);
    mh.set("durum", "kap\"i \\ acik");
    mh.set("sayac", 42u);
    mh.set("uzun", 3000000000UL);
    mh.set("acik", true);
    tick(mh, 2000);
    std::string j = lastPub(mh);
    CHECK(j.find("enlem") == std::string::npos, "0,0 konumu gonderilmedi");
    CHECK(j.find("\"durum\":\"kap\\\"i \\\\ acik\"") != std::string::npos, "metin JSON icin kacislandi -> " + j);
    CHECK(j.find("\"sayac\":42") != std::string::npos && j.find("\"uzun\":3000000000") != std::string::npos && j.find("\"acik\":1") != std::string::npos, "sayi ve bool bicimleri");
    mh.location(41.0151234, 28.9795);
    tick(mh, 30100);
    j = lastPub(mh);
    CHECK(j.find("\"enlem\":41.015123") != std::string::npos && j.find("\"boylam\":28.979500") != std::string::npos, "gecerli konum 6 hane -> " + j);
    mh._mqtt.inject("k/c/set/hedef", "23.5");
    CHECK(fabs(got - 23.5f) < 0.001f, "onCommand sayiyi aldi");
    mh._mqtt.isConn = false;
  }

  std::cout << "9) Cok buyuk mesaj: gonderilmez, log tasmaz\n";
  {
    MakerHex mh;
    mh.begin("ag", "sifre", "u", "p", "k/c");
    char key[32], val[40];
    memset(val, '9', 39); val[39] = '\0';
    for (int i = 0; i < 16; i++) { snprintf(key, sizeof(key), "degisken_uzun_adi_%02d_xxxxxxxx", i); mh.set(key, val); }
    int lines0 = Serial.lines;
    size_t p0 = 0;
    tick(mh, 2000);
    p0 = dataCount(mh);
    int logged = Serial.lines - lines0;
    CHECK(p0 == 0, "tasan mesaj gonderilmedi");
    CHECK(logged < 6, "her turda hata yazilmadi (" + std::to_string(logged) + " satir)");
  }

#include "test_v02.inc"
  std::cout << (failures ? "\nBASARISIZ: " : "\nTUM TESTLER GECTI") << (failures ? std::to_string(failures) : "") << "\n";
  return failures ? 1 : 0;
}
