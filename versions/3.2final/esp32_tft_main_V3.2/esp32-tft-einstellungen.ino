#pragma GCC optimize ("Os")
// ============================================================================
//  EINSTELLUNGEN (view_index == 7)
//  Eigene Datei: esp32-tft-einstellungen.ino
//
//  Uebersicht: zwei Seiten mit einheitlichen 68x78-Kacheln (4x2 Raster).
//
//  Unterseiten:
//    - Standby: Timeout 0/5/10/15/30 min
//    - Uhrzeit: manuell Jahr/Monat/Tag/Stunde/Minute + NTP
//    - Touch: Info + 4-Punkt-Kalibrierung
//    - Highscores: alle bekannten HS-Dateien auf SD loeschen
//    - Display: Rotation 0° / 180°
//    - Temp.: Kalibrier-Offsets (SD /temp_offset.txt)
//    - Boot: Bootscreen An/Aus
//    - LED: SK6812 RGBW – Tabs Steuerung / Ambient (Farben+Anim)
//    - Feedback: Vibration + Buzzer (Pins in esp32-tft-feedback.ino)
// ============================================================================

#include <time.h>
#include <sys/time.h>

#define FARBE_EINST_STANDBY    tft.color565(48, 58, 72)
#define FARBE_EINST_UHRZEIT    tft.color565(48, 58, 72)
#define FARBE_EINST_TOUCH      tft.color565(48, 58, 72)
#define FARBE_EINST_HIGHSCORES tft.color565(48, 58, 72)
#define FARBE_EINST_DISPLAY    tft.color565(48, 58, 72)
#define FARBE_EINST_TEMP       tft.color565(48, 58, 72)
#define FARBE_EINST_BOOT       tft.color565(48, 58, 72)
#define FARBE_EINST_LED        tft.color565(48, 58, 72)
#define FARBE_EINST_FEEDBACK   tft.color565(48, 58, 72)
#define FARBE_EINST_SD         tft.color565(48, 58, 72)
#define FARBE_EINST_OTA        tft.color565(48, 58, 72)
#define FARBE_EINST_BTN        tft.color565(50, 90, 120)
#define FARBE_EINST_BTN_AKTIV  tft.color565(80, 140, 90)
#define FARBE_EINST_GEFAHR     tft.color565(140, 50, 50)
#define FARBE_EINST_OK         tft.color565(40, 120, 70)

struct EinstKachel {
  int x, y, breite, hoehe;
  uint16_t farbe;
  const char* name;
  int einst_id;
};

#define EINST_KACHEL_ANZ 8
EinstKachel einst_kacheln[EINST_KACHEL_ANZ];

static int einst_btn_x[40];
static int einst_btn_y[40];
static int einst_btn_w[40];
static int einst_btn_h[40];
static int einst_btn_id[40];
static int einst_btn_anzahl = 0;

static void einst_btn_clear() { einst_btn_anzahl = 0; }
static void einst_btn_add(int x, int y, int w, int h, int id) {
  if (einst_btn_anzahl >= 40) return;
  einst_btn_x[einst_btn_anzahl] = x;
  einst_btn_y[einst_btn_anzahl] = y;
  einst_btn_w[einst_btn_anzahl] = w;
  einst_btn_h[einst_btn_anzahl] = h;
  einst_btn_id[einst_btn_anzahl] = id;
  einst_btn_anzahl++;
}
static int einst_btn_hit() {
  for (int i = 0; i < einst_btn_anzahl; i++) {
    if (touch_x >= einst_btn_x[i] && touch_x <= einst_btn_x[i] + einst_btn_w[i] &&
        touch_y >= einst_btn_y[i] && touch_y <= einst_btn_y[i] + einst_btn_h[i]) {
      return einst_btn_id[i];
    }
  }
  return -1;
}

static int einst_reboot_x, einst_reboot_y, einst_reboot_w, einst_reboot_h;
static int einst_seite_x, einst_seite_y, einst_seite_w = 72, einst_seite_h = 18;

static int edit_jahr = 2026, edit_monat = 10, edit_tag = 5;
static int edit_stunde = 12, edit_minute = 0;
static bool uhr_edit_geladen = false;
static char uhr_status[40] = "";

static int kalib_schritt = 0;
static int kalib_rx[4], kalib_ry[4];
static char kalib_status[48] = "";

static char hs_status[48] = "";
static bool hs_bestaetigen = false;

static const char* HS_DATEIEN[] = {
  "/highscores/tetris_hs.txt",
  "/highscores/snake.txt",
  "/highscores/pipe_mania.txt",
  "/highscores/memory.txt",
  "/highscores/sudoku_easy.txt",
  "/highscores/sudoku_mittel.txt",
  "/highscores/sudoku_schwer.txt",
  "/highscores/tycoon.txt",
  "/highscores/viergewinnt.txt",
  "/highscores/airhockey.txt",
  "/highscores/breakout.txt",
  "/highscores/tictactoe.txt",
};
static const int HS_DATEIEN_ANZ = sizeof(HS_DATEIEN) / sizeof(HS_DATEIEN[0]);

static const int STANDBY_OPTIONEN[] = { 0, 5, 10, 15, 30 };
static const int STANDBY_OPTIONEN_ANZ = 5;

static void einst_zeit_aus_system_laden() {
  struct tm z;
  if (getLocalTime(&z, 0)) {
    edit_jahr   = z.tm_year + 1900;
    edit_monat  = z.tm_mon + 1;
    edit_tag    = z.tm_mday;
    edit_stunde = z.tm_hour;
    edit_minute = z.tm_min;
  }
  uhr_edit_geladen = true;
}

static bool einst_zeit_uebernehmen() {
  if (edit_monat < 1) edit_monat = 1;
  if (edit_monat > 12) edit_monat = 12;
  if (edit_tag < 1) edit_tag = 1;
  if (edit_tag > 31) edit_tag = 31;
  if (edit_stunde < 0) edit_stunde = 0;
  if (edit_stunde > 23) edit_stunde = 23;
  if (edit_minute < 0) edit_minute = 0;
  if (edit_minute > 59) edit_minute = 59;
  if (edit_jahr < 2000) edit_jahr = 2000;
  if (edit_jahr > 2099) edit_jahr = 2099;

  struct tm z = {};
  z.tm_year = edit_jahr - 1900;
  z.tm_mon  = edit_monat - 1;
  z.tm_mday = edit_tag;
  z.tm_hour = edit_stunde;
  z.tm_min  = edit_minute;
  z.tm_sec  = 0;
  z.tm_isdst = -1;

  time_t t = mktime(&z);
  if (t < 0) return false;

  struct timeval tv;
  tv.tv_sec = t;
  tv.tv_usec = 0;
  return settimeofday(&tv, nullptr) == 0;
}

