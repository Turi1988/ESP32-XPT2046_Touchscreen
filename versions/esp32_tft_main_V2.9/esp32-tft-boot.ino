// ============================================================================
//  BOOTSCREEN  (esp32-tft-boot.ino)
//
//  Logos: unkomprimierte BMP (24- oder 16-Bit) auf der SD
//    Ordner:  /boot/*.bmp     (empfohlen, mehrere Logos)
//    Legacy:  /turios_logo.bmp (einzelne Datei im Root)
//
//  Optional PNG: USE_BOOT_PNG 1 + PNGdec (mehr Flash!)
//
//  Einstellungen → Boot:
//    An/Aus, Modus Fest/Rotierend, Logo wählen (< >)
// ============================================================================

#ifndef USE_BOOT_PNG
#define USE_BOOT_PNG  0
#endif

#define BOOT_DAUER_MS       2500
#define BOOT_ORDNER         "/boot"
#define BOOT_BMP_LEGACY     "/turios_logo.bmp"
#define BOOT_LOGO_PFAD      "/turios_logo_2c.png"
#define BOOT_MAX_LOGOS      12
#define BOOT_NAME_LEN       28

// Aus config.txt (Main)
// boot_screen_aktiv – An/Aus
// boot_mode: 0=Fest (ein Logo), 1=Rotierend (jedes Boot nächstes)
// boot_idx:  gewählter Index bei Fest / aktueller bei Rotate

int  boot_mode = 0;     // 0 fest, 1 rotierend
int  boot_idx  = 0;     // gewähltes Logo

// Liste der gefundenen Logos (Dateiname ohne Pfad)
char boot_logos[BOOT_MAX_LOGOS][BOOT_NAME_LEN];
int  boot_logos_anzahl = 0;

#if USE_BOOT_PNG
#include <PNGdec.h>
static PNG boot_png;
static int boot_png_x = 0, boot_png_y = 0;
static int boot_png_draw(PNGDRAW *pDraw) {
  uint16_t zeile[320];
  if (pDraw->iWidth > 320) return 0;
  boot_png.getLineAsRGB565(pDraw, zeile, PNG_RGB565_BIG_ENDIAN, 0x00000000);
  tft.pushImage(boot_png_x, boot_png_y + pDraw->y, pDraw->iWidth, 1, zeile);
  return 1;
}
#endif

static void boot_sd_bus_sichern() {
  digitalWrite(TOUCH_CS_PIN, HIGH);
  digitalWrite(SD_CS_PIN, HIGH);
#ifdef TFT_CS
  digitalWrite(TFT_CS, HIGH);
#endif
  delay(1);
}

static void boot_text_fallback(const char* /*grund*/) {
  tft.fillScreen(tft.color565(8, 16, 32));
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(tft.color565(255, 220, 80), tft.color565(8, 16, 32));
  tft.drawString("TURIOS", SCREEN_W / 2, SCREEN_H / 2 - 28, 4);
  tft.setTextColor(FARBE_TEXT, tft.color565(8, 16, 32));
  tft.drawString("ESP32 TFT", SCREEN_W / 2, SCREEN_H / 2 + 8, 2);
}

static bool boot_sd_bereit() {
  boot_sd_bus_sichern();
  if (sd_stand.mount_ok && SD.cardType() != CARD_NONE) return true;
  const uint32_t takte[] = { 1000000, 4000000, 10000000 };
  for (int i = 0; i < 3; i++) {
    boot_sd_bus_sichern();
    SD.end();
    delay(30);
    if (SD.begin(SD_CS_PIN, tft.getSPIinstance(), takte[i])) {
      sd_stand.mount_ok = true;
      sd_stand.spi_hz = takte[i];
      return true;
    }
  }
  return false;
}

