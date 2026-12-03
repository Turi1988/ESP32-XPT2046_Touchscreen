// ============================================================================
//  BOOTSCREEN + SD-PNG  (esp32-tft-boot.ino)
//
//  Beim Start: Logo /turios_logo_2c.png von der SD-Karte (ca. 3 s).
//  Bibliothek: PNGdec (Arduino-Bibliotheksverwaltung).
//
//  Datei wird komplett in RAM geladen und per openRAM dekodiert.
//  So umgehen wir Arduino-Prototyp-Probleme mit PNGFILE-Callbacks.
// ============================================================================

#include <PNGdec.h>

#define BOOT_DAUER_MS   3000
#define BOOT_LOGO_PFAD  "/turios_logo_2c.png"

static PNG boot_png;
static int boot_png_x = 0;
static int boot_png_y = 0;

// Draw-Callback – Signatur ohne PNGFILE (Arduino-IDE-freundlich)
static int boot_png_draw(PNGDRAW *pDraw) {
  uint16_t zeile[320];
  if (pDraw->iWidth > 320) return 0;
  // TFT_eSPI erwartet bei pushImage typischerweise Big-Endian RGB565
  // (wie in den offiziellen Bodmer-PNGdec-Beispielen)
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
  delay(1);
}

static void boot_text_fallback(const char* grund) {
  tft.fillScreen(tft.color565(8, 16, 32));
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(tft.color565(255, 220, 80), tft.color565(8, 16, 32));
  tft.drawString("TURIOS", SCREEN_W / 2, SCREEN_H / 2 - 28, 4);
  tft.setTextColor(FARBE_TEXT, tft.color565(8, 16, 32));
  tft.drawString("ESP32 TFT", SCREEN_W / 2, SCREEN_H / 2 + 8, 2);
  if (grund && grund[0]) {
    tft.setTextColor(tft.color565(180, 120, 120), tft.color565(8, 16, 32));
    tft.drawString(grund, SCREEN_W / 2, SCREEN_H / 2 + 36, 1);
  }
  tft.setTextColor(tft.color565(140, 150, 160), tft.color565(8, 16, 32));
  tft.drawString("starte ...", SCREEN_W / 2, SCREEN_H / 2 + 56, 1);
  Serial.printf("Boot: Text-Fallback (%s)\n", grund ? grund : "-");
}

// Robuster SD-Mount nur fuer den Boot (eigene Retries, niedrige Taktung)
static bool boot_sd_bereitstellen() {
  if (sd_stand.mount_ok) {
    // Schon gemountet – kurz pruefen ob Dateisystem noch antwortet
    boot_sd_bus_sichern();
    File probe = SD.open("/");
    if (probe) {
      probe.close();
      return true;
    }
    Serial.println("Boot: SD war gemountet, antwortet aber nicht – remount");
    SD.end();
    sd_stand.mount_ok = false;
    delay(50);
  }

  boot_sd_bus_sichern();

  // Mehrere Versuche, erst langsam (1 MHz), dann 4 MHz
  const uint32_t takte[] = { 1000000, 4000000, 4000000 };
  for (int i = 0; i < 3; i++) {
    Serial.printf("Boot: SD-Mount Versuch %d bei %lu Hz\n", i + 1, (unsigned long)takte[i]);
    boot_sd_bus_sichern();
    if (SD.begin(SD_CS_PIN, tft.getSPIinstance(), takte[i])) {
      sd_stand.mount_ok = true;
      sd_stand.spi_hz = takte[i];
      Serial.println("Boot: SD-Mount OK");
      return true;
    }
    SD.end();
    delay(80);
  }
  Serial.println("Boot: SD-Mount endgueltig fehlgeschlagen");
  return false;
}

bool boot_logo_zeichnen() {
  if (!boot_sd_bereitstellen()) {
    boot_text_fallback("SD nicht bereit");
    return false;
  }

  boot_sd_bus_sichern();

  File f = SD.open(BOOT_LOGO_PFAD, FILE_READ);
  if (!f) {
    Serial.println("Boot: Logo-Datei nicht gefunden: " BOOT_LOGO_PFAD);
    boot_text_fallback("Logo fehlt auf SD");
    return false;
  }

  size_t groesse = f.size();
  if (groesse < 32 || groesse > 180000) {
    Serial.printf("Boot: ungueltige Dateigroesse %u\n", (unsigned)groesse);
    f.close();
    boot_text_fallback("Logo-Datei defekt");
    return false;
  }

  uint8_t *puffer = (uint8_t *)malloc(groesse);
  if (!puffer) {
    Serial.println("Boot: kein RAM fuer PNG");
    f.close();
    boot_text_fallback("kein RAM");
    return false;
  }

  size_t gelesen = f.read(puffer, groesse);
  f.close();
  boot_sd_bus_sichern();

  if (gelesen != groesse) {
    Serial.println("Boot: Lesen unvollstaendig");
    free(puffer);
    boot_text_fallback("SD-Lesen fehlgeschlagen");
    return false;
  }

  int rc = boot_png.openRAM(puffer, (int)groesse, boot_png_draw);
  if (rc != PNG_SUCCESS) {
    Serial.printf("Boot: openRAM fehlgeschlagen (%d)\n", rc);
    free(puffer);
    boot_text_fallback("PNG oeffnen fehlgeschlagen");
    return false;
  }

  int w = boot_png.getWidth();
  int h = boot_png.getHeight();
  Serial.printf("Boot: Logo %dx%d (%u Bytes)\n", w, h, (unsigned)groesse);

  if (w <= 0 || h <= 0 || w > SCREEN_W || h > SCREEN_H) {
    Serial.println("Boot: ungueltige Bildmasse");
    boot_png.close();
    free(puffer);
    boot_text_fallback("Logo zu gross");
    return false;
  }

  boot_png_x = (SCREEN_W - w) / 2;
  boot_png_y = (SCREEN_H - h) / 2;
  if (boot_png_x < 0) boot_png_x = 0;
  if (boot_png_y < 0) boot_png_y = 0;

  tft.fillScreen(tft.color565(8, 16, 32));
  tft.startWrite();
  rc = boot_png.decode(nullptr, 0);
  tft.endWrite();
  boot_png.close();
  free(puffer);
  boot_sd_bus_sichern();

  if (rc != PNG_SUCCESS) {
    Serial.printf("Boot: decode fehlgeschlagen (%d)\n", rc);
    boot_text_fallback("PNG decode Fehler");
    return false;
  }

  Serial.println("Boot: Logo erfolgreich gezeichnet");
  return true;
}

void boot_screen_zeigen() {
  Serial.println("Boot: Screen start");
  // Kurzer dunkler Hintergrund, damit nicht lange schwarz/Muell zu sehen ist
  tft.fillScreen(tft.color565(8, 16, 32));

  bool ok = boot_logo_zeichnen();
  // Bei Erfolg: Logo bleibt stehen; bei Fehler hat Fallback schon gezeichnet
  (void)ok;

  delay(BOOT_DAUER_MS);
  Serial.println("Boot: Screen ende");
}
