// MakerHex Arduino kütüphanesi · küçük yardımcılar (metin ve JSON) · MIT lisansı
#include "MakerHexUtil.h"

#include <stdio.h>
#include <stdlib.h>

void mhJsonEscape(char* out, size_t size, const char* in) {
  if (!out || size == 0) return;
  size_t o = 0;
  for (const char* p = in ? in : ""; *p; p++) {
    unsigned char c = (unsigned char)*p;
    if (c == '"' || c == '\\') {
      if (o + 2 >= size) break;
      out[o++] = '\\';
      out[o++] = (char)c;
    } else if (c < 0x20) {
      if (o + 1 >= size) break;
      out[o++] = ' ';
    } else {
      if (o + 1 >= size) break;
      out[o++] = (char)c;
    }
  }
  // Yarım kalmış UTF-8 karakterini sil
  size_t i = o;
  while (i > 0 && ((unsigned char)out[i - 1] & 0xC0) == 0x80) i--;
  if (i > 0 && ((unsigned char)out[i - 1] & 0x80)) {
    unsigned char lead = (unsigned char)out[i - 1];
    size_t need = (lead & 0xE0) == 0xC0 ? 2 : (lead & 0xF0) == 0xE0 ? 3 : 4;
    if (o - (i - 1) < need) o = i - 1;
  }
  out[o] = '\0';
}

void mhFormatNumber(char* out, size_t size, double value) {
  snprintf(out, size, "%.6f", value);
  char* dot = strchr(out, '.');
  if (!dot) return;
  char* end = out + strlen(out) - 1;
  while (end > dot && *end == '0') *end-- = '\0';
  if (end == dot) *end = '\0';
}

static const char* skipWs(const char* p) {
  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
  return p;
}

static void putUtf8(char* out, size_t size, size_t& o, unsigned long cp) {
  char buf[4];
  size_t n;
  if (cp < 0x80) { buf[0] = (char)cp; n = 1; }
  else if (cp < 0x800) { buf[0] = (char)(0xC0 | (cp >> 6)); buf[1] = (char)(0x80 | (cp & 0x3F)); n = 2; }
  else { buf[0] = (char)(0xE0 | (cp >> 12)); buf[1] = (char)(0x80 | ((cp >> 6) & 0x3F)); buf[2] = (char)(0x80 | (cp & 0x3F)); n = 3; }
  if (out && o + n < size) { memcpy(out + o, buf, n); o += n; }
}

// p bir '"' üzerinde. Metni çözüp out'a yazar (out null ise atlar). Kapanıştan sonrasını döndürür; hata: nullptr.
static const char* parseString(const char* p, char* out, size_t size) {
  size_t o = 0;
  bool truncated = false;
  p++;
  while (*p && *p != '"') {
    char c = *p++;
    if (c == '\\') {
      char e = *p++;
      switch (e) {
        case '"': c = '"'; break;
        case '\\': c = '\\'; break;
        case '/': c = '/'; break;
        case 'b': c = '\b'; break;
        case 'f': c = '\f'; break;
        case 'n': c = '\n'; break;
        case 'r': c = '\r'; break;
        case 't': c = '\t'; break;
        case 'u': {
          unsigned long cp = 0;
          for (int i = 0; i < 4; i++) {
            char h = *p++;
            cp <<= 4;
            if (h >= '0' && h <= '9') cp |= (unsigned long)(h - '0');
            else if (h >= 'a' && h <= 'f') cp |= (unsigned long)(h - 'a' + 10);
            else if (h >= 'A' && h <= 'F') cp |= (unsigned long)(h - 'A' + 10);
            else return nullptr;
          }
          putUtf8(out, size, o, cp);
          continue;
        }
        default: return nullptr;
      }
    }
    if (out) {
      if (o + 1 < size) out[o++] = c;
      else truncated = true;
    }
  }
  if (*p != '"') return nullptr;
  if (out && size) out[o] = '\0';
  (void)truncated;
  return p + 1;
}

// Herhangi bir değeri atla (iç içe nesne/dizi dahil). Hata: nullptr.
static const char* skipValue(const char* p) {
  p = skipWs(p);
  if (*p == '"') return parseString(p, nullptr, 0);
  if (*p == '{' || *p == '[') {
    int depth = 0;
    while (*p) {
      if (*p == '"') { p = parseString(p, nullptr, 0); if (!p) return nullptr; continue; }
      if (*p == '{' || *p == '[') depth++;
      else if (*p == '}' || *p == ']') { depth--; if (depth == 0) return p + 1; }
      p++;
    }
    return nullptr;
  }
  while (*p && *p != ',' && *p != '}' && *p != ']' && *p != ' ' && *p != '\r' && *p != '\n' && *p != '\t') p++;
  return p;
}

bool mhJsonGet(const char* json, const char* key, char* out, size_t size) {
  if (!json || !key || !out || size == 0) return false;
  const char* p = skipWs(json);
  if (*p != '{') return false;
  p = skipWs(p + 1);
  char k[40];
  while (*p == '"') {
    p = parseString(p, k, sizeof(k));
    if (!p) return false;
    p = skipWs(p);
    if (*p != ':') return false;
    p = skipWs(p + 1);
    if (strcmp(k, key) == 0) {
      if (*p == '"') return parseString(p, out, size) != nullptr;
      if (*p == '{' || *p == '[') return false;
      const char* end = skipValue(p);
      if (!end) return false;
      size_t n = (size_t)(end - p);
      if (n >= size) n = size - 1;
      memcpy(out, p, n);
      out[n] = '\0';
      return !(n == 4 && strncmp(out, "null", 4) == 0);
    }
    p = skipValue(p);
    if (!p) return false;
    p = skipWs(p);
    if (*p == ',') p = skipWs(p + 1);
    else break;
  }
  return false;
}

bool mhJsonGetLong(const char* json, const char* key, long& out) {
  char buf[24];
  if (!mhJsonGet(json, key, buf, sizeof(buf))) return false;
  char* end = nullptr;
  long v = strtol(buf, &end, 10);
  if (end == buf) return false;
  out = v;
  return true;
}