static int tage_im_monat(int jahr, int monat) {
  static const int t[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
  if (monat < 1 || monat > 12) return 31;
  int d = t[monat - 1];
  if (monat == 2) {
    bool schalt = (jahr % 4 == 0 && (jahr % 100 != 0 || jahr % 400 == 0));
    if (schalt) d = 29;
  }
  return d;
}

void einstellungen_layout_aufbauen() {
  // Sichtbare Reihenfolge, zeilenweise von links nach rechts.
  // Die IDs bleiben unveraendert, damit alle Unterseiten weiter passen.
  static const EinstKachel eintraege[] = {
    {0, 0, 0, 0, FARBE_EINST_SD,         "SD-Karte", EINST_SD},
    {0, 0, 0, 0, FARBE_EINST_OTA,        "OTA",      EINST_OTA},
    {0, 0, 0, 0, FARBE_EINST_OTA,        "Themes",   EINST_THEMES},
    {0, 0, 0, 0, FARBE_EINST_UHRZEIT,     "Uhrzeit",  EINST_UHRZEIT},
    {0, 0, 0, 0, FARBE_EINST_DISPLAY,    "Display",  EINST_DISPLAY},
    {0, 0, 0, 0, FARBE_EINST_TEMP,       "Temp.",    EINST_TEMP},
    {0, 0, 0, 0, FARBE_EINST_BOOT,       "Boot",     EINST_BOOT},
    {0, 0, 0, 0, FARBE_EINST_LED,        "LED",      EINST_LED},
    {0, 0, 0, 0, FARBE_EINST_HIGHSCORES, "Highscore", EINST_HIGHSCORES},
    {0, 0, 0, 0, FARBE_EINST_TOUCH,      "Touch",    EINST_TOUCH},
    {0, 0, 0, 0, FARBE_EINST_STANDBY,    "Standby",  EINST_STANDBY},
    {0, 0, 0, 0, FARBE_EINST_FEEDBACK,   "Feedback", EINST_FEEDBACK}
  };
  const int anzahl = sizeof(eintraege) / sizeof(eintraege[0]);
  int tile_w = 68, tile_h = 78, gap_x = 8, gap_y = 8;
  int start_x = (SCREEN_W - (tile_w * 4 + gap_x * 3)) / 2;
  int start_y = HEADER_HOEHE + 22;
  for (int i = 0; i < EINST_KACHEL_ANZ; i++) {
    int item = einstellungen_seite * EINST_KACHEL_ANZ + i;
    if (item < 0 || item >= anzahl) {
      einst_kacheln[i] = {0, 0, 0, 0, FARBE_EINST_STANDBY, "", EINST_KEINS};
      continue;
    }
    int col = i % 4, row = i / 4;
    einst_kacheln[i] = eintraege[item];
    einst_kacheln[i].x = start_x + col * (tile_w + gap_x);
    einst_kacheln[i].y = start_y + row * (tile_h + gap_y);
    einst_kacheln[i].breite = tile_w;
    einst_kacheln[i].hoehe = tile_h;
  }
  einst_seite_w = 72;
  einst_seite_h = 18;
  einst_seite_x = (SCREEN_W - einst_seite_w) / 2;
  einst_seite_y = HEADER_HOEHE + 2;
  einst_reboot_w = 160;
  einst_reboot_h = 22;
  einst_reboot_x = (SCREEN_W - einst_reboot_w) / 2;
  einst_reboot_y = SCREEN_H - einst_reboot_h - 3;
}

void einstellungen_zeichnen() {
  einstellungen_layout_aufbauen();
  tft.fillRoundRect(einst_seite_x, einst_seite_y, einst_seite_w, einst_seite_h, 4,
                    tft.color565(55, 60, 70));
  tft.drawRoundRect(einst_seite_x, einst_seite_y, einst_seite_w, einst_seite_h, 4, FARBE_RAHMEN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(55, 60, 70));
  char page_text[10];
  snprintf(page_text, sizeof(page_text), "< %d/2 >", einstellungen_seite + 1);
  tft.drawString(page_text, einst_seite_x + einst_seite_w / 2, einst_seite_y + einst_seite_h / 2, 1);
  for (int i = 0; i < EINST_KACHEL_ANZ; i++) {
    EinstKachel &k = einst_kacheln[i];
    if (k.einst_id == EINST_KEINS) continue;
    menu_kachel_zeichnen(k.x, k.y, k.breite, k.hoehe, k.farbe, blink_kachel_index == i);
    int cx = k.x + k.breite / 2;
    int cy = k.y + k.hoehe / 2 - 16;
    const char* iname = nullptr;
    switch (k.einst_id) {
      case EINST_STANDBY: iname = "standby"; break;
      case EINST_UHRZEIT: iname = "uhrzeit"; break;
      case EINST_TOUCH: iname = "touch"; break;
      case EINST_HIGHSCORES: iname = "highscore"; break;
      case EINST_DISPLAY: iname = "display"; break;
      case EINST_TEMP: iname = "temp"; break;
      case EINST_BOOT: iname = "boot"; break;
      case EINST_LED: iname = "led"; break;
      case EINST_FEEDBACK: iname = "feedback"; break;
      case EINST_SD: iname = "sd"; break;
      case EINST_OTA: iname = "ota"; break;
      case EINST_THEMES: iname = "themes"; break;
      default: break;
    }
    if (!iname || !icon_bmp_zeichnen(iname, cx, cy)) {
      // kein Fallback-Symbol – nur Text
    }
    menu_kachel_name_zeichnen(k.name, k.x, k.y, k.breite, k.hoehe);
  }

  tft.fillRoundRect(einst_reboot_x, einst_reboot_y, einst_reboot_w, einst_reboot_h, 6, FARBE_EINST_GEFAHR);
  tft.drawRoundRect(einst_reboot_x, einst_reboot_y, einst_reboot_w, einst_reboot_h, 6, FARBE_RAHMEN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_EINST_GEFAHR);
  tft.drawString("Neustart", einst_reboot_x + einst_reboot_w / 2, einst_reboot_y + einst_reboot_h / 2, 1);
}

void einstellungen_touch_behandeln() {
  if (touch_x >= einst_seite_x && touch_x <= einst_seite_x + einst_seite_w &&
      touch_y >= einst_seite_y && touch_y <= einst_seite_y + einst_seite_h) {
    einstellungen_seite = 1 - einstellungen_seite;
    blink_kachel_index = -1;
    bildschirm_komplett_neu_zeichnen();
    return;
  }
  if (touch_x >= einst_reboot_x && touch_x <= einst_reboot_x + einst_reboot_w &&
      touch_y >= einst_reboot_y && touch_y <= einst_reboot_y + einst_reboot_h) {
    tft.fillScreen(FARBE_HINTERGRUND);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
    tft.drawString("Neustart ...", SCREEN_W / 2, SCREEN_H / 2, 2);
    delay(400);
    ESP.restart();
    return;
  }

  for (int i = 0; i < EINST_KACHEL_ANZ; i++) {
    EinstKachel &k = einst_kacheln[i];
    if (k.einst_id == EINST_KEINS) continue;
    if (touch_x >= k.x && touch_x <= k.x + k.breite &&
        touch_y >= k.y && touch_y <= k.y + k.hoehe) {
      blink_kachel_index = i;
      blink_start_zeit = millis();
      kachel_rahmen_zeichnen(k.x, k.y, k.breite, k.hoehe, FARBE_RAHMEN_AKTIV);

      // SD-Karte: bestehende SD-Seite (view 5), Home zurück zu Einstellungen
      if (k.einst_id == EINST_SD) {
        sd_parent_view = 7;
        einst_aktiv = EINST_KEINS;
        view_index = 5;
        bildschirm_komplett_neu_zeichnen();
        return;
      }

      einst_aktiv = k.einst_id;
      uhr_edit_geladen = false;
      uhr_status[0] = '\0';
      kalib_schritt = 0;
      kalib_status[0] = '\0';
      hs_bestaetigen = false;
      hs_status[0] = '\0';
      bildschirm_komplett_neu_zeichnen();
      return;
    }
  }
}

void einst_standby_zeichnen() {
  einst_btn_clear();
  ui_inhalt_hintergrund_zeichnen();

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Standby-Timeout", SCREEN_W / 2, HEADER_HOEHE + 10, 2);

  char aktuell[28];
  if (standby_minuten <= 0) snprintf(aktuell, sizeof(aktuell), "Aktuell: Aus");
  else snprintf(aktuell, sizeof(aktuell), "Aktuell: %d min", standby_minuten);
  tft.drawString(aktuell, SCREEN_W / 2, HEADER_HOEHE + 36, 1);

  int btn_w = 56, btn_h = 36, gap = 8;
  int total_w = STANDBY_OPTIONEN_ANZ * btn_w + (STANDBY_OPTIONEN_ANZ - 1) * gap;
  int start_x = (SCREEN_W - total_w) / 2;
  int y = HEADER_HOEHE + 70;

  for (int i = 0; i < STANDBY_OPTIONEN_ANZ; i++) {
    int x = start_x + i * (btn_w + gap);
    bool aktiv = (STANDBY_OPTIONEN[i] == standby_minuten) ||
                 (STANDBY_OPTIONEN[i] == 0 && standby_minuten <= 0);
    uint16_t bg = aktiv ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 6, bg);
    tft.drawRoundRect(x, y, btn_w, btn_h, 6, FARBE_RAHMEN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bg);
    char label[8];
    if (STANDBY_OPTIONEN[i] == 0) snprintf(label, sizeof(label), "Aus");
    else snprintf(label, sizeof(label), "%d", STANDBY_OPTIONEN[i]);
    tft.drawString(label, x + btn_w / 2, y + btn_h / 2, 2);
    einst_btn_add(x, y, btn_w, btn_h, STANDBY_OPTIONEN[i]);
  }

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(tft.color565(160, 170, 180), FARBE_HINTERGRUND);
  tft.drawString("Minuten ohne Touch bis Standby", SCREEN_W / 2, y + btn_h + 16, 1);
}

