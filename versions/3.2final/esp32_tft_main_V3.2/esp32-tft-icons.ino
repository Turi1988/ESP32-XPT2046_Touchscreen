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
  if (!name || !name[0]) return false;
  char pfad[64];
  snprintf(pfad, sizeof(pfad), "/texturen/icons/%s.bmp", name);
  return grafik_zeichnen(pfad, cx, cy, 40, 40);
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

bool ui_hintergrund_soll_anzeigen() {
  if (!ui_themes_aktiv || !ui_hintergrund_aktiv || standby_aktiv) return false;
  if (view_index == 0 || view_index == 2 || view_index == 5 || view_index == 7) return true;
  return view_index == 6 && (prog_aktiv == PROG_INFO || prog_aktiv == PROG_WUERFEL);
}

bool ui_hintergrund_bmp_zeichnen() {
  if (!sd_stand.mount_ok) return false;
  char pfad[128] = {0};
  sd_bus_sichern();
  static const char* const hintergrund_dateien[5] = {
    "hintergrund_01_dark.bmp", "hintergrund_02_silber.bmp",
    "hintergrund_01_blau.bmp", "hintergrund_03_neon_gruen.bmp",
    "hintergrund_04_violett_cyan.bmp"
  };
  if (ui_theme < 0 || ui_theme >= 5) { sd_bus_freigeben(); return false; }
  snprintf(pfad, sizeof(pfad), "/texturen/ui/hintergrundbilder/%s.bmp", UI_THEME_NAME[ui_theme]);
  if (!SD.exists(pfad)) {
    snprintf(pfad, sizeof(pfad), "/texturen/ui/hintergrundbilder/%s", hintergrund_dateien[ui_theme]);
  }

  File f = SD.open(pfad, FILE_READ);
  if (!f) { sd_bus_freigeben(); return false; }
  uint8_t hdr[54];
  if (f.read(hdr, sizeof(hdr)) != sizeof(hdr) || hdr[0] != 'B' || hdr[1] != 'M') {
    f.close(); sd_bus_freigeben(); return false;
  }
  uint32_t offset = (uint32_t)hdr[10] | ((uint32_t)hdr[11] << 8) |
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
  const uint32_t stride = 960;  // 320 Pixel * 3 Bytes, zeilenweise gepolstert
  if (w != 320 || h != 218 || bpp != 24 || comp != 0 ||
      f.size() < offset + stride * 218UL || !f.seek(offset)) {
    f.close(); sd_bus_freigeben(); return false;
  }

  uint8_t roh[960];
  uint16_t pixel[320];
  tft.setSwapBytes(true);
  for (int row = 0; row < 218; row++) {
    sd_bus_sichern();
    if (f.read(roh, sizeof(roh)) != sizeof(roh)) {
      f.close();
      sd_bus_freigeben();
      tft.setSwapBytes(false);
      return false;
    }
    sd_bus_freigeben();
    int dy = topdown ? row : (217 - row);
    for (int x = 0; x < 320; x++) {
      pixel[x] = tft.color565(roh[x * 3 + 2], roh[x * 3 + 1], roh[x * 3]);
    }
    tft.pushImage(0, HEADER_HOEHE + dy, 320, 1, pixel);
  }
  tft.setSwapBytes(false);
  sd_bus_sichern();
  f.close();
  sd_bus_freigeben();
  return true;
}

void ui_inhalt_hintergrund_zeichnen() {
  if (ui_hintergrund_soll_anzeigen() && ui_hintergrund_bmp_zeichnen()) return;
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);
}

// Die Theme-BMPs wurden mit Magenta als transparenter Matte exportiert.
// Antialiasing erzeugt am Rand benachbarte Mischfarben, die ebenfalls zur
// transparenten Außenfläche gehören.
static bool ui_magenta_kandidat(uint8_t r, uint8_t g, uint8_t b) {
  return r >= 150 && b >= 150 && g <= 135 && abs((int)r - (int)b) <= 60;
}