static bool boot_name_ist_bmp(const char* name) {
  if (!name) return false;
  size_t n = strlen(name);
  if (n < 5) return false;
  const char* e = name + n - 4;
  return (e[0] == '.' &&
          (e[1] == 'b' || e[1] == 'B') &&
          (e[2] == 'm' || e[2] == 'M') &&
          (e[3] == 'p' || e[3] == 'P'));
}

// SD scannen: /boot/*.bmp, sonst Legacy-Datei
void boot_logos_scannen() {
  boot_logos_anzahl = 0;
  for (int i = 0; i < BOOT_MAX_LOGOS; i++) boot_logos[i][0] = '\0';
  if (!boot_sd_bereit()) return;

  boot_sd_bus_sichern();
  File dir = SD.open(BOOT_ORDNER);
  if (dir && dir.isDirectory()) {
    File e = dir.openNextFile();
    while (e && boot_logos_anzahl < BOOT_MAX_LOGOS) {
      if (!e.isDirectory()) {
        const char* nm = e.name();
        // Manche FS liefern "/boot/name.bmp"
        const char* base = strrchr(nm, '/');
        base = base ? base + 1 : nm;
        if (boot_name_ist_bmp(base)) {
          strncpy(boot_logos[boot_logos_anzahl], base, BOOT_NAME_LEN - 1);
          boot_logos[boot_logos_anzahl][BOOT_NAME_LEN - 1] = '\0';
          boot_logos_anzahl++;
        }
      }
      e.close();
      e = dir.openNextFile();
    }
    dir.close();
  }

  // Legacy-Root-Logo, falls Ordner leer
  if (boot_logos_anzahl == 0) {
    boot_sd_bus_sichern();
    if (SD.exists(BOOT_BMP_LEGACY)) {
      strncpy(boot_logos[0], "turios_logo.bmp", BOOT_NAME_LEN - 1);
      boot_logos[0][BOOT_NAME_LEN - 1] = '\0';
      boot_logos_anzahl = 1;
    }
  }

  if (boot_idx < 0) boot_idx = 0;
  if (boot_logos_anzahl > 0 && boot_idx >= boot_logos_anzahl)
    boot_idx = 0;
}

static void boot_pfad_bauen(int idx, char* out, size_t out_len) {
  out[0] = '\0';
  if (idx < 0 || idx >= boot_logos_anzahl) return;
  // Legacy-Root?
  if (strcmp(boot_logos[idx], "turios_logo.bmp") == 0 && !SD.exists("/boot/turios_logo.bmp")) {
    snprintf(out, out_len, "%s", BOOT_BMP_LEGACY);
  } else {
    snprintf(out, out_len, "%s/%s", BOOT_ORDNER, boot_logos[idx]);
  }
}

// BMP von beliebigem Pfad zeichnen
static bool boot_bmp_von_pfad(const char* pfad) {
  if (!pfad || !pfad[0]) return false;
  if (!boot_sd_bereit()) return false;
  boot_sd_bus_sichern();
  File f = SD.open(pfad, FILE_READ);
  if (!f) return false;

  uint8_t hdr[54];
  if (f.read(hdr, 54) != 54) { f.close(); return false; }
  if (hdr[0] != 'B' || hdr[1] != 'M') { f.close(); return false; }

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
  if (w <= 0 || h <= 0 || w > SCREEN_W || h > SCREEN_H || comp != 0) {
    f.close(); return false;
  }
  if (bpp != 24 && bpp != 16) { f.close(); return false; }

  int row_bytes = (bpp == 24) ? (w * 3) : (w * 2);
  int pad = (4 - (row_bytes & 3)) & 3;
  int stride = row_bytes + pad;
  if (!f.seek(data_off)) { f.close(); return false; }

  uint16_t* zeile = (uint16_t*)malloc((size_t)w * 2);
  uint8_t* roh = (uint8_t*)malloc((size_t)stride);
  if (!zeile || !roh) {
    free(zeile); free(roh); f.close();
    return false;
  }

  tft.fillScreen(tft.color565(8, 16, 32));
  int x0 = (SCREEN_W - w) / 2;
  int y0 = (SCREEN_H - h) / 2;
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;

  // RGB565-Pixel aus color565() benötigen für pushImage den Byte-Swap.
  tft.setSwapBytes(true);
  for (int row = 0; row < h; row++) {
    if (f.read(roh, stride) != stride) break;
    for (int x = 0; x < w; x++) {
      if (bpp == 24) {
        uint8_t b = roh[x * 3 + 0];
        uint8_t g = roh[x * 3 + 1];
        uint8_t r = roh[x * 3 + 2];
        zeile[x] = tft.color565(r, g, b);
      } else {
        zeile[x] = (uint16_t)roh[x * 2] | ((uint16_t)roh[x * 2 + 1] << 8);
      }
    }
    int dy = topdown ? row : (h - 1 - row);
    tft.pushImage(x0, y0 + dy, w, 1, zeile);
  }
  tft.setSwapBytes(false);
  free(zeile);
  free(roh);
  f.close();
  return true;
}

