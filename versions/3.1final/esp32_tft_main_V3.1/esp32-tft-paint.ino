// ============================================================================
//  PROGRAMM: PAINT (prog_aktiv == PROG_PAINT)
//  Freihandzeichnen mit dem Finger. Palette unten + Clear + Disketten-Button.
//  Diskette speichert das gemalte Bild als BMP auf SD-Karte in /paint/
// ============================================================================

#define PAINT_TOOL_H     30
#define PAINT_TOOL_Y     (SCREEN_H - PAINT_TOOL_H)
#define PAINT_FARBEN_N   8
#define PAINT_RADIUS     3

uint16_t paint_palette[PAINT_FARBEN_N];
uint16_t paint_farbe = 0xFFFF;
int paint_letzter_x = -1;
int paint_letzter_y = -1;
bool paint_werkzeug_verbraucht = false;

// Positionen der Extra-Buttons (Clear + Save)
int paint_btn_clear_x = 0;
int paint_btn_save_x  = 0;
int paint_btn_w       = 28;
int paint_btn_h       = 0;

void paint_palette_fuellen() {
  paint_palette[0] = tft.color565(0, 0, 0);
  paint_palette[1] = tft.color565(255, 255, 255);
  paint_palette[2] = tft.color565(200, 40, 40);
  paint_palette[3] = tft.color565(220, 120, 30);
  paint_palette[4] = tft.color565(220, 200, 40);
  paint_palette[5] = tft.color565(40, 160, 70);
  paint_palette[6] = tft.color565(40, 90, 200);
  paint_palette[7] = tft.color565(160, 50, 160);
}

// Kleine Diskette (3.5"-Look) zeichnen
void paint_diskette_zeichnen(int cx, int cy, int s) {
  if (grafik_zeichnen("/texturen/programme/paint/speichern.bmp", cx, cy, s, s)) return;
  // Gehaeuse
  tft.fillRoundRect(cx - s/2, cy - s/2, s, s, 2, tft.color565(40, 90, 160));
  // Metall-Shutter
  tft.fillRect(cx - s/2 + 2, cy - s/2 + 2, s - 4, s/3, tft.color565(180, 185, 190));
  // Label
  tft.fillRect(cx - s/2 + 3, cy + 1, s - 6, s/3, tft.color565(240, 240, 245));
  // Schreibschutz-Schieber
  tft.fillRect(cx + s/2 - 6, cy - s/2 + 3, 3, 5, tft.color565(30, 30, 35));
}

void paint_werkzeugleiste_zeichnen() {
  tft.fillRect(0, PAINT_TOOL_Y, SCREEN_W, PAINT_TOOL_H, tft.color565(30, 32, 38));
  int swatch = 24;
  int gap = 2;
  int start_x = 3;
  for (int i = 0; i < PAINT_FARBEN_N; i++) {
    int x = start_x + i * (swatch + gap);
    int y = PAINT_TOOL_Y + 3;
    tft.fillRoundRect(x, y, swatch, PAINT_TOOL_H - 6, 3, paint_palette[i]);
    if (paint_palette[i] == paint_farbe) {
      tft.drawRoundRect(x, y, swatch, PAINT_TOOL_H - 6, 3, FARBE_RAHMEN_AKTIV);
      tft.drawRoundRect(x + 1, y + 1, swatch - 2, PAINT_TOOL_H - 8, 2, FARBE_RAHMEN_AKTIV);
    } else {
      tft.drawRoundRect(x, y, swatch, PAINT_TOOL_H - 6, 3, FARBE_RAHMEN);
    }
  }

  // Clear-Button (C)
  paint_btn_h = PAINT_TOOL_H - 6;
  paint_btn_clear_x = start_x + PAINT_FARBEN_N * (swatch + gap) + 4;
  tft.fillRoundRect(paint_btn_clear_x, PAINT_TOOL_Y + 3, paint_btn_w, paint_btn_h, 3,
                    tft.color565(70, 70, 78));
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(70, 70, 78));
  if (!grafik_zeichnen("/texturen/programme/paint/loeschen.bmp", paint_btn_clear_x + paint_btn_w / 2,
                       PAINT_TOOL_Y + PAINT_TOOL_H / 2, 16, 16))
    tft.drawString("C", paint_btn_clear_x + paint_btn_w / 2, PAINT_TOOL_Y + PAINT_TOOL_H / 2, 2);

  // Disketten-Button (Speichern)
  paint_btn_save_x = paint_btn_clear_x + paint_btn_w + 4;
  tft.fillRoundRect(paint_btn_save_x, PAINT_TOOL_Y + 3, paint_btn_w, paint_btn_h, 3,
                    tft.color565(50, 90, 130));
  paint_diskette_zeichnen(paint_btn_save_x + paint_btn_w / 2,
                          PAINT_TOOL_Y + PAINT_TOOL_H / 2, 16);
}

