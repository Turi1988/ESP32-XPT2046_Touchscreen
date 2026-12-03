// ============================================================================
//  BOOTSCREEN + SD-PNG  (esp32-tft-boot.ino)
//
//  Beim Start: 5 Sekunden /turios_logo_2c.png von der SD-Karte.
//  Bibliothek: PNGdec (Arduino-Bibliotheksverwaltung).
//
//  Hinweis: Datei wird komplett in RAM geladen und per openRAM dekodiert.
//  So umgehen wir Arduino-Prototyp-Probleme mit PNGFILE-Callbacks.
// ============================================================================

#include <PNGdec.h>

#define BOOT_DAUER_MS   5000
#define BOOT_LOGO_PFAD  "/turios_logo_2c.png"

static PNG boot_png;
static int boot_png_x = 0;
static int boot_png_y = 0;

// Nur Draw-Callback – Signatur ohne PNGFILE (Arduino-IDE-freundlich)
static int boot_png_draw(PNGDRAW *pDraw) {
  uint16_t zeile[320];
  if (pDraw->iWidth > 320) return 0;
  boot_png.getLineAsRGB565(pDraw, zeile, PNG_RGB565_BIG_ENDIAN, 0x00000000);
  tft.pushImage(boot_png_x, boot_png_y + pDraw->y, pDraw->iWidth, 1, zeile);
  return 1;
}

static void boot_sd_bus_sichern() {
  digitalWrite(TOUCH_CS_PIN, HIGH);
  digitalWrite(SD_CS_PIN, HIGH);
#ifdef TFT_CS
  digitalWrite(TFT_CS, HIGH);
#endif
}

static void boot_text_fallback() {
  tft.fillScreen(tft.color565(8, 16, 32));
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(tft.color565(255, 220, 80), tft.color565(8, 16, 32));
  tft.drawString("TURIOS", SCREEN_W / 2, SCREEN_H / 2 - 18, 4);
  tft.setTextColor(FARBE_TEXT, tft.color565(8, 16, 32));
  tft.drawString("ESP32 TFT", SCREEN_W / 2, SCREEN_H / 2 + 18, 2);
  tft.drawString("starte ...", SCREEN_W / 2, SCREEN_H / 2 + 48, 1);
}

bool boot_logo_zeichnen() {
  boot_sd_bus_sichern();

  if (!sd_stand.mount_ok) {
    if (!SD.begin(SD_CS_PIN, tft.getSPIinstance(), 4000000)) {
      Serial.println("Boot: SD nicht verfuegbar");
      return false;
    }
    sd_stand.mount_ok = true;
  }

  boot_sd_bus_sichern();

  File f = SD.open(BOOT_LOGO_PFAD, FILE_READ);
  if (!f) {
    Serial.println("Boot: Logo-Datei nicht gefunden");
    return false;
  }

  size_t groesse = f.size();
  if (groesse < 32 || groesse > 200000) {
    Serial.printf("Boot: ungueltige Dateigroesse %u\n", (unsigned)groesse);
    f.close();
    return false;
  }

  uint8_t *puffer = (uint8_t *)malloc(groesse);
  if (!puffer) {
    Serial.println("Boot: kein RAM fuer PNG");
    f.close();
    return false;
  }

  size_t gelesen = f.read(puffer, groesse);
  f.close();
  if (gelesen != groesse) {
    Serial.println("Boot: Lesen unvollstaendig");
    free(puffer);
    return false;
  }

  // openRAM braucht nur den Draw-Callback – keine PNGFILE-Typen in .ino
  int rc = boot_png.openRAM(puffer, (int)groesse, boot_png_draw);
  if (rc != PNG_SUCCESS) {
    Serial.printf("Boot: openRAM fehlgeschlagen (%d)\n", rc);
    free(puffer);
    return false;
  }

  int w = boot_png.getWidth();
  int h = boot_png.getHeight();
  Serial.printf("Boot: Logo %dx%d (%u Bytes)\n", w, h, (unsigned)groesse);

  boot_png_x = (SCREEN_W - w) / 2;
  boot_png_y = (SCREEN_H - h) / 2;
  if (boot_png_x < 0) boot_png_x = 0;
  if (boot_png_y < 0) boot_png_y = 0;

  tft.fillScreen(tft.color565(8, 16, 32));
  rc = boot_png.decode(nullptr, 0);
  boot_png.close();
  free(puffer);

  if (rc != PNG_SUCCESS) {
    Serial.printf("Boot: decode fehlgeschlagen (%d)\n", rc);
    return false;
  }
  return true;
}

void boot_screen_zeigen() {
  Serial.println("Boot: Screen start");
  if (!boot_logo_zeichnen()) {
    boot_text_fallback();
  }
  delay(BOOT_DAUER_MS);
  Serial.println("Boot: Screen ende");
}