void einst_standby_touch_behandeln() {
  int id = einst_btn_hit();
  if (id >= 0) {
    standby_minuten = id;
    config_speichern();
    bildschirm_komplett_neu_zeichnen();
  }
}

void einst_uhrzeit_zeichnen() {
  if (!uhr_edit_geladen) einst_zeit_aus_system_laden();
  einst_btn_clear();
  ui_inhalt_hintergrund_zeichnen();

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Uhrzeit / Datum", SCREEN_W / 2, HEADER_HOEHE + 6, 2);

  const char* labels[] = { "Jahr", "Monat", "Tag", "Stunde", "Minute" };
  int* werte[] = { &edit_jahr, &edit_monat, &edit_tag, &edit_stunde, &edit_minute };
  int y0 = HEADER_HOEHE + 28;
  int zeilen_h = 26;

  for (int i = 0; i < 5; i++) {
    int y = y0 + i * zeilen_h;
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
    tft.drawString(labels[i], 8, y + 10, 1);

    int bx = 90;
    tft.fillRoundRect(bx, y, 28, 22, 4, FARBE_EINST_BTN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("-", bx + 14, y + 11, 2);
    einst_btn_add(bx, y, 28, 22, 100 + i);

    char buf[8];
    if (i == 0) snprintf(buf, sizeof(buf), "%04d", *werte[i]);
    else snprintf(buf, sizeof(buf), "%02d", *werte[i]);
    tft.fillRect(122, y, 50, 22, tft.color565(30, 40, 55));
    tft.setTextColor(FARBE_TEXT, tft.color565(30, 40, 55));
    tft.drawString(buf, 147, y + 11, 2);

    bx = 176;
    tft.fillRoundRect(bx, y, 28, 22, 4, FARBE_EINST_BTN);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("+", bx + 14, y + 11, 2);
    einst_btn_add(bx, y, 28, 22, 200 + i);
  }

  int by = SCREEN_H - 34;
  tft.fillRoundRect(8, by, 100, 28, 5, FARBE_EINST_OK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_EINST_OK);
  tft.drawString("Uebernehmen", 58, by + 14, 1);
  einst_btn_add(8, by, 100, 28, 1);

  tft.fillRoundRect(116, by, 90, 28, 5, FARBE_EINST_BTN);
  tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
  tft.drawString("NTP", 161, by + 14, 1);
  einst_btn_add(116, by, 90, 28, 2);

  if (uhr_status[0]) {
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 200, 120), FARBE_HINTERGRUND);
    tft.drawString(uhr_status, 214, by + 14, 1);
  }
}

