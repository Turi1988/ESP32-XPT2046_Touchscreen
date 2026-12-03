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
