// 24-Bit-BMP-Rahmen mit exakt RGB(255,0,255) als Transparenzfarbe.
// Zeilenweise lesen, damit kein vollstaendiger Bildpuffer im RAM liegt.
bool ui_rahmen_zeichnen(const char* pfad, int x0, int y0, int w, int h) {
  if (!pfad || !sd_stand.mount_ok || w < 1 || h < 1 ||
      w > SCREEN_W || h > SCREEN_H || x0 < 0 || y0 < 0 ||
      x0 > SCREEN_W - w || y0 > SCREEN_H - h) return false;

  sd_bus_sichern();
  File f = SD.open(pfad, FILE_READ);
  uint8_t hdr[54];
  if (!f || f.read(hdr, sizeof(hdr)) != sizeof(hdr) || hdr[0] != 'B' || hdr[1] != 'M') {
    if (f) f.close();
    sd_bus_freigeben();
    return false;
  }
  uint32_t offset = (uint32_t)hdr[10] | ((uint32_t)hdr[11] << 8) |
                    ((uint32_t)hdr[12] << 16) | ((uint32_t)hdr[13] << 24);
  uint32_t dib = (uint32_t)hdr[14] | ((uint32_t)hdr[15] << 8) |
                 ((uint32_t)hdr[16] << 16) | ((uint32_t)hdr[17] << 24);
  int32_t bw = (int32_t)((uint32_t)hdr[18] | ((uint32_t)hdr[19] << 8) |
                         ((uint32_t)hdr[20] << 16) | ((uint32_t)hdr[21] << 24));
  int32_t bh = (int32_t)((uint32_t)hdr[22] | ((uint32_t)hdr[23] << 8) |
                         ((uint32_t)hdr[24] << 16) | ((uint32_t)hdr[25] << 24));
  uint32_t kompression = (uint32_t)hdr[30] | ((uint32_t)hdr[31] << 8) |
                         ((uint32_t)hdr[32] << 16) | ((uint32_t)hdr[33] << 24);
  int stride = (w * 3 + 3) & ~3;
  if (dib < 40 || bw != w || (bh != h && bh != -h) ||
      hdr[26] != 1 || hdr[27] != 0 || hdr[28] != 24 || hdr[29] != 0 ||
      kompression != 0 || offset < 54 || offset > f.size() ||
      (uint32_t)(stride * h) > f.size() - offset || !f.seek(offset)) {
    f.close();
    sd_bus_freigeben();
    return false;
  }
  sd_bus_freigeben();

  uint8_t roh[SCREEN_W * 3 + 3];
  uint16_t pixel[SCREEN_W];
  bool swap_alt = tft.getSwapBytes();
  tft.setSwapBytes(true);
  for (int row = 0; row < h; row++) {
    sd_bus_sichern();
    bool ok = f.read(roh, stride) == (size_t)stride;
    sd_bus_freigeben();
    if (!ok) {
      sd_bus_sichern();
      f.close();
      sd_bus_freigeben();
      tft.setSwapBytes(swap_alt);
      return false;
    }
    int y = y0 + (bh < 0 ? row : h - 1 - row);
    int start = -1;
    for (int x = 0; x <= w; x++) {
      // Vor der RGB565-Konvertierung auf die exakten 24-Bit-Werte pruefen.
      bool sichtbar = x < w && !(roh[x * 3] == 255 && roh[x * 3 + 1] == 0 &&
                                 roh[x * 3 + 2] == 255);
      if (sichtbar) {
        if (start < 0) start = x;
        pixel[x] = tft.color565(roh[x * 3 + 2], roh[x * 3 + 1], roh[x * 3]);
      } else if (start >= 0) {
        tft.pushImage(x0 + start, y, x - start, 1, pixel + start);
        start = -1;
      }
    }
  }
  sd_bus_sichern();
  f.close();
  sd_bus_freigeben();
  tft.setSwapBytes(swap_alt);
  return true;
}