void einst_uhrzeit_touch_behandeln() {
  int id = einst_btn_hit();
  if (id < 0) return;

  if (id >= 100 && id < 105) {
    int i = id - 100;
    if (i == 0) { edit_jahr--; if (edit_jahr < 2000) edit_jahr = 2000; }
    else if (i == 1) { edit_monat--; if (edit_monat < 1) edit_monat = 12; }
    else if (i == 2) {
      edit_tag--;
      if (edit_tag < 1) edit_tag = tage_im_monat(edit_jahr, edit_monat);
    }
    else if (i == 3) { edit_stunde--; if (edit_stunde < 0) edit_stunde = 23; }
    else if (i == 4) { edit_minute--; if (edit_minute < 0) edit_minute = 59; }
    int maxd = tage_im_monat(edit_jahr, edit_monat);
    if (edit_tag > maxd) edit_tag = maxd;
    bildschirm_komplett_neu_zeichnen();
    return;
  }
  if (id >= 200 && id < 205) {
    int i = id - 200;
    if (i == 0) { edit_jahr++; if (edit_jahr > 2099) edit_jahr = 2099; }
    else if (i == 1) { edit_monat++; if (edit_monat > 12) edit_monat = 1; }
    else if (i == 2) {
      int maxd = tage_im_monat(edit_jahr, edit_monat);
      edit_tag++;
      if (edit_tag > maxd) edit_tag = 1;
    }
    else if (i == 3) { edit_stunde++; if (edit_stunde > 23) edit_stunde = 0; }
    else if (i == 4) { edit_minute++; if (edit_minute > 59) edit_minute = 0; }
    int maxd = tage_im_monat(edit_jahr, edit_monat);
    if (edit_tag > maxd) edit_tag = maxd;
    bildschirm_komplett_neu_zeichnen();
    return;
  }
  if (id == 1) {
    if (einst_zeit_uebernehmen()) snprintf(uhr_status, sizeof(uhr_status), "OK");
    else snprintf(uhr_status, sizeof(uhr_status), "Fehler");
    bildschirm_komplett_neu_zeichnen();
    return;
  }
  if (id == 2) {
    wlan_und_zeit_einrichten();
    einst_zeit_aus_system_laden();
    snprintf(uhr_status, sizeof(uhr_status), "NTP");
    bildschirm_komplett_neu_zeichnen();
    return;
  }
}

static const char* kalib_ecken_name[] = {
  "oben links", "oben rechts", "unten rechts", "unten links"
};

void einst_touch_zeichnen() {
  einst_btn_clear();
  ui_inhalt_hintergrund_zeichnen();

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Touch-Kalibrierung", SCREEN_W / 2, HEADER_HOEHE + 6, 2);

  if (kalib_schritt == 0) {
    tft.setTextDatum(TL_DATUM);
    int y = HEADER_HOEHE + 32;
    tft.drawString("Controller: XPT2046  CS=GPIO27", 12, y, 1);
    y += 16;
    char buf[56];
    snprintf(buf, sizeof(buf), "Roh X: %d ... %d", TOUCH_ROH_X_MIN, TOUCH_ROH_X_MAX);
    tft.drawString(buf, 12, y, 1);
    y += 16;
    snprintf(buf, sizeof(buf), "Roh Y: %d ... %d", TOUCH_ROH_Y_MIN, TOUCH_ROH_Y_MAX);
    tft.drawString(buf, 12, y, 1);
    y += 22;
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Tippe nacheinander in die 4 Ecken.", 12, y, 1);

    int bx = (SCREEN_W - 160) / 2;
    int by = SCREEN_H - 40;
    tft.fillRoundRect(bx, by, 160, 30, 6, FARBE_EINST_BTN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("Kalibrierung starten", bx + 80, by + 15, 1);
    einst_btn_add(bx, by, 160, 30, 1);
  } else if (kalib_schritt >= 1 && kalib_schritt <= 4) {
    int margin = 18;
    int cx[4] = { margin, SCREEN_W - margin, SCREEN_W - margin, margin };
    int cy[4] = { HEADER_HOEHE + margin, HEADER_HOEHE + margin,
                  SCREEN_H - margin, SCREEN_H - margin };
    int i = kalib_schritt - 1;

    tft.fillCircle(cx[i], cy[i], 12, FARBE_RAHMEN_AKTIV);
    tft.drawCircle(cx[i], cy[i], 16, FARBE_TEXT);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
    char msg[48];
    snprintf(msg, sizeof(msg), "Bitte %s antippen", kalib_ecken_name[i]);
    tft.drawString(msg, SCREEN_W / 2, SCREEN_H / 2 - 10, 2);
    tft.setTextColor(tft.color565(160, 170, 180), FARBE_HINTERGRUND);
    tft.drawString("(Kreuz moeglichst genau)", SCREEN_W / 2, SCREEN_H / 2 + 14, 1);

    if (kalib_status[0]) {
      tft.drawString(kalib_status, SCREEN_W / 2, SCREEN_H / 2 + 36, 1);
    }

    // Abbrechen mittig – nicht in der Ecke (überlappt sonst die Kalibrier-Ecke)
    {
      int ab_w = 100, ab_h = 26;
      int ab_x = (SCREEN_W - ab_w) / 2;
      int ab_y = SCREEN_H - 34;
      tft.fillRoundRect(ab_x, ab_y, ab_w, ab_h, 5, FARBE_EINST_GEFAHR);
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(FARBE_TEXT, FARBE_EINST_GEFAHR);
      tft.drawString("Abbrechen", ab_x + ab_w / 2, ab_y + ab_h / 2, 1);
      einst_btn_add(ab_x, ab_y, ab_w, ab_h, 9);
    }
  } else if (kalib_schritt == 5) {
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
    tft.drawString("Kalibrierung fertig", SCREEN_W / 2, HEADER_HOEHE + 40, 2);

    char buf[56];
    snprintf(buf, sizeof(buf), "X: %d ... %d", TOUCH_ROH_X_MIN, TOUCH_ROH_X_MAX);
    tft.drawString(buf, SCREEN_W / 2, HEADER_HOEHE + 70, 1);
    snprintf(buf, sizeof(buf), "Y: %d ... %d", TOUCH_ROH_Y_MIN, TOUCH_ROH_Y_MAX);
    tft.drawString(buf, SCREEN_W / 2, HEADER_HOEHE + 90, 1);

    int bx = (SCREEN_W - 120) / 2;
    int by = SCREEN_H - 40;
    tft.fillRoundRect(bx, by, 120, 30, 6, FARBE_EINST_OK);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_OK);
    tft.drawString("OK", bx + 60, by + 15, 1);
    einst_btn_add(bx, by, 120, 30, 2);
  }
}

