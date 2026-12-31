// ============================================================================
//  MENUE-ICONS von SD (/icons/*.bmp) – Design 1 Soft Dark
//  24-Bit BMP, Chroma-Key Magenta (255,0,255) = transparent
//  Fallback: Aufrufer zeichnet selbst, wenn false
// ============================================================================

#define ICON_CHROMA_R 255
#define ICON_CHROMA_G 0
#define ICON_CHROMA_B 255
#define ICON_MAX_W 48
#define ICON_MAX_H 48

// Zeichnet Icon zentriert um (cx,cy). true = geladen.
bool icon_bmp_zeichnen(const char* name, int cx, int cy) {
  if (!name || !name[0] || !sd_stand.mount_ok) return false;

  char pfad[48];
  snprintf(pfad, sizeof(pfad), "/icons/%s.bmp", name);

  sd_bus_sichern();
  File f = SD.open(pfad, FILE_READ);
  if (!f) { sd_bus_freigeben(); return false; }

  uint8_t hdr[54];
  if (f.read(hdr, 54) != 54) { f.close(); sd_bus_freigeben(); return false; }
  if (hdr[0] != 'B' || hdr[1] != 'M') { f.close(); sd_bus_freigeben(); return false; }

  uint32_t data_off = (uint32_t)hdr[10] | ((uint32_t)hdr[11] << 8) |
                      ((uint32_t)hdr[12] << 16) | ((uint32_t)hdr[13] << 24);
  int32_t w = (int32_t)((uint32_t)hdr[18] | ((uint32_t)hdr[19] << 8) |
                        ((uint32_t)hdr[20] << 16) | ((uint32_t)hdr[21] << 24));
  int32_t h = (int32_t)((uint32_t)hdr[22] | ((uint32_t)hdr[23] << 8) |
                        ((uint32_t)hdr[24] << 16) | ((uint32_t)hdr[25] << 24));
  uint16_t bpp = (uint16_t)hdr[28] | ((uint16_t)hdr[29] << 8);
  uint32_t comp = (uint32_t)hdr[30] | ((uint32_t)hdr[31] << 8) |
                  ((uint32_t)hdr[32] << 16) | ((uint32_t)hdr[33] << 24);

  bool topdown = false;
  if (h < 0) { h = -h; topdown = true; }
  if (w <= 0 || h <= 0 || w > ICON_MAX_W || h > ICON_MAX_H || comp != 0 || bpp != 24) {
    f.close(); sd_bus_freigeben(); return false;
  }

  int row_bytes = w * 3;
  int pad = (4 - (row_bytes & 3)) & 3;
  int stride = row_bytes + pad;
  if (!f.seek(data_off)) { f.close(); sd_bus_freigeben(); return false; }

  uint8_t* roh = (uint8_t*)malloc((size_t)stride);
  if (!roh) { f.close(); sd_bus_freigeben(); return false; }

  int x0 = cx - w / 2;
  int y0 = cy - h / 2;

  for (int row = 0; row < h; row++) {
    if (f.read(roh, stride) != stride) break;
    int dy = topdown ? row : (h - 1 - row);
    int py = y0 + dy;
    if (py < 0 || py >= SCREEN_H) continue;
    for (int x = 0; x < w; x++) {
      uint8_t b = roh[x * 3 + 0];
      uint8_t g = roh[x * 3 + 1];
      uint8_t r = roh[x * 3 + 2];
      if (r == ICON_CHROMA_R && g == ICON_CHROMA_G && b == ICON_CHROMA_B) continue;
      int px = x0 + x;
      if (px < 0 || px >= SCREEN_W) continue;
      tft.drawPixel(px, py, tft.color565(r, g, b));
    }
  }
  free(roh);
  f.close();
  sd_bus_freigeben();
  return true;
}

// Farbthemen aus /ui: Die Namen entsprechen den SD-Dateien.
static const char* const UI_THEME_NAME[5] = {
  "dark", "silber", "blau", "neon_gruen", "neon_violett_cyan"
};
static const char* const UI_STARTLEISTE_DATEI[5] = {
  "startleiste_01_dark.bmp",
  "startleiste_02_silber.bmp",
  "startleiste_03_blau.bmp",
  "startleiste_04_neon_gruen.bmp",
  "startleiste_05_neon_violett_cyan.bmp"
};

