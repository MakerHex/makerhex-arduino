// MakerHex Arduino kütüphanesi · küçük yardımcılar (metin ve JSON) · MIT lisansı
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Güvenli kopyalama (her zaman \0 ile biter).
inline void mhCopy(char* dst, size_t size, const char* src) {
  if (!dst || size == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  strncpy(dst, src, size - 1);
  dst[size - 1] = '\0';
}

// UTF-8 harfi ortadan bölmeden kopyala (Türkçe karakterler bozulmasın).
inline void mhCopyUtf8(char* dst, size_t size, const char* src) {
  mhCopy(dst, size, src);
  size_t n = strlen(dst);
  if (n == 0 || n < size - 1) return;   // kesilmedi
  // Sondaki yarım kalmış çok baytlı karakteri sil
  size_t i = n;
  while (i > 0 && ((unsigned char)dst[i - 1] & 0xC0) == 0x80) i--;   // devam baytları
  if (i > 0 && ((unsigned char)dst[i - 1] & 0x80)) {
    unsigned char lead = (unsigned char)dst[i - 1];
    size_t need = (lead & 0xE0) == 0xC0 ? 2 : (lead & 0xF0) == 0xE0 ? 3 : (lead & 0xF8) == 0xF0 ? 4 : 1;
    if (n - (i - 1) < need) dst[i - 1] = '\0';
  }
}

inline bool mhEqualsIgnoreCase(const char* a, const char* b) {
  while (*a && *b) {
    char ca = *a, cb = *b;
    if (ca >= 'A' && ca <= 'Z') ca = ca - 'A' + 'a';
    if (cb >= 'A' && cb <= 'Z') cb = cb - 'A' + 'a';
    if (ca != cb) return false;
    a++; b++;
  }
  return *a == '\0' && *b == '\0';
}

// JSON metni için kaçış (" \ ve kontrol karakterleri). Sığmazsa kısaltır.
void mhJsonEscape(char* out, size_t size, const char* in);
// Sayıyı gereksiz sıfırlar olmadan yazar: 100 -> "100", 0.5 -> "0.5"
void mhFormatNumber(char* out, size_t size, double value);
// Düz bir JSON nesnesinden anahtarın değerini metin olarak al (iç içe nesneler atlanır).
// Metin değerlerde kaçışlar çözülür. Bulunamazsa false.
bool mhJsonGet(const char* json, const char* key, char* out, size_t size);
bool mhJsonGetLong(const char* json, const char* key, long& out);