void einst_touch_touch_behandeln() {
  int id = einst_btn_hit();

  if (kalib_schritt == 0) {
    if (id == 1) {
      kalib_schritt = 1;
      kalib_status[0] = '\0';
      bildschirm_komplett_neu_zeichnen();
    }
    return;
  }

  if (kalib_schritt >= 1 && kalib_schritt <= 4) {
    if (id == 9) {
      kalib_schritt = 0;
      bildschirm_komplett_neu_zeichnen();
      return;
    }
    int i = kalib_schritt - 1;
    kalib_rx[i] = touch_roh_x;
    kalib_ry[i] = touch_roh_y;
    snprintf(kalib_status, sizeof(kalib_status), "Roh %d / %d", touch_roh_x, touch_roh_y);

    if (kalib_schritt < 4) {
      kalib_schritt++;
      delay(250);
      bildschirm_komplett_neu_zeichnen();
    } else {
      int xmin = kalib_rx[0], xmax = kalib_rx[0];
      int ymin = kalib_ry[0], ymax = kalib_ry[0];
      for (int k = 1; k < 4; k++) {
        if (kalib_rx[k] < xmin) xmin = kalib_rx[k];
        if (kalib_rx[k] > xmax) xmax = kalib_rx[k];
        if (kalib_ry[k] < ymin) ymin = kalib_ry[k];
        if (kalib_ry[k] > ymax) ymax = kalib_ry[k];
      }
      if (xmax - xmin < 100) { xmin = 200; xmax = 3900; }
      if (ymax - ymin < 100) { ymin = 200; ymax = 3900; }
      TOUCH_ROH_X_MIN = xmin;
      TOUCH_ROH_X_MAX = xmax;
      TOUCH_ROH_Y_MIN = ymin;
      TOUCH_ROH_Y_MAX = ymax;
      config_speichern();
      kalib_schritt = 5;
      delay(200);
      bildschirm_komplett_neu_zeichnen();
    }
    return;
  }

  if (kalib_schritt == 5 && id == 2) {
    kalib_schritt = 0;
    bildschirm_komplett_neu_zeichnen();
  }
}

static int einst_hs_loeschen() {
  if (!sd_stand.mount_ok) {
    sd_test_ausfuehren();
  }
  if (!sd_stand.mount_ok) return -1;

  sd_bus_sichern();
  int geloescht = 0;
  for (int i = 0; i < HS_DATEIEN_ANZ; i++) {
    if (SD.exists(HS_DATEIEN[i])) {
      if (SD.remove(HS_DATEIEN[i])) geloescht++;
    }
  }
  sd_bus_freigeben();
  return geloescht;
}

void einst_highscores_zeichnen() {
  einst_btn_clear();
  ui_inhalt_hintergrund_zeichnen();

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Highscores", SCREEN_W / 2, HEADER_HOEHE + 8, 2);

  tft.setTextDatum(TL_DATUM);
  int y = HEADER_HOEHE + 36;
  tft.drawString("Bekannte Dateien auf der SD:", 12, y, 1);
  y += 16;
  tft.setTextColor(tft.color565(160, 175, 190), FARBE_HINTERGRUND);
  tft.drawString("/highscores/tetris_hs.txt", 12, y, 1); y += 14;
  tft.drawString("/highscores/snake.txt u. a.", 12, y, 1); y += 14;
  tft.drawString("pipe, memory, sudoku, ...", 12, y, 1);

  if (hs_status[0]) {
    y += 18;
    tft.setTextColor(tft.color565(180, 220, 140), FARBE_HINTERGRUND);
    tft.drawString(hs_status, 12, y, 1);
  }

  int btn_w = 200, btn_h = 34;
  int bx = (SCREEN_W - btn_w) / 2;
  int by = SCREEN_H - 48;

  if (!hs_bestaetigen) {
    tft.fillRoundRect(bx, by, btn_w, btn_h, 6, FARBE_EINST_GEFAHR);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_GEFAHR);
    tft.drawString("Alle Highscores loeschen", bx + btn_w / 2, by + btn_h / 2, 1);
    einst_btn_add(bx, by, btn_w, btn_h, 1);
  } else {
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(tft.color565(255, 180, 80), FARBE_HINTERGRUND);
    tft.drawString("Wirklich alle loeschen?", SCREEN_W / 2, by - 18, 1);

    int hw = 90;
    tft.fillRoundRect(SCREEN_W / 2 - hw - 8, by, hw, btn_h, 6, FARBE_EINST_GEFAHR);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_GEFAHR);
    tft.drawString("Ja", SCREEN_W / 2 - hw / 2 - 8, by + btn_h / 2, 1);
    einst_btn_add(SCREEN_W / 2 - hw - 8, by, hw, btn_h, 2);

    tft.fillRoundRect(SCREEN_W / 2 + 8, by, hw, btn_h, 6, FARBE_EINST_BTN);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("Nein", SCREEN_W / 2 + 8 + hw / 2, by + btn_h / 2, 1);
    einst_btn_add(SCREEN_W / 2 + 8, by, hw, btn_h, 3);
  }
}

void einst_highscores_touch_behandeln() {
  int id = einst_btn_hit();
  if (id == 1) {
    hs_bestaetigen = true;
    hs_status[0] = '\0';
    bildschirm_komplett_neu_zeichnen();
  } else if (id == 2) {
    int n = einst_hs_loeschen();
    hs_bestaetigen = false;
    if (n < 0) snprintf(hs_status, sizeof(hs_status), "SD nicht verfuegbar");
    else snprintf(hs_status, sizeof(hs_status), "%d Datei(en) geloescht", n);
    bildschirm_komplett_neu_zeichnen();
  } else if (id == 3) {
    hs_bestaetigen = false;
    bildschirm_komplett_neu_zeichnen();
  }
}