static bool ui_bmp_fehler(const char* pfad, const char* grund) {
  static unsigned long letzte_meldung = 0;
  unsigned long jetzt = millis();
  if (!letzte_meldung || jetzt - letzte_meldung >= 2000UL) {
    Serial.printf("Kachel-BMP: %s (%s)\n", pfad, grund);
    letzte_meldung = jetzt;
  }
  return false;
}

// Kacheln zeilenweise lesen. Es wird kein bildgrosser Heap-Puffer benoetigt.
static bool ui_bmp_zeichnen(const char* pfad, int x0, int y0, int w, int h, bool deckend) {
  if (!pfad || !sd_stand.mount_ok || w < 1 || w > 78 || h < 1 || h > 78) return false;
  sd_bus_sichern();
  File f = SD.open(pfad, FILE_READ);
  uint8_t hdr[54];
  if (!f || f.read(hdr, sizeof(hdr)) != sizeof(hdr) || hdr[0] != 'B' || hdr[1] != 'M') {
    if (f) f.close();
    sd_bus_freigeben();
    return ui_bmp_fehler(pfad, "Datei oder Kopf");
  }
  uint32_t off = (uint32_t)hdr[10] | ((uint32_t)hdr[11] << 8) | ((uint32_t)hdr[12] << 16) | ((uint32_t)hdr[13] << 24);
  int32_t bw = (int32_t)((uint32_t)hdr[18] | ((uint32_t)hdr[19] << 8) | ((uint32_t)hdr[20] << 16) | ((uint32_t)hdr[21] << 24));
  int32_t bh = (int32_t)((uint32_t)hdr[22] | ((uint32_t)hdr[23] << 8) | ((uint32_t)hdr[24] << 16) | ((uint32_t)hdr[25] << 24));
  int stride = (w * 3 + 3) & ~3;
  if (bw != w || (bh != h && bh != -h) || hdr[26] != 1 || hdr[27] != 0 ||
      hdr[28] != 24 || hdr[29] != 0 || hdr[30] || hdr[31] || hdr[32] || hdr[33] ||
      off < 54 || off > f.size() || (size_t)stride * h > f.size() - off || !f.seek(off)) {
    f.close(); sd_bus_freigeben(); return ui_bmp_fehler(pfad, "Format oder Groesse");
  }
  uint8_t roh[240];
  uint16_t pixel[78];
  bool matte[78];
  bool swap_alt = tft.getSwapBytes();
  tft.setSwapBytes(true);
  for (int row = 0; row < h; ++row) {
    sd_bus_sichern();
    bool ok = f.read(roh, stride) == (size_t)stride;
    sd_bus_freigeben();
    if (!ok) {
      sd_bus_sichern(); f.close(); sd_bus_freigeben();
      tft.setSwapBytes(swap_alt);
      return ui_bmp_fehler(pfad, "Lesefehler");
    }
    int y = y0 + (bh < 0 ? row : h - 1 - row);
    for (int x = 0; x < w; ++x) {
      uint8_t b = roh[x*3], g = roh[x*3+1], r = roh[x*3+2];
      pixel[x] = tft.color565(r, g, b);
      matte[x] = !deckend && ui_magenta_kandidat(r, g, b);
    }
    // Nur die von links und rechts erreichbare Matte auslassen.
    int links = 0, rechts = w - 1;
    while (links < w && matte[links]) ++links;
    while (rechts >= links && matte[rechts]) --rechts;
    if (rechts >= links) tft.pushImage(x0 + links, y, rechts - links + 1, 1, pixel + links);
  }
  sd_bus_sichern(); f.close(); sd_bus_freigeben();
  tft.setSwapBytes(swap_alt);
  return true;
}

bool ui_kachel_bmp_zeichnen(int theme, int x, int y, int w, int h) {
  if (theme < 0 || theme >= 5) theme = 0;
  if (!((w == 68 && h == 78) || (w == 72 && h == 38) || (w == 78 && h == 58))) return false;
  char pfad[72];
  snprintf(pfad, sizeof(pfad), "/texturen/ui/kachel/%s_%dx%d.bmp", UI_THEME_NAME[theme], w, h);
  return ui_bmp_zeichnen(pfad, x, y, w, h, false);
}