static bool ui_bmp_zeichnen(const char* pfad, int x0, int y0, int erwartete_w, int erwartete_h) {
  if (!pfad || !sd_stand.mount_ok || erwartete_w < 1 || erwartete_w > 320 ||
      erwartete_h < 1 || erwartete_h > 240) return false;

  sd_bus_sichern();
  File f = SD.open(pfad, FILE_READ);
  if (!f) { sd_bus_freigeben(); return false; }
  uint8_t hdr[54];
  if (f.read(hdr, sizeof(hdr)) != sizeof(hdr) || hdr[0] != 'B' || hdr[1] != 'M') {
    f.close(); sd_bus_freigeben(); return false;
  }

  uint32_t data_off = (uint32_t)hdr[10] | ((uint32_t)hdr[11] << 8) |
                      ((uint32_t)hdr[12] << 16) | ((uint32_t)hdr[13] << 24);
  int32_t w = (int32_t)((uint32_t)hdr[18] | ((uint32_t)hdr[19] << 8) |
                        ((uint32_t)hdr[20] << 16) | ((uint32_t)hdr[21] << 24));
  int32_t h = (int32_t)((uint32_t)hdr[22] | ((uint32_t)hdr[23] << 8) |
                        ((uint32_t)hdr[24] << 16) | ((uint32_t)hdr[25] << 24));
  uint16_t bpp = (uint16_t)hdr[28] | ((uint16_t)hdr[29] << 8);
  uint32_t comp = (uint32_t)hdr[30] | ((uint32_t)hdr[31] << 8) |
                  ((uint32_t)hdr[32] << 16) | ((uint32_t)hdr[33] << 24);
  bool topdown = h < 0;
  if (topdown) h = -h;
  if (w != erwartete_w || h != erwartete_h || bpp != 24 || comp != 0) {
    f.close(); sd_bus_freigeben(); return false;
  }

  int stride = (w * 3 + 3) & ~3;
  uint8_t roh[964];
  uint16_t zeile[320];
  if (stride > (int)sizeof(roh) || !f.seek(data_off)) {
    f.close(); sd_bus_freigeben(); return false;
  }
  // color565() liefert native uint16_t-Werte. pushImage braucht hier
  // Byte-Swap, damit RGB565 in der vom Display erwarteten Reihenfolge ankommt.
  const uint16_t chroma_magenta = tft.color565(255, 0, 255);
  tft.setSwapBytes(true);
  for (int row = 0; row < h; row++) {
    if (f.read(roh, stride) != (size_t)stride) {
      tft.setSwapBytes(false);
      f.close(); sd_bus_freigeben(); return false;
    }
    for (int col = 0; col < w; col++) {
      uint8_t b = roh[col * 3];
      uint8_t g = roh[col * 3 + 1];
      uint8_t r = roh[col * 3 + 2];
      // Die Theme-BMPs verwenden Magenta als transparenten Außenbereich.
      zeile[col] = (r == 255 && g == 0 && b == 255)
                     ? chroma_magenta
                     : tft.color565(r, g, b);
    }
    int dy = topdown ? row : (h - 1 - row);
    tft.pushImage(x0, y0 + dy, w, 1, zeile, chroma_magenta);
  }
  tft.setSwapBytes(false);
  f.close();
  sd_bus_freigeben();
  return true;
}

bool ui_kachel_bmp_zeichnen(int theme, int x, int y, int w, int h) {
  if (theme < 0 || theme >= 5) theme = 0;
  if (!((w == 68 && h == 78) || (w == 72 && h == 38) || (w == 78 && h == 58))) return false;
  char pfad[72];
  snprintf(pfad, sizeof(pfad), "/ui/kachel/%s_%dx%d.bmp", UI_THEME_NAME[theme], w, h);
  return ui_bmp_zeichnen(pfad, x, y, w, h);
}

bool ui_startleiste_bmp_zeichnen(int theme) {
  if (theme < 0 || theme >= 5) theme = 0;
  char pfad[64];
  snprintf(pfad, sizeof(pfad), "/ui/startleiste/%s", UI_STARTLEISTE_DATEI[theme]);
  return ui_bmp_zeichnen(pfad, 0, 0, SCREEN_W, HEADER_HOEHE);
}
