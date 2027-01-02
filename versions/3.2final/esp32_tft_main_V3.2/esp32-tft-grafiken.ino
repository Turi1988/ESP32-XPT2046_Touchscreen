// 24-Bit-BMPs mit Magenta als Farbschluessel. Kleine RGB565-Cacheeintraege
// vermeiden SD-Zugriffe bei jedem Spielzug. Die Dateien werden beim Neustart neu geladen.
#define GRAFIK_CACHE_N 32
#define GRAFIK_CACHE_BYTES (64 * 1024)
struct GrafikCacheEintrag {
  char pfad[96];
  uint16_t *pixel;
  uint16_t w, h;
  uint32_t zuletzt;
};
static GrafikCacheEintrag grafik_cache[GRAFIK_CACHE_N] = {};
static size_t grafik_cache_bytes = 0;
static uint32_t grafik_zaehler = 0;

static void grafik_cache_frei(int i) {
  GrafikCacheEintrag &e = grafik_cache[i];
  if (e.pixel) {
    grafik_cache_bytes -= (size_t)e.w * e.h * sizeof(uint16_t);
    free(e.pixel);
  }
  e = {};
}

void grafik_cache_leeren() {
  for (int i = 0; i < GRAFIK_CACHE_N; ++i) grafik_cache_frei(i);
}

static int grafik_aeltester() {
  int alt = -1;
  for (int i = 0; i < GRAFIK_CACHE_N; ++i)
    if (grafik_cache[i].pixel && (alt < 0 || grafik_cache[i].zuletzt < grafik_cache[alt].zuletzt)) alt = i;
  return alt;
}

static int grafik_laden(const char* pfad) {
  if (!pfad || strlen(pfad) >= sizeof(grafik_cache[0].pfad) || !sd_stand.mount_ok) return -1;
  for (int i = 0; i < GRAFIK_CACHE_N; ++i) {
    if (grafik_cache[i].pixel && strcmp(grafik_cache[i].pfad, pfad) == 0) {
      grafik_cache[i].zuletzt = ++grafik_zaehler;
      return i;
    }
  }
  sd_bus_sichern();
  File f = SD.open(pfad, FILE_READ);
  uint8_t hdr[54];
  if (!f || f.read(hdr, sizeof(hdr)) != sizeof(hdr) || hdr[0] != 'B' || hdr[1] != 'M') {
    if (f) f.close();
    sd_bus_freigeben();
    return -1;
  }
  uint32_t off = (uint32_t)hdr[10] | ((uint32_t)hdr[11] << 8) | ((uint32_t)hdr[12] << 16) | ((uint32_t)hdr[13] << 24);
  int32_t w = (int32_t)((uint32_t)hdr[18] | ((uint32_t)hdr[19] << 8) | ((uint32_t)hdr[20] << 16) | ((uint32_t)hdr[21] << 24));
  int32_t h = (int32_t)((uint32_t)hdr[22] | ((uint32_t)hdr[23] << 8) | ((uint32_t)hdr[24] << 16) | ((uint32_t)hdr[25] << 24));
  bool oben = h < 0;
  if (h < 0 && h >= -96) h = -h;
  uint32_t comp = (uint32_t)hdr[30] | ((uint32_t)hdr[31] << 8) | ((uint32_t)hdr[32] << 16) | ((uint32_t)hdr[33] << 24);
  if (w < 1 || w > 96 || h < 1 || h > 96 || hdr[26] != 1 || hdr[27] != 0 ||
      hdr[28] != 24 || hdr[29] != 0 || comp != 0) {
    f.close(); sd_bus_freigeben(); return -1;
  }
  int stride = (w * 3 + 3) & ~3;
  if (off > f.size() || f.size() - off < (size_t)stride * h || !f.seek(off)) {
    f.close(); sd_bus_freigeben(); return -1;
  }
  size_t bytes = (size_t)w * h * sizeof(uint16_t);
  while (grafik_cache_bytes + bytes > GRAFIK_CACHE_BYTES) {
    int alt = grafik_aeltester();
    if (alt < 0) break;
    grafik_cache_frei(alt);
  }
  int slot = -1;
  for (int i = 0; i < GRAFIK_CACHE_N; ++i) if (!grafik_cache[i].pixel) { slot = i; break; }
  if (slot < 0) { slot = grafik_aeltester(); grafik_cache_frei(slot); }
  uint16_t *px = (uint16_t*)malloc(bytes);
  if (!px) { f.close(); sd_bus_freigeben(); return -1; }
  uint8_t zeile[288];
  const uint16_t key = tft.color565(255, 0, 255);
  bool ok = true;
  for (int y = 0; y < h; ++y) {
    if (f.read(zeile, stride) != (size_t)stride) { ok = false; break; }
    int dy = oben ? y : h - 1 - y;
    for (int x = 0; x < w; ++x) {
      uint8_t b = zeile[x*3], g = zeile[x*3+1], r = zeile[x*3+2];
      px[dy*w+x] = icon_chroma_pixel(r, g, b) ? key : tft.color565(r,g,b);
    }
  }
  f.close(); sd_bus_freigeben();
  if (!ok) { free(px); return -1; }
  GrafikCacheEintrag &e = grafik_cache[slot];
  strcpy(e.pfad, pfad); e.pixel = px; e.w = w; e.h = h;
  e.zuletzt = ++grafik_zaehler;
  grafik_cache_bytes += bytes;
  return slot;
}

// Zentrierte Darstellung, bei Bedarf mit naechstem Nachbar skaliert.
bool grafik_zeichnen(const char* pfad, int cx, int cy, int ziel_w, int ziel_h) {
  if (ziel_w < 1 || ziel_w > 96 || ziel_h < 1 || ziel_h > 96) return false;
  int i = grafik_laden(pfad);
  if (i < 0) return false;
  GrafikCacheEintrag &e = grafik_cache[i];
  uint16_t zeile[96];
  uint16_t key = tft.color565(255, 0, 255);
  tft.setSwapBytes(true);
  if (ziel_w == e.w && ziel_h == e.h) {
    tft.pushImage(cx - ziel_w/2, cy - ziel_h/2, ziel_w, ziel_h, e.pixel, key);
    tft.setSwapBytes(false);
    return true;
  }
  for (int y = 0; y < ziel_h; ++y) {
    for (int x = 0; x < ziel_w; ++x)
      zeile[x] = e.pixel[(y * e.h / ziel_h) * e.w + x * e.w / ziel_w];
    tft.pushImage(cx - ziel_w/2, cy - ziel_h/2 + y, ziel_w, 1, zeile, key);
  }
  tft.setSwapBytes(false);
  return true;
}

bool grafik_symbol_zeichnen(const char* name, int cx, int cy, int w, int h) {
  char pfad[96];
  snprintf(pfad, sizeof(pfad), "/texturen/ui/symbole/%s.bmp", name);
  return grafik_zeichnen(pfad, cx, cy, w, h);
}