// ----------------------------------------------------------------------------
//  DISPLAY: Rotation 0° / 180°
// ----------------------------------------------------------------------------
void einst_display_zeichnen() {
  einst_btn_clear();
  ui_inhalt_hintergrund_zeichnen();

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Display-Drehung", SCREEN_W / 2, HEADER_HOEHE + 12, 2);

  char aktuell[36];
  if (bildschirm_rotation == 3)
    snprintf(aktuell, sizeof(aktuell), "Aktuell: 180 Grad");
  else
    snprintf(aktuell, sizeof(aktuell), "Aktuell: 0 Grad (normal)");
  tft.drawString(aktuell, SCREEN_W / 2, HEADER_HOEHE + 42, 1);

  int btn_w = 120, btn_h = 44, gap = 16;
  int total_w = btn_w * 2 + gap;
  int start_x = (SCREEN_W - total_w) / 2;
  int y = HEADER_HOEHE + 80;

  // 0 Grad
  bool aktiv0 = (bildschirm_rotation != 3);
  uint16_t bg0 = aktiv0 ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
  tft.fillRoundRect(start_x, y, btn_w, btn_h, 8, bg0);
  tft.drawRoundRect(start_x, y, btn_w, btn_h, 8, FARBE_RAHMEN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, bg0);
  tft.drawString("0 Grad", start_x + btn_w / 2, y + btn_h / 2, 2);
  einst_btn_add(start_x, y, btn_w, btn_h, 1);

  // 180 Grad
  bool aktiv180 = (bildschirm_rotation == 3);
  uint16_t bg180 = aktiv180 ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
  int x2 = start_x + btn_w + gap;
  tft.fillRoundRect(x2, y, btn_w, btn_h, 8, bg180);
  tft.drawRoundRect(x2, y, btn_w, btn_h, 8, FARBE_RAHMEN);
  tft.setTextColor(FARBE_TEXT, bg180);
  tft.drawString("180 Grad", x2 + btn_w / 2, y + btn_h / 2, 2);
  einst_btn_add(x2, y, btn_w, btn_h, 3);

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(tft.color565(160, 170, 180), FARBE_HINTERGRUND);
  tft.drawString("Bildschirm + Touch werden gedreht", SCREEN_W / 2, y + btn_h + 20, 1);
}

void einst_display_touch_behandeln() {
  int id = einst_btn_hit();
  if (id != 1 && id != 3) return;
  if (id == bildschirm_rotation) return;  // schon aktiv

  bildschirm_rotation = id;  // 1 oder 3
  tft.setRotation(bildschirm_rotation);
  touchscreen.setRotation(bildschirm_rotation);
  config_speichern();
  bildschirm_komplett_neu_zeichnen();
}

// ----------------------------------------------------------------------------
//  TEMPERATUR-KALIBRIERUNG (Offset pro Sensor, Schritt 0.1 C)
//  Anzeige = Messwert + Offset. Indices wie temperatur_kacheln[].
// ----------------------------------------------------------------------------
void einst_temp_zeichnen() {
  einst_btn_clear();
  ui_inhalt_hintergrund_zeichnen();

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Temp-Kalibrierung", SCREEN_W / 2, HEADER_HOEHE + 4, 2);
  tft.setTextColor(tft.color565(160, 170, 180), FARBE_HINTERGRUND);
  tft.drawString("Offset in C (Messwert + Offset)", SCREEN_W / 2, HEADER_HOEHE + 22, 1);

  // Nur echte Sensoren: 0 Wohnzimmer, 1 Schlafzimmer, 3 Balkon, 4 Server
  static const int sens[] = { 0, 1, 3, 4 };
  static const char* namen[] = { "Wohnzimmer", "Schlafzimmer", "Balkon", "Server" };
  const int n = 4;

  int zeilen_h = 34;
  int y0 = HEADER_HOEHE + 38;
  int btn_w = 28, btn_h = 26;

  for (int i = 0; i < n; i++) {
    int idx = sens[i];
    int y = y0 + i * zeilen_h;

    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
    tft.drawString(namen[i], 8, y + btn_h / 2, 1);

    // Minus
    int bx = 130;
    tft.fillRoundRect(bx, y, btn_w, btn_h, 4, FARBE_EINST_BTN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("-", bx + btn_w / 2, y + btn_h / 2, 2);
    einst_btn_add(bx, y, btn_w, btn_h, 100 + idx);

    // Wert (ueber Hilfsfunktion – Array liegt in esp32-tft-temp.ino)
    char buf[12];
    snprintf(buf, sizeof(buf), "%+.1f", temp_offset_lesen(idx));
    tft.fillRect(bx + btn_w + 4, y, 52, btn_h, tft.color565(30, 40, 55));
    tft.setTextColor(FARBE_TEXT, tft.color565(30, 40, 55));
    tft.drawString(buf, bx + btn_w + 4 + 26, y + btn_h / 2, 2);

    // Plus
    bx = bx + btn_w + 4 + 52 + 4;
    tft.fillRoundRect(bx, y, btn_w, btn_h, 4, FARBE_EINST_BTN);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("+", bx + btn_w / 2, y + btn_h / 2, 2);
    einst_btn_add(bx, y, btn_w, btn_h, 200 + idx);
  }

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(tft.color565(140, 150, 160), FARBE_HINTERGRUND);
  tft.drawString("Home = zurueck  |  Schritt 0.1 C", SCREEN_W / 2, SCREEN_H - 12, 1);
}

void einst_temp_touch_behandeln() {
  int id = einst_btn_hit();
  if (id < 0) return;

  int idx = -1;
  float delta = 0;
  if (id >= 100 && id < 106) { idx = id - 100; delta = -0.1f; }
  else if (id >= 200 && id < 206) { idx = id - 200; delta = 0.1f; }
  else return;

  temp_offset_aendern(idx, delta);
  temp_offset_speichern();
  bildschirm_komplett_neu_zeichnen();
}


// ----------------------------------------------------------------------------
//  BOOTSCREEN: An/Aus, Fest/Rotierend, Logo wählen
// ----------------------------------------------------------------------------
void einst_boot_zeichnen() {
  einst_btn_clear();
  ui_inhalt_hintergrund_zeichnen();

  // Liste aktualisieren (SD)
  boot_logos_scannen();

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Bootscreen", SCREEN_W / 2, HEADER_HOEHE + 4, 2);

  int y = HEADER_HOEHE + 26;
  int btn_h = 26;
  int btn_w = 70;

  // --- An / Aus ---
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
  tft.drawString("Anzeige", 10, y + 12, 1);

  int x = 80;
  uint16_t bgAn = boot_screen_aktiv ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
  tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAn);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, bgAn);
  tft.drawString("An", x + btn_w / 2, y + btn_h / 2, 1);
  einst_btn_add(x, y, btn_w, btn_h, 1);

  x += btn_w + 8;
  uint16_t bgAus = (!boot_screen_aktiv) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
  tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAus);
  tft.setTextColor(FARBE_TEXT, bgAus);
  tft.drawString("Aus", x + btn_w / 2, y + btn_h / 2, 1);
  einst_btn_add(x, y, btn_w, btn_h, 0);

  // --- Modus Fest / Rotierend ---
  y += 34;
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
  tft.drawString("Modus", 10, y + 12, 1);

  x = 80;
  int mw = 90;
  uint16_t bgF = (boot_mode == 0) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
  tft.fillRoundRect(x, y, mw, btn_h, 5, bgF);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, bgF);
  tft.drawString("Fest", x + mw / 2, y + btn_h / 2, 1);
  einst_btn_add(x, y, mw, btn_h, 10);

  x += mw + 8;
  uint16_t bgR = (boot_mode == 1) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
  tft.fillRoundRect(x, y, mw, btn_h, 5, bgR);
  tft.setTextColor(FARBE_TEXT, bgR);
  tft.drawString("Rotierend", x + mw / 2, y + btn_h / 2, 1);
  einst_btn_add(x, y, mw, btn_h, 11);

  // --- Logo wählen ---
  y += 34;
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
  tft.drawString("Logo", 10, y + 12, 1);

  // <  Name  >
  int aw = 28;
  x = 80;
  tft.fillRoundRect(x, y, aw, btn_h, 5, FARBE_EINST_BTN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
  tft.drawString("<", x + aw / 2, y + btn_h / 2, 2);
  einst_btn_add(x, y, aw, btn_h, 20);

  char name[36];
  if (boot_logos_anzahl <= 0) {
    snprintf(name, sizeof(name), "(keine BMPs)");
  } else {
    if (boot_idx < 0 || boot_idx >= boot_logos_anzahl) boot_idx = 0;
    snprintf(name, sizeof(name), "%d/%d %s", boot_idx + 1, boot_logos_anzahl, boot_logo_name(boot_idx));
  }
  int nw = 150;
  x = 80 + aw + 6;
  tft.fillRoundRect(x, y, nw, btn_h, 5, tft.color565(30, 40, 55));
  tft.setTextColor(FARBE_TEXT, tft.color565(30, 40, 55));
  tft.drawString(name, x + nw / 2, y + btn_h / 2, 1);

  x = 80 + aw + 6 + nw + 6;
  tft.fillRoundRect(x, y, aw, btn_h, 5, FARBE_EINST_BTN);
  tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
  tft.drawString(">", x + aw / 2, y + btn_h / 2, 2);
  einst_btn_add(x, y, aw, btn_h, 21);

  // Hinweis
  y += 36;
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(tft.color565(140, 150, 160), FARBE_HINTERGRUND);
  tft.drawString("Ordner: /texturen/boot/*.bmp auf der SD", SCREEN_W / 2, y, 1);
  y += 14;
  if (boot_mode == 1) {
    tft.drawString("Rotierend: jedes Boot ein anderes Logo", SCREEN_W / 2, y, 1);
  } else {
    tft.drawString("Fest: gewaehltes Logo bei jedem Start", SCREEN_W / 2, y, 1);
  }

  tft.setTextColor(tft.color565(130, 140, 150), FARBE_HINTERGRUND);
  tft.drawString("Home = zurueck", SCREEN_W / 2, SCREEN_H - 10, 1);
}