bool ui_startleiste_bmp_zeichnen(int theme) {
  if (theme < 0 || theme >= 5) theme = 0;
  // Fester Puffer verhindert einen spaeten Heap-Fehler der Statusleiste.
  static uint16_t pixel[SCREEN_W * HEADER_HOEHE];
  static int geladenes_theme = -1;
  static int versuch_theme = -1;
  static unsigned long letzter_fehler = 0;
  if (!sd_stand.mount_ok) return false;
  if (geladenes_theme != theme) {
    if (versuch_theme == theme && millis() - letzter_fehler < 10000UL) return false;
    geladenes_theme = -1;
    char pfad[64];
    snprintf(pfad, sizeof(pfad), "/texturen/ui/startleiste/%s", UI_STARTLEISTE_DATEI[theme]);
    sd_bus_sichern();
    File f = SD.open(pfad, FILE_READ);
    uint8_t hdr[54], zeile[SCREEN_W * 3];
    bool ok = f && f.read(hdr, sizeof(hdr)) == sizeof(hdr) && hdr[0] == 'B' && hdr[1] == 'M';
    uint32_t off = 0;
    int32_t h = 0;
    if (ok) {
      off = (uint32_t)hdr[10] | ((uint32_t)hdr[11] << 8) | ((uint32_t)hdr[12] << 16) | ((uint32_t)hdr[13] << 24);
      int32_t w = (int32_t)((uint32_t)hdr[18] | ((uint32_t)hdr[19] << 8) | ((uint32_t)hdr[20] << 16) | ((uint32_t)hdr[21] << 24));
      h = (int32_t)((uint32_t)hdr[22] | ((uint32_t)hdr[23] << 8) | ((uint32_t)hdr[24] << 16) | ((uint32_t)hdr[25] << 24));
      ok = w == SCREEN_W && (h == HEADER_HOEHE || h == -HEADER_HOEHE) &&
           hdr[26] == 1 && hdr[27] == 0 && hdr[28] == 24 && hdr[29] == 0 &&
           !hdr[30] && !hdr[31] && !hdr[32] && !hdr[33] && off >= 54 &&
           off <= f.size() && (size_t)SCREEN_W * 3 * HEADER_HOEHE <= f.size() - off;
    }
    // Den inneren Bereich der alten Textur auf volle 320 x 22 Pixel
    // abbilden. Die in den alten BMPs eingemalten Rahmen bleiben aussen vor.
    for (int y = 0; ok && y < HEADER_HOEHE; ++y) {
      int sy = 8 + y * 7 / HEADER_HOEHE;
      int file_row = h < 0 ? sy : HEADER_HOEHE - 1 - sy;
      ok = f.seek(off + (uint32_t)file_row * SCREEN_W * 3) &&
           f.read(zeile, sizeof(zeile)) == sizeof(zeile);
      if (!ok) break;
      for (int x = 0; x < SCREEN_W; ++x) {
        int sx = 24 + x * 272 / SCREEN_W;
        uint8_t b = zeile[sx*3], g = zeile[sx*3+1], r = zeile[sx*3+2];
        // Silber abdunkeln, damit Uhrzeit und Symbole lesbar bleiben.
        if (theme == 1) { r = r * 2 / 5; g = g * 2 / 5; b = b * 2 / 5; }
        pixel[y * SCREEN_W + x] = tft.color565(r, g, b);
      }
    }
    if (f) f.close();
    sd_bus_freigeben();
    if (!ok) {
      versuch_theme = theme;
      letzter_fehler = millis();
      Serial.printf("Startleisten-BMP nicht geladen: %s\n", pfad);
      return false;
    }
    geladenes_theme = theme;
    versuch_theme = -1;
  }
  bool swap_alt = tft.getSwapBytes();
  tft.setSwapBytes(true);
  tft.pushImage(0, 0, SCREEN_W, HEADER_HOEHE, pixel);
  tft.setSwapBytes(swap_alt);
  return true;
}