#if USE_BOOT_PNG
static bool boot_png_zeichnen() {
  if (!boot_sd_bereit()) return false;
  boot_sd_bus_sichern();
  File f = SD.open(BOOT_LOGO_PFAD, FILE_READ);
  if (!f) return false;
  size_t groesse = f.size();
  if (groesse < 64 || groesse > 120000) { f.close(); return false; }
  uint8_t* puffer = (uint8_t*)malloc(groesse);
  if (!puffer) { f.close(); return false; }
  if (f.read(puffer, groesse) != (int)groesse) {
    free(puffer); f.close(); return false;
  }
  f.close();
  int rc = boot_png.openRAM(puffer, (int)groesse, boot_png_draw);
  if (rc != PNG_SUCCESS) { free(puffer); return false; }
  int w = boot_png.getWidth();
  int h = boot_png.getHeight();
  if (w <= 0 || h <= 0 || w > SCREEN_W || h > SCREEN_H) {
    boot_png.close(); free(puffer); return false;
  }
  tft.fillScreen(tft.color565(8, 16, 32));
  boot_png_x = (SCREEN_W - w) / 2;
  boot_png_y = (SCREEN_H - h) / 2;
  if (boot_png_x < 0) boot_png_x = 0;
  if (boot_png_y < 0) boot_png_y = 0;
  rc = boot_png.decode(nullptr, 0);
  boot_png.close();
  free(puffer);
  return (rc == PNG_SUCCESS);
}
#endif

void led_boot_animation(unsigned long dauer_ms);

void boot_screen_zeigen() {
  tft.fillScreen(tft.color565(8, 16, 32));
  boot_logos_scannen();

  bool logo_ok = false;
  int show_idx = -1;

  if (boot_logos_anzahl > 0) {
    if (boot_idx < 0 || boot_idx >= boot_logos_anzahl) boot_idx = 0;
    show_idx = boot_idx;
    // Rotierend: nach diesem Boot Index weiterschalten
    if (boot_mode == 1) {
      boot_idx = (boot_idx + 1) % boot_logos_anzahl;
    }
  }

#if USE_BOOT_PNG
  if (!logo_ok) logo_ok = boot_png_zeichnen();
#endif

  if (!logo_ok && show_idx >= 0) {
    char pfad[48];
    boot_pfad_bauen(show_idx, pfad, sizeof(pfad));
    logo_ok = boot_bmp_von_pfad(pfad);
  }

  if (!logo_ok) logo_ok = boot_bmp_von_pfad(BOOT_BMP_LEGACY);
  if (!logo_ok) boot_text_fallback(nullptr);

  // Neuen Rotate-Index speichern
  if (boot_mode == 1 && boot_logos_anzahl > 1) {
    config_speichern();
  }

  led_boot_animation(BOOT_DAUER_MS);
}

const char* boot_logo_name(int idx) {
  if (idx < 0 || idx >= boot_logos_anzahl) return "-";
  return boot_logos[idx];
}