void einst_boot_touch_behandeln() {
  int id = einst_btn_hit();
  if (id < 0) return;
  bool geaendert = false;

  if (id == 1) {
    if (!boot_screen_aktiv) { boot_screen_aktiv = true; geaendert = true; }
  } else if (id == 0) {
    if (boot_screen_aktiv) { boot_screen_aktiv = false; geaendert = true; }
  } else if (id == 10) {
    if (boot_mode != 0) { boot_mode = 0; geaendert = true; }
  } else if (id == 11) {
    if (boot_mode != 1) { boot_mode = 1; geaendert = true; }
  } else if (id == 20) {
    boot_logos_scannen();
    if (boot_logos_anzahl > 0) {
      boot_idx = (boot_idx - 1 + boot_logos_anzahl) % boot_logos_anzahl;
      geaendert = true;
    }
  } else if (id == 21) {
    boot_logos_scannen();
    if (boot_logos_anzahl > 0) {
      boot_idx = (boot_idx + 1) % boot_logos_anzahl;
      geaendert = true;
    }
  }

  if (geaendert) {
    config_speichern();
    bildschirm_komplett_neu_zeichnen();
  }
}


// ============================================================================
//  EINSTELLUNGEN → OTA (Web-OTA An/Aus, Info)
//  ArduinoOTA bleibt Compile-Flag USE_ARDUINO_OTA (Flash) – nicht Laufzeit.
// ============================================================================
void einst_ota_zeichnen() {
  einst_btn_clear();
  ui_inhalt_hintergrund_zeichnen();

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("OTA / Update", SCREEN_W / 2, HEADER_HOEHE + 4, 2);

  int y = HEADER_HOEHE + 28;
  int btn_h = 24;
  int btn_w = 52;

  // Web-OTA An/Aus
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
  tft.drawString("Web-OTA", 10, y + btn_h / 2, 1);

  int x = 90;
  uint16_t bgAn = ota_web_aktiv ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
  tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAn);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, bgAn);
  tft.drawString("An", x + btn_w / 2, y + btn_h / 2, 1);
  einst_btn_add(x, y, btn_w, btn_h, 1);

  x += btn_w + 8;
  uint16_t bgAus = (!ota_web_aktiv) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
  tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAus);
  tft.setTextColor(FARBE_TEXT, bgAus);
  tft.drawString("Aus", x + btn_w / 2, y + btn_h / 2, 1);
  einst_btn_add(x, y, btn_w, btn_h, 2);

  y += 34;
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(tft.color565(160, 170, 185), FARBE_HINTERGRUND);
  tft.drawString("Browser:", 10, y, 1);
  y += 14;
  if (WiFi.status() == WL_CONNECTED) {
    String url = "http://" + WiFi.localIP().toString() + "/update";
    tft.setTextColor(tft.color565(126, 200, 255), FARBE_HINTERGRUND);
    tft.drawString(url, 10, y, 1);
  } else {
    tft.setTextColor(tft.color565(240, 128, 128), FARBE_HINTERGRUND);
    tft.drawString("kein WLAN", 10, y, 1);
  }

  y += 22;
  tft.setTextColor(tft.color565(160, 170, 185), FARBE_HINTERGRUND);
  tft.drawString("auch: esp32-tft.local/update", 10, y, 1);

  y += 22;
  tft.setTextColor(tft.color565(140, 150, 165), FARBE_HINTERGRUND);
  tft.drawString("Status:", 10, y, 1);
  y += 14;
  if (WiFi.status() != WL_CONNECTED) {
    tft.setTextColor(tft.color565(240, 128, 128), FARBE_HINTERGRUND);
    tft.drawString("WLAN fehlt – OTA nicht erreichbar", 10, y, 1);
  } else if (!ota_web_aktiv) {
    tft.setTextColor(tft.color565(240, 180, 100), FARBE_HINTERGRUND);
    tft.drawString("Web-OTA deaktiviert (Schalter An)", 10, y, 1);
  } else {
    tft.setTextColor(tft.color565(100, 220, 140), FARBE_HINTERGRUND);
    tft.drawString("Web-OTA aktiv – Upload moeglich", 10, y, 1);
  }

  y += 28;
  tft.setTextColor(tft.color565(120, 130, 145), FARBE_HINTERGRUND);
  tft.drawString("Arduino-IDE-OTA: nur mit Compile-", 10, y, 1);
  y += 12;
  tft.drawString("Flag USE_ARDUINO_OTA 1 (Flash!)", 10, y, 1);

  // Dienste neu starten (falls WLAN spaet kam)
  y = SCREEN_H - 36;
  int bw = 200;
  int bx = (SCREEN_W - bw) / 2;
  tft.fillRoundRect(bx, y, bw, 26, 6, FARBE_EINST_BTN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
  tft.drawString("Dienste neu starten", bx + bw / 2, y + 13, 1);
  einst_btn_add(bx, y, bw, 26, 3);
}

