// ============================================================================
//  BOOTSCREEN  (esp32-tft-boot.ino)
//
//  USE_BOOT_PNG 1 = Logo /turios_logo_2c.png von SD (braucht PNGdec, ~Flash)
//  USE_BOOT_PNG 0 = nur Text-Bootscreen (spart deutlich Flash – empfohlen)
// ============================================================================

#ifndef USE_BOOT_PNG
#define USE_BOOT_PNG  0
#endif

#define BOOT_DAUER_MS   2500
#define BOOT_LOGO_PFAD  "/turios_logo_2c.png"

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

#if USE_BOOT_PNG
static bool boot_sd_bereit() {
  boot_sd_bus_sichern();
  if (sd_stand.mount_ok && SD.cardType() != CARD_NONE) return true;
  const uint32_t takte[] = { 1000000, 4000000, 10000000 };
  for (int i = 0; i < 3; i++) {
    boot_sd_bus_sichern();
    if (SD.begin(SD_CS_PIN, SPI, takte[i])) {
      sd_stand.mount_ok = true;
      return true;
    }
  }
  return false;
}

static bool boot_logo_zeichnen() {
  if (!boot_sd_bereit()) return false;
  boot_sd_bus_sichern();
  File f = SD.open(BOOT_LOGO_PFAD, FILE_READ);
  if (!f) return false;
  size_t groesse = f.size();
  if (groesse < 64 || groesse > 80000) { f.close(); return false; }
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
  if (w <= 0 || h <= 0) { boot_png.close(); free(puffer); return false; }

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

void boot_screen_zeigen() {
  tft.fillScreen(tft.color565(8, 16, 32));
#if USE_BOOT_PNG
  if (!boot_logo_zeichnen())
    boot_text_fallback(nullptr);
#else
  boot_text_fallback(nullptr);
#endif
  delay(BOOT_DAUER_MS);
}