void paint_leinwand_leeren() {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, PAINT_TOOL_Y - HEADER_HOEHE, TFT_BLACK);
}

// BMP 16-bit (RGB565) speichern – kompatibel mit den meisten Bildbetrachtern
bool paint_als_bmp_speichern() {
  if (!sd_stand.mount_ok) return false;

  // Ordner anlegen
  sd_bus_sichern();
  if (!SD.exists("/paint")) {
    SD.mkdir("/paint");
  }

  // Dateiname mit Zeitstempel
  char fname[40];
  time_t jetzt = time(nullptr);
  struct tm *lt = localtime(&jetzt);
  snprintf(fname, sizeof(fname), "/paint/bild_%04d%02d%02d_%02d%02d%02d.bmp",
           lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday,
           lt->tm_hour, lt->tm_min, lt->tm_sec);

  int x0 = 0;
  int y0 = HEADER_HOEHE;
  int w  = SCREEN_W;
  int h  = PAINT_TOOL_Y - HEADER_HOEHE;

  // BMP Header (14) + DIB Header (40) = 54 Bytes
  // Pixeldaten: 16-bit RGB565, zeilenweise von unten nach oben, 4-Byte-aligned
  int row_bytes = ((w * 2 + 3) / 4) * 4;   // Padding auf 4 Byte
  uint32_t pixel_bytes = (uint32_t)row_bytes * h;
  uint32_t file_size = 54 + pixel_bytes;

  File f = SD.open(fname, FILE_WRITE);
  if (!f) {
    sd_bus_freigeben();
    return false;
  }

  // BITMAPFILEHEADER
  uint8_t bfh[14] = {
    'B', 'M',
    (uint8_t)(file_size), (uint8_t)(file_size >> 8),
    (uint8_t)(file_size >> 16), (uint8_t)(file_size >> 24),
    0, 0, 0, 0,
    54, 0, 0, 0
  };
  f.write(bfh, 14);

  // BITMAPINFOHEADER (40 Bytes) – BI_BITFIELDS + RGB565 Masken
  uint8_t bih[40] = {0};
  bih[0] = 40;                          // biSize
  bih[4] = (uint8_t)(w); bih[5] = (uint8_t)(w >> 8);
  bih[8] = (uint8_t)(h); bih[9] = (uint8_t)(h >> 8);
  bih[12] = 1;                          // biPlanes
  bih[14] = 16;                         // biBitCount
  bih[16] = 3;                          // BI_BITFIELDS
  // biSizeImage
  bih[20] = (uint8_t)(pixel_bytes);
  bih[21] = (uint8_t)(pixel_bytes >> 8);
  bih[22] = (uint8_t)(pixel_bytes >> 16);
  bih[23] = (uint8_t)(pixel_bytes >> 24);
  // Masken: R=0xF800, G=0x07E0, B=0x001F
  // werden nach dem Header geschrieben (zusaetzliche 12 Bytes bei BI_BITFIELDS)
  f.write(bih, 40);

  // Farbmasken (12 Bytes)
  uint8_t masks[12] = {
    0x00, 0xF8, 0x00, 0x00,   // R
    0xE0, 0x07, 0x00, 0x00,   // G
    0x1F, 0x00, 0x00, 0x00    // B
  };
  f.write(masks, 12);

  // Pixel von unten nach oben lesen und schreiben
  uint8_t *row = (uint8_t*)malloc(row_bytes);
  if (!row) {
    f.close();
    sd_bus_freigeben();
    return false;
  }
  memset(row, 0, row_bytes);

  for (int y = h - 1; y >= 0; y--) {
    for (int x = 0; x < w; x++) {
      uint16_t c = tft.readPixel(x0 + x, y0 + y);
      row[x * 2]     = (uint8_t)(c & 0xFF);
      row[x * 2 + 1] = (uint8_t)(c >> 8);
    }
    f.write(row, row_bytes);
  }
  free(row);
  f.close();
  sd_bus_freigeben();

  // Kurze Bestaetigung NUR in der Werkzeugleiste (nicht ueber dem Bild)
  tft.fillRect(0, PAINT_TOOL_Y, SCREEN_W, SCREEN_H - PAINT_TOOL_Y, tft.color565(30, 100, 60));
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(30, 100, 60));
  tft.drawString("Bild gespeichert", SCREEN_W / 2, PAINT_TOOL_Y + (SCREEN_H - PAINT_TOOL_Y) / 2, 2);
  delay(700);
  // Werkzeugleiste wiederherstellen – Leinwand bleibt unberuehrt
  paint_werkzeugleiste_zeichnen();
  return true;
}