void einst_ota_touch_behandeln() {
  int id = einst_btn_hit();
  if (id < 0) return;
  if (id == 1) {
    if (!ota_web_aktiv) {
      ota_web_aktiv = true;
      config_speichern();
      bildschirm_komplett_neu_zeichnen();
    }
  } else if (id == 2) {
    if (ota_web_aktiv) {
      ota_web_aktiv = false;
      config_speichern();
      bildschirm_komplett_neu_zeichnen();
    }
  } else if (id == 3) {
    netzwerk_dienste_einrichten();
    tft.fillRect(20, SCREEN_H / 2 - 12, SCREEN_W - 40, 24, FARBE_HINTERGRUND);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
    tft.drawString(WiFi.status() == WL_CONNECTED ? "Webdienst aktiv" : "kein WLAN",
                   SCREEN_W / 2, SCREEN_H / 2, 1);
    delay(600);
    bildschirm_komplett_neu_zeichnen();
  }
}

// Theme-Schalter und Farbthemen-Auswahl.
void einst_themes_zeichnen() {
  static const char* const namen[5] = {
    "dark", "silber", "blau", "neon_gruen", "neon_violett_cyan"
  };
  ui_inhalt_hintergrund_zeichnen();
  einst_btn_clear();
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Oberflaeche", SCREEN_W / 2, HEADER_HOEHE + 7, 2);

  static const char* const labels[4] = {
    "Themes", "Statusleiste", "Kacheln", "Hintergrund"
  };
  bool werte[4] = {
    ui_themes_aktiv,
    ui_themes_aktiv && ui_statusleiste_theme_aktiv,
    ui_themes_aktiv && ui_kacheln_theme_aktiv,
    ui_themes_aktiv && ui_hintergrund_aktiv
  };
  for (int i = 0; i < 4; i++) {
    int y = HEADER_HOEHE + 16 + i * 32;
    uint16_t karte = tft.color565(25, 32, 44);
    tft.fillRoundRect(12, y, 296, 27, 5, karte);
    tft.drawRoundRect(12, y, 296, 27, 5, FARBE_RAHMEN);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(FARBE_TEXT, karte);
    tft.drawString(labels[i], 22, y + 14, 2);
    uint16_t schalter = werte[i] ? tft.color565(36, 142, 82) : tft.color565(72, 78, 88);
    tft.fillRoundRect(238, y + 3, 62, 21, 10, schalter);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, schalter);
    tft.drawString(werte[i] ? "AN" : "AUS", werte[i] ? 255 : 283, y + 14, 1);
    tft.fillCircle(werte[i] ? 289 : 249, y + 13, 8, tft.color565(238, 242, 248));
    einst_btn_add(12, y, 296, 27, 300 + i);
  }

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Farbthema", SCREEN_W / 2, 174, 1);
  int y = 184;
  tft.fillRoundRect(12, y, 44, 32, 5, FARBE_EINST_BTN);
  tft.fillRoundRect(264, y, 44, 32, 5, FARBE_EINST_BTN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
  tft.drawString("<", 34, y + 16, 2);
  tft.drawString(">", 286, y + 16, 2);
  uint16_t feld = tft.color565(25, 32, 44);
  tft.fillRoundRect(62, y, 196, 32, 5, feld);
  tft.drawRoundRect(62, y, 196, 32, 5, FARBE_RAHMEN_AKTIV);
  tft.setTextColor(FARBE_TEXT, feld);
  tft.drawString(namen[ui_theme], SCREEN_W / 2, y + 16, 2);
  einst_btn_add(12, y, 44, 32, 310);
  einst_btn_add(264, y, 44, 32, 311);
}

void einst_themes_touch_behandeln() {
  int id = einst_btn_hit();
  bool geaendert = false;
  if (id == 300) {
    ui_themes_aktiv = !ui_themes_aktiv;
    if (ui_themes_aktiv) {
      ui_statusleiste_theme_aktiv = true;
      ui_kacheln_theme_aktiv = true;
      ui_hintergrund_aktiv = true;
    }
    geaendert = true;
  } else if (id == 301 && ui_themes_aktiv) {
    ui_statusleiste_theme_aktiv = !ui_statusleiste_theme_aktiv;
    geaendert = true;
  } else if (id == 302 && ui_themes_aktiv) {
    ui_kacheln_theme_aktiv = !ui_kacheln_theme_aktiv;
    geaendert = true;
  } else if (id == 303 && ui_themes_aktiv) {
    ui_hintergrund_aktiv = !ui_hintergrund_aktiv;
    geaendert = true;
  } else if (id == 310 || id == 311) {
    ui_theme = (ui_theme + (id == 311 ? 1 : 4)) % 5;
    geaendert = true;
  }
  if (!geaendert) return;
  config_speichern();
  // Neu zeichnen wendet die aktivierten Oberflaechenebenen sofort an.
  bildschirm_komplett_neu_zeichnen();
}