void paint_starten() {
  paint_palette_fuellen();
  paint_farbe = paint_palette[1];
  paint_letzter_x = -1;
  paint_werkzeug_verbraucht = false;
  paint_leinwand_leeren();
  paint_werkzeugleiste_zeichnen();
}

void paint_verlassen() {
  paint_letzter_x = -1;
}

void paint_strich_ende() {
  paint_letzter_x = -1;
  paint_werkzeug_verbraucht = false;
}

void paint_punkt_clip(int x, int y) {
  int y_min = HEADER_HOEHE + PAINT_RADIUS;
  int y_max = PAINT_TOOL_Y - 1 - PAINT_RADIUS;
  if (y < y_min) y = y_min;
  if (y > y_max) y = y_max;
  if (x < PAINT_RADIUS) x = PAINT_RADIUS;
  if (x > SCREEN_W - 1 - PAINT_RADIUS) x = SCREEN_W - 1 - PAINT_RADIUS;
  tft.fillCircle(x, y, PAINT_RADIUS, paint_farbe);
}

void paint_linie(int x0, int y0, int x1, int y1) {
  int dx = abs(x1 - x0);
  int dy = abs(y1 - y0);
  int steps = dx > dy ? dx : dy;
  if (steps == 0) {
    paint_punkt_clip(x0, y0);
    return;
  }
  for (int i = 0; i <= steps; i++) {
    int x = x0 + (x1 - x0) * i / steps;
    int y = y0 + (y1 - y0) * i / steps;
    paint_punkt_clip(x, y);
  }
}

void paint_werkzeug_antippen(int x) {
  int swatch = 24;
  int gap = 2;
  int start_x = 3;
  for (int i = 0; i < PAINT_FARBEN_N; i++) {
    int sx = start_x + i * (swatch + gap);
    if (x >= sx && x < sx + swatch) {
      paint_farbe = paint_palette[i];
      paint_werkzeugleiste_zeichnen();
      led_fx_paint565(paint_farbe);
      return;
    }
  }
  // Clear
  if (x >= paint_btn_clear_x && x < paint_btn_clear_x + paint_btn_w) {
    paint_leinwand_leeren();
    return;
  }
  // Save (Diskette)
  if (x >= paint_btn_save_x && x < paint_btn_save_x + paint_btn_w) {
    paint_als_bmp_speichern();
    return;
  }
}

void paint_touch_halten() {
  if (touch_y >= PAINT_TOOL_Y) {
    if (!paint_werkzeug_verbraucht) {
      paint_werkzeug_antippen(touch_x);
      paint_werkzeug_verbraucht = true;
    }
    paint_letzter_x = -1;
    return;
  }
  if (touch_y <= HEADER_HOEHE) {
    return;
  }
  paint_werkzeug_verbraucht = false;
  if (paint_letzter_x < 0) {
    paint_punkt_clip(touch_x, touch_y);
  } else {
    paint_linie(paint_letzter_x, paint_letzter_y, touch_x, touch_y);
  }
  paint_letzter_x = touch_x;
  paint_letzter_y = touch_y;
}
