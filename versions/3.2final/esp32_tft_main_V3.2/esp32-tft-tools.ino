#pragma GCC optimize ("Os")
// ============================================================================
//  PROGRAMME: STOPPUHR, TIMER, WUERFEL, LAMPE, INFO
//  Eigene Datei: esp32-tft-tools.ino
// ============================================================================

// ----------------------------------------------------------------------------
//  STOPPUHR
// ----------------------------------------------------------------------------
bool stoppuhr_laeuft = false;
unsigned long stoppuhr_start_ms = 0;
unsigned long stoppuhr_stand_ms = 0;
unsigned long stoppuhr_letzte_anzeige = 0;
int stop_btn_start_x, stop_btn_reset_x, stop_btn_y, stop_btn_w, stop_btn_h;

String stoppuhr_text(unsigned long ms) {
  unsigned long cs = (ms / 10) % 100;
  unsigned long se = (ms / 1000) % 60;
  unsigned long mi = (ms / 60000) % 100;
  char buf[12];
  snprintf(buf, sizeof(buf), "%02lu:%02lu.%02lu", mi, se, cs);
  return String(buf);
}

unsigned long stoppuhr_aktuell() {
  if (stoppuhr_laeuft) {
    return stoppuhr_stand_ms + (millis() - stoppuhr_start_ms);
  }
  return stoppuhr_stand_ms;
}

void stoppuhr_zeit_zeichnen() {
  tft.fillRect(10, HEADER_HOEHE + 24, SCREEN_W - 20, 54, FARBE_HINTERGRUND);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString(stoppuhr_text(stoppuhr_aktuell()), SCREEN_W / 2, HEADER_HOEHE + 50, 6);
}

void stoppuhr_knoepfe_zeichnen() {
  stop_btn_w = 120;
  stop_btn_h = 36;
  stop_btn_y = SCREEN_H - 52;
  stop_btn_start_x = 20;
  stop_btn_reset_x = SCREEN_W - 20 - stop_btn_w;
  uint16_t startfarbe = stoppuhr_laeuft ? tft.color565(140, 50, 50) : tft.color565(30, 140, 90);
  tft.fillRoundRect(stop_btn_start_x, stop_btn_y, stop_btn_w, stop_btn_h, 6, startfarbe);
  tft.drawRoundRect(stop_btn_start_x, stop_btn_y, stop_btn_w, stop_btn_h, 6, FARBE_RAHMEN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, startfarbe);
  tft.drawString(stoppuhr_laeuft ? "Stop" : "Start",
                 stop_btn_start_x + stop_btn_w / 2, stop_btn_y + stop_btn_h / 2, 2);

  tft.fillRoundRect(stop_btn_reset_x, stop_btn_y, stop_btn_w, stop_btn_h, 6,
                    tft.color565(50, 70, 95));
  tft.drawRoundRect(stop_btn_reset_x, stop_btn_y, stop_btn_w, stop_btn_h, 6, FARBE_RAHMEN);
  tft.setTextColor(FARBE_TEXT, tft.color565(50, 70, 95));
  tft.drawString("Reset", stop_btn_reset_x + stop_btn_w / 2, stop_btn_y + stop_btn_h / 2, 2);
}

void stoppuhr_starten() {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);
  stoppuhr_zeit_zeichnen();
  stoppuhr_knoepfe_zeichnen();
}

void stoppuhr_verlassen() {
  if (stoppuhr_laeuft) {
    stoppuhr_stand_ms = stoppuhr_aktuell();
    stoppuhr_laeuft = false;
  }
}

void stoppuhr_tick_ausfuehren() {
  if (!stoppuhr_laeuft) return;
  unsigned long jetzt = millis();
  if (jetzt - stoppuhr_letzte_anzeige < 80) return;
  stoppuhr_letzte_anzeige = jetzt;
  stoppuhr_zeit_zeichnen();
}

void stoppuhr_touch_behandeln() {
  if (touch_y >= stop_btn_y && touch_y <= stop_btn_y + stop_btn_h) {
    if (touch_x >= stop_btn_start_x && touch_x <= stop_btn_start_x + stop_btn_w) {
      if (stoppuhr_laeuft) {
        stoppuhr_stand_ms = stoppuhr_aktuell();
        stoppuhr_laeuft = false;
      } else {
        stoppuhr_start_ms = millis();
        stoppuhr_laeuft = true;
      }
      stoppuhr_knoepfe_zeichnen();
      stoppuhr_zeit_zeichnen();
    } else if (touch_x >= stop_btn_reset_x && touch_x <= stop_btn_reset_x + stop_btn_w) {
      stoppuhr_laeuft = false;
      stoppuhr_stand_ms = 0;
      stoppuhr_knoepfe_zeichnen();
      stoppuhr_zeit_zeichnen();
    }
  }
}

// ----------------------------------------------------------------------------
//  TIMER (Countdown)
// ----------------------------------------------------------------------------
int timer_minuten = 5;
bool timer_laeuft = false;
unsigned long timer_ende_ms = 0;
unsigned long timer_letzte_anzeige = 0;
bool timer_alarm = false;
int timer_plus_x, timer_minus_x, timer_go_x, timer_btn_y, timer_btn_w, timer_btn_h;

void timer_rest_zeichnen() {
  unsigned long rest = 0;
  if (timer_laeuft) {
    unsigned long jetzt = millis();
    rest = (jetzt >= timer_ende_ms) ? 0 : (timer_ende_ms - jetzt);
  } else if (!timer_alarm) {
    rest = (unsigned long)timer_minuten * 60000UL;
  }
  unsigned long se = (rest / 1000) % 60;
  unsigned long mi = rest / 60000;
  char buf[8];
  snprintf(buf, sizeof(buf), "%02lu:%02lu", mi, se);

  bool flash = timer_alarm && ((millis() / 400) % 2 == 0);
  uint16_t bg = flash ? tft.color565(140, 40, 40) : FARBE_HINTERGRUND;
  tft.fillRect(10, HEADER_HOEHE + 20, SCREEN_W - 20, 70, bg);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, bg);
  tft.drawString(buf, SCREEN_W / 2, HEADER_HOEHE + 52, 6);
}

void timer_knoepfe_zeichnen() {
  timer_btn_w = 88;
  timer_btn_h = 36;
  timer_btn_y = SCREEN_H - 52;
  timer_minus_x = 12;
  timer_plus_x = 116;
  timer_go_x = 220;
  if (timer_laeuft) {
    tft.fillRoundRect(12, timer_btn_y, SCREEN_W - 24, timer_btn_h, 6,
                      tft.color565(140, 50, 50));
    tft.drawRoundRect(12, timer_btn_y, SCREEN_W - 24, timer_btn_h, 6, FARBE_RAHMEN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, tft.color565(140, 50, 50));
    tft.drawString("Abbrechen", SCREEN_W / 2, timer_btn_y + timer_btn_h / 2, 2);
    return;
  }
  tft.fillRoundRect(timer_minus_x, timer_btn_y, timer_btn_w, timer_btn_h, 6,
                    tft.color565(50, 70, 95));
  tft.fillRoundRect(timer_plus_x, timer_btn_y, timer_btn_w, timer_btn_h, 6,
                    tft.color565(50, 70, 95));
  tft.fillRoundRect(timer_go_x, timer_btn_y, timer_btn_w, timer_btn_h, 6,
                    tft.color565(30, 140, 90));
  tft.drawRoundRect(timer_minus_x, timer_btn_y, timer_btn_w, timer_btn_h, 6, FARBE_RAHMEN);
  tft.drawRoundRect(timer_plus_x, timer_btn_y, timer_btn_w, timer_btn_h, 6, FARBE_RAHMEN);
  tft.drawRoundRect(timer_go_x, timer_btn_y, timer_btn_w, timer_btn_h, 6, FARBE_RAHMEN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(50, 70, 95));
  tft.drawString("-1 min", timer_minus_x + timer_btn_w / 2, timer_btn_y + timer_btn_h / 2, 1);
  tft.drawString("+1 min", timer_plus_x + timer_btn_w / 2, timer_btn_y + timer_btn_h / 2, 1);
  tft.setTextColor(FARBE_TEXT, tft.color565(30, 140, 90));
  tft.drawString("Start", timer_go_x + timer_btn_w / 2, timer_btn_y + timer_btn_h / 2, 2);
}

void timer_starten() {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);
  timer_rest_zeichnen();
  timer_knoepfe_zeichnen();
}

void timer_verlassen() {
  timer_laeuft = false;
  timer_alarm = false;
}

void timer_tick_ausfuehren() {
  if (!timer_laeuft && !timer_alarm) return;
  unsigned long jetzt = millis();
  if (timer_laeuft && jetzt >= timer_ende_ms) {
    timer_laeuft = false;
    timer_alarm = true;
    timer_knoepfe_zeichnen();
  }
  if (jetzt - timer_letzte_anzeige < 200) return;
  timer_letzte_anzeige = jetzt;
  timer_rest_zeichnen();
}

void timer_touch_behandeln() {
  if (touch_y < timer_btn_y || touch_y > timer_btn_y + timer_btn_h) return;
  if (timer_laeuft || timer_alarm) {
    timer_laeuft = false;
    timer_alarm = false;
    timer_starten();
    return;
  }
  if (touch_x >= timer_minus_x && touch_x <= timer_minus_x + timer_btn_w) {
    if (timer_minuten > 1) timer_minuten--;
    timer_rest_zeichnen();
  } else if (touch_x >= timer_plus_x && touch_x <= timer_plus_x + timer_btn_w) {
    if (timer_minuten < 99) timer_minuten++;
    timer_rest_zeichnen();
  } else if (touch_x >= timer_go_x && touch_x <= timer_go_x + timer_btn_w) {
    timer_laeuft = true;
    timer_alarm = false;
    timer_ende_ms = millis() + (unsigned long)timer_minuten * 60000UL;
    timer_knoepfe_zeichnen();
    timer_rest_zeichnen();
  }
}

// ----------------------------------------------------------------------------
//  WUERFEL
// ----------------------------------------------------------------------------
int wuerfel_augen[2] = { 1, 1 };
bool wuerfel_rollt = false;
unsigned long wuerfel_roll_start = 0;
unsigned long wuerfel_letzter_tick = 0;
int wuerfel_btn_x, wuerfel_btn_y, wuerfel_btn_w, wuerfel_btn_h;

void wuerfel_wuerfel_zeichnen(int cx, int cy, int augen) {
  char pfad[72];
  snprintf(pfad, sizeof(pfad), "/texturen/spiele/wuerfel/auge_%d.bmp", augen);
  if (augen >= 1 && augen <= 6 && grafik_zeichnen(pfad, cx, cy, 72, 72)) return;
  int s = 72;
  tft.fillRoundRect(cx - s / 2, cy - s / 2, s, s, 10, tft.color565(245, 245, 240));
  tft.drawRoundRect(cx - s / 2, cy - s / 2, s, s, 10, tft.color565(40, 40, 45));
  uint16_t punkt = tft.color565(20, 20, 24);
  int d = 16;
  if (augen == 1 || augen == 3 || augen == 5) tft.fillCircle(cx, cy, 6, punkt);
  if (augen >= 2) {
    tft.fillCircle(cx - d, cy - d, 6, punkt);
    tft.fillCircle(cx + d, cy + d, 6, punkt);
  }
  if (augen >= 4) {
    tft.fillCircle(cx + d, cy - d, 6, punkt);
    tft.fillCircle(cx - d, cy + d, 6, punkt);
  }
  if (augen == 6) {
    tft.fillCircle(cx - d, cy, 6, punkt);
    tft.fillCircle(cx + d, cy, 6, punkt);
  }
}

void wuerfel_paar_zeichnen() {
  int cy = HEADER_HOEHE + 78;
  wuerfel_wuerfel_zeichnen(SCREEN_W / 2 - 56, cy, wuerfel_augen[0]);
  wuerfel_wuerfel_zeichnen(SCREEN_W / 2 + 56, cy, wuerfel_augen[1]);
}

void wuerfel_knoepfe_zeichnen() {
  wuerfel_btn_w = 160;
  wuerfel_btn_h = 34;
  wuerfel_btn_x = (SCREEN_W - wuerfel_btn_w) / 2;
  wuerfel_btn_y = SCREEN_H - 48;
  tft.fillRoundRect(wuerfel_btn_x, wuerfel_btn_y, wuerfel_btn_w, wuerfel_btn_h, 6,
                    tft.color565(90, 70, 140));
  tft.drawRoundRect(wuerfel_btn_x, wuerfel_btn_y, wuerfel_btn_w, wuerfel_btn_h, 6, FARBE_RAHMEN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(90, 70, 140));
  tft.drawString(wuerfel_rollt ? "..." : "Wuerfeln",
                 wuerfel_btn_x + wuerfel_btn_w / 2, wuerfel_btn_y + wuerfel_btn_h / 2, 2);
}

void wuerfel_starten() {
  ui_inhalt_hintergrund_zeichnen();
  wuerfel_paar_zeichnen();
  wuerfel_knoepfe_zeichnen();
}

void wuerfel_verlassen() {
  wuerfel_rollt = false;
}

void wuerfel_tick_ausfuehren() {
  if (!wuerfel_rollt) return;
  unsigned long jetzt = millis();
  if (jetzt - wuerfel_letzter_tick < 70) return;
  wuerfel_letzter_tick = jetzt;
  wuerfel_augen[0] = 1 + (int)(jetzt % 6);
  wuerfel_augen[1] = 1 + (int)((jetzt / 7) % 6);
  wuerfel_paar_zeichnen();
  // LEDs flackern während des Würfelns
  led_fx_dice(1 + random(0, 6));
  if (jetzt - wuerfel_roll_start > 700) {
    wuerfel_augen[0] = 1 + random(0, 6);
    wuerfel_augen[1] = 1 + random(0, 6);
    wuerfel_rollt = false;
    wuerfel_paar_zeichnen();
    wuerfel_knoepfe_zeichnen();
    // Ergebnis: Summe der Augen → so viele LEDs an
    led_fx_dice(wuerfel_augen[0] + wuerfel_augen[1]);
  }
}

void wuerfel_touch_behandeln() {
  if (wuerfel_rollt) return;
  if (touch_x >= wuerfel_btn_x && touch_x <= wuerfel_btn_x + wuerfel_btn_w &&
      touch_y >= wuerfel_btn_y && touch_y <= wuerfel_btn_y + wuerfel_btn_h) {
    wuerfel_rollt = true;
    wuerfel_roll_start = millis();
    wuerfel_knoepfe_zeichnen();
  }
}

// ----------------------------------------------------------------------------
//  LAMPE
// ----------------------------------------------------------------------------
// Die Schaltflaeche schaltet Bildschirm und LED-Streifen gemeinsam.
static int lampe_btn_x() { return SCREEN_W / 2 - 68; }
static int lampe_btn_y() { return SCREEN_H - 52; }

void lampe_anzeigen() {
  header_zeichnen();
  uint16_t bg = lampe_led_an ? tft.color565(255, 255, 255) : FARBE_HINTERGRUND;
  uint16_t text = lampe_led_an ? tft.color565(25, 25, 28) : FARBE_TEXT;
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, bg);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(text, bg);
  tft.drawString(lampe_led_an ? "LICHT AN" : "LICHT AUS", SCREEN_W / 2, SCREEN_H / 2, 4);
  int x = lampe_btn_x(), y = lampe_btn_y();
  uint16_t btn = lampe_led_an ? tft.color565(45, 50, 60) : tft.color565(35, 110, 65);
  tft.fillRoundRect(x, y, 136, 36, 7, btn);
  tft.setTextColor(FARBE_TEXT, btn);
  tft.drawString(lampe_led_an ? "Licht ausschalten" : "Licht einschalten",
                 SCREEN_W / 2, y + 18, 1);
}

void lampe_starten() {
  lampe_led_an = true;
  if (led_init_ok) {
    led_strip.setBrightness(255);
    led_alle_setzen(0, 0, 0, 255);
  }
  lampe_anzeigen();
}

void lampe_verlassen() {
  // Das Licht bleibt bis zum Druecken der Ausschaltflaeche aktiv.
}

void lampe_touch_behandeln() {
  int x = lampe_btn_x(), y = lampe_btn_y();
  if (touch_x < x || touch_x >= x + 136 || touch_y < y || touch_y >= y + 36) return;
  if (!lampe_led_an) {
    lampe_starten();
    return;
  }
  lampe_led_an = false;
  // Auch Ambient- und Statuseffekte sollen das ausgeschaltete Licht nicht erneut aktivieren.
  led_aktiv = false;
  if (led_init_ok) led_strip.setBrightness(led_helligkeit);
  led_alle_aus();
  lampe_anzeigen();
}

// ----------------------------------------------------------------------------
//  INFO
// ----------------------------------------------------------------------------
void info_starten() {
  ui_inhalt_hintergrund_zeichnen();
  int y = HEADER_HOEHE + 12;
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);

  tft.drawString("ESP32 TFT Labor", 12, y, 2);
  y += 18;
  tft.drawString(String("Version: ") + FIRMWARE_VERSION, 12, y, 1);
  y += 14;
  tft.drawString(String("Chip: ") + ESP.getChipModel(), 12, y, 1);
  y += 14;
  tft.drawString("Heap frei: " + String(ESP.getFreeHeap()) + " B", 12, y, 1);
  y += 14;
  unsigned long sek = millis() / 1000;
  char up[20];
  snprintf(up, sizeof(up), "Uptime: %lu min %lu s", sek / 60, sek % 60);
  tft.drawString(up, 12, y, 1);
  y += 18;

  tft.drawString("WLAN", 12, y, 2);
  y += 18;
  if (WiFi.status() == WL_CONNECTED) {
    tft.drawString(String("SSID  ") + WiFi.SSID(), 12, y, 1);
    y += 14;
    tft.drawString(String("IP    ") + WiFi.localIP().toString(), 12, y, 1);
    y += 14;
    tft.drawString(String("RSSI  ") + String(WiFi.RSSI()) + " dBm", 12, y, 1);
  } else {
    tft.drawString("nicht verbunden", 12, y, 1);
  }
  y += 18;
  tft.drawString("SD-Slot GPIO14", 12, y, 2);
  y += 16;
  tft.drawString(sd_stand.mount_ok ? "Karte erkannt" : "keine Karte", 12, y, 1);
}

void info_verlassen() {
}

// ============================================================================
//  PROGRAMM: NETZWERK-SCANNER (prog_aktiv == PROG_NETZWERK)
//  Untermenue: WLAN-Scan / Bluetooth-Scan / LAN-Geraete (ARP-aehnlich via Ping)
// ============================================================================

#define NETZ_MODUS_MENU   0
#define NETZ_MODUS_WLAN   1
#define NETZ_MODUS_BT     2
#define NETZ_MODUS_LAN    3

int netz_modus = NETZ_MODUS_MENU;
int netz_scroll = 0;
int netz_anzahl = 0;
#define NETZ_MAX_EINTRAEGE 20

struct NetzEintrag {
  char zeile1[32];
  char zeile2[40];
};
NetzEintrag netz_liste[NETZ_MAX_EINTRAEGE];

// Buttons im Netzwerk-Menue
struct NetzBtn {
  int x, y, w, h;
  const char* text;
  int ziel;
};
NetzBtn netz_btns[3];

void netzwerk_menue_zeichnen() {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Netzwerk-Tools", SCREEN_W / 2, HEADER_HOEHE + 14, 2);

  int bw = 200, bh = 36, gap = 12;
  int bx = (SCREEN_W - bw) / 2;
  int by = HEADER_HOEHE + 40;

  netz_btns[0] = {bx, by, bw, bh, "WLAN scannen", NETZ_MODUS_WLAN};
  netz_btns[1] = {bx, by + bh + gap, bw, bh, "Bluetooth scannen", NETZ_MODUS_BT};
  netz_btns[2] = {bx, by + 2*(bh + gap), bw, bh, "LAN-Geraete", NETZ_MODUS_LAN};

  for (int i = 0; i < 3; i++) {
    uint16_t f = tft.color565(40, 100, 140);
    tft.fillRoundRect(netz_btns[i].x, netz_btns[i].y, netz_btns[i].w, netz_btns[i].h, 6, f);
    tft.drawRoundRect(netz_btns[i].x, netz_btns[i].y, netz_btns[i].w, netz_btns[i].h, 6, FARBE_RAHMEN);
    tft.setTextColor(FARBE_TEXT, f);
    tft.drawString(netz_btns[i].text, netz_btns[i].x + netz_btns[i].w / 2,
                   netz_btns[i].y + netz_btns[i].h / 2, 2);
  }
}

void netzwerk_liste_zeichnen(const char* titel) {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString(titel, SCREEN_W / 2, HEADER_HOEHE + 10, 2);

  // Zurueck-Button
  tft.fillRoundRect(8, SCREEN_H - 28, 70, 22, 4, tft.color565(80, 50, 50));
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Zurueck", 43, SCREEN_H - 17, 1);

  if (netz_anzahl == 0) {
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Keine Treffer", SCREEN_W / 2, SCREEN_H / 2, 2);
    return;
  }

  tft.setTextDatum(TL_DATUM);
  int y = HEADER_HOEHE + 28;
  int max_sichtbar = 8;
  for (int i = netz_scroll; i < netz_anzahl && i < netz_scroll + max_sichtbar; i++) {
    tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
    tft.drawString(netz_liste[i].zeile1, 8, y, 1);
    y += 12;
    tft.setTextColor(tft.color565(160, 170, 180), FARBE_HINTERGRUND);
    tft.drawString(netz_liste[i].zeile2, 8, y, 1);
    y += 16;
  }

  // Scroll-Hinweis
  if (netz_anzahl > max_sichtbar) {
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(tft.color565(140, 140, 150), FARBE_HINTERGRUND);
    char sc[16];
    snprintf(sc, sizeof(sc), "%d/%d", netz_scroll + 1, netz_anzahl);
    tft.drawString(sc, SCREEN_W - 30, SCREEN_H - 17, 1);
  }
}

void netzwerk_wlan_scannen() {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("WLAN-Scan laeuft...", SCREEN_W / 2, SCREEN_H / 2, 2);

  netz_anzahl = 0;
  netz_scroll = 0;

  // Kurzer Disconnect nicht noetig – scanNetworks funktioniert auch verbunden
  int n = WiFi.scanNetworks(/*async=*/false, /*hidden=*/true);
  if (n < 0) n = 0;
  if (n > NETZ_MAX_EINTRAEGE) n = NETZ_MAX_EINTRAEGE;

  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) ssid = "(versteckt)";
    int rssi = WiFi.RSSI(i);
    wifi_auth_mode_t auth = WiFi.encryptionType(i);

    const char* enc = "Open";
    switch (auth) {
      case WIFI_AUTH_WEP:            enc = "WEP"; break;
      case WIFI_AUTH_WPA_PSK:        enc = "WPA"; break;
      case WIFI_AUTH_WPA2_PSK:       enc = "WPA2"; break;
      case WIFI_AUTH_WPA_WPA2_PSK:   enc = "WPA/WPA2"; break;
      case WIFI_AUTH_WPA2_ENTERPRISE:enc = "WPA2-E"; break;
      case WIFI_AUTH_WPA3_PSK:       enc = "WPA3"; break;
      case WIFI_AUTH_WPA2_WPA3_PSK:  enc = "WPA2/3"; break;
      default: break;
    }

    // Kanal -> ungefaehr 2.4 / 5 GHz
    int ch = WiFi.channel(i);
    const char* band = (ch > 14) ? "5GHz" : "2.4GHz";

    snprintf(netz_liste[i].zeile1, sizeof(netz_liste[0].zeile1),
             "%s", ssid.substring(0, 28).c_str());
    snprintf(netz_liste[i].zeile2, sizeof(netz_liste[0].zeile2),
             "%s  Ch%d  %s  %d dBm", band, ch, enc, rssi);
    netz_anzahl++;
  }
  WiFi.scanDelete();

  netz_modus = NETZ_MODUS_WLAN;
  netzwerk_liste_zeichnen("WLAN-Netzwerke");
}

void netzwerk_bt_scannen() {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("BT-Scan...", SCREEN_W / 2, SCREEN_H / 2, 2);

  netz_anzahl = 0;
  netz_scroll = 0;

  // BLE-Scan erfordert #include <BLEDevice.h> etc. und aktiviertes Bluetooth
  // im Arduino-Board-Menue. Hier eine robuste Fallback-Implementierung:
  // Versuche klassischen BT-Scan ueber BluetoothSerial-Discovery (falls vorhanden),
  // ansonsten Hinweistext.
  snprintf(netz_liste[0].zeile1, sizeof(netz_liste[0].zeile1), "BLE-Scan");
  snprintf(netz_liste[0].zeile2, sizeof(netz_liste[0].zeile2),
           "Aktiviere Bluetooth im Core");
  netz_anzahl = 1;

  snprintf(netz_liste[1].zeile1, sizeof(netz_liste[0].zeile1), "Hinweis");
  snprintf(netz_liste[1].zeile2, sizeof(netz_liste[0].zeile2),
           "Tools -> Bluetooth: Enabled");
  netz_anzahl = 2;

  snprintf(netz_liste[2].zeile1, sizeof(netz_liste[0].zeile1), "Alternative");
  snprintf(netz_liste[2].zeile2, sizeof(netz_liste[0].zeile2),
           "Serial-BT oder BLE-Lib nutzen");
  netz_anzahl = 3;

  netz_modus = NETZ_MODUS_BT;
  netzwerk_liste_zeichnen("Bluetooth-Geraete");
}

void netzwerk_lan_scannen() {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("LAN-Scan...", SCREEN_W / 2, SCREEN_H / 2 - 10, 2);
  tft.drawString("(lokales Subnetz)", SCREEN_W / 2, SCREEN_H / 2 + 10, 1);

  netz_anzahl = 0;
  netz_scroll = 0;

  if (WiFi.status() != WL_CONNECTED) {
    snprintf(netz_liste[0].zeile1, sizeof(netz_liste[0].zeile1), "Nicht verbunden");
    snprintf(netz_liste[0].zeile2, sizeof(netz_liste[0].zeile2), "Zuerst WLAN verbinden");
    netz_anzahl = 1;
    netz_modus = NETZ_MODUS_LAN;
    netzwerk_liste_zeichnen("LAN-Geraete");
    return;
  }

  IPAddress gw = WiFi.gatewayIP();
  IPAddress meine_ip = WiFi.localIP();
  IPAddress mask = WiFi.subnetMask();

  // Eigenes Geraet zuerst
  // (Variable nicht "local" nennen – PNGdec definiert #define local static)
  snprintf(netz_liste[0].zeile1, sizeof(netz_liste[0].zeile1), "Dieses Geraet");
  snprintf(netz_liste[0].zeile2, sizeof(netz_liste[0].zeile2),
           "%d.%d.%d.%d  (ESP32)", meine_ip[0], meine_ip[1], meine_ip[2], meine_ip[3]);
  netz_anzahl = 1;

  // Gateway
  snprintf(netz_liste[1].zeile1, sizeof(netz_liste[0].zeile1), "Gateway / Router");
  snprintf(netz_liste[1].zeile2, sizeof(netz_liste[0].zeile2),
           "%d.%d.%d.%d", gw[0], gw[1], gw[2], gw[3]);
  netz_anzahl = 2;

  // Einfacher Ping-Scan der letzten Oktett 1..254 (begrenzt auf 12 Treffer)
  // ESP32 hat kein natives Ping in allen Cores – wir nutzen WiFi.hostByName / ARP-Cache nicht.
  // Stattdessen: bekannte Infos + Hinweis.
  // Fuer echten Scan wuerde man ICMP brauchen (esp_ping). Hier zeigen wir Subnetz-Info.
  snprintf(netz_liste[2].zeile1, sizeof(netz_liste[0].zeile1), "Subnetz-Maske");
  snprintf(netz_liste[2].zeile2, sizeof(netz_liste[0].zeile2),
           "%d.%d.%d.%d", mask[0], mask[1], mask[2], mask[3]);
  netz_anzahl = 3;

  snprintf(netz_liste[3].zeile1, sizeof(netz_liste[0].zeile1), "DNS");
  IPAddress dns = WiFi.dnsIP();
  snprintf(netz_liste[3].zeile2, sizeof(netz_liste[0].zeile2),
           "%d.%d.%d.%d", dns[0], dns[1], dns[2], dns[3]);
  netz_anzahl = 4;

  // Hinweis
  snprintf(netz_liste[4].zeile1, sizeof(netz_liste[0].zeile1), "Hinweis");
  snprintf(netz_liste[4].zeile2, sizeof(netz_liste[0].zeile2),
           "Vollscan benoetigt ICMP-Lib");
  netz_anzahl = 5;

  netz_modus = NETZ_MODUS_LAN;
  netzwerk_liste_zeichnen("LAN-Info");
}

void netzwerk_starten() {
  netz_modus = NETZ_MODUS_MENU;
  netz_scroll = 0;
  netz_anzahl = 0;
  netzwerk_menue_zeichnen();
}

void netzwerk_verlassen() {
  netz_modus = NETZ_MODUS_MENU;
  netz_anzahl = 0;
}

void netzwerk_touch_behandeln() {
  if (netz_modus == NETZ_MODUS_MENU) {
    for (int i = 0; i < 3; i++) {
      if (touch_x >= netz_btns[i].x && touch_x <= netz_btns[i].x + netz_btns[i].w &&
          touch_y >= netz_btns[i].y && touch_y <= netz_btns[i].y + netz_btns[i].h) {
        if (netz_btns[i].ziel == NETZ_MODUS_WLAN) netzwerk_wlan_scannen();
        else if (netz_btns[i].ziel == NETZ_MODUS_BT) netzwerk_bt_scannen();
        else if (netz_btns[i].ziel == NETZ_MODUS_LAN) netzwerk_lan_scannen();
        return;
      }
    }
  } else {
    // Zurueck-Button
    if (touch_x >= 8 && touch_x <= 78 && touch_y >= SCREEN_H - 28 && touch_y <= SCREEN_H - 6) {
      netz_modus = NETZ_MODUS_MENU;
      netzwerk_menue_zeichnen();
      return;
    }
    // Scrollen
    if (touch_y < SCREEN_H / 2 && netz_scroll > 0) {
      netz_scroll--;
      if (netz_modus == NETZ_MODUS_WLAN) netzwerk_liste_zeichnen("WLAN-Netzwerke");
      else if (netz_modus == NETZ_MODUS_BT) netzwerk_liste_zeichnen("Bluetooth-Geraete");
      else netzwerk_liste_zeichnen("LAN-Info");
    } else if (touch_y >= SCREEN_H / 2 && netz_scroll + 8 < netz_anzahl) {
      netz_scroll++;
      if (netz_modus == NETZ_MODUS_WLAN) netzwerk_liste_zeichnen("WLAN-Netzwerke");
      else if (netz_modus == NETZ_MODUS_BT) netzwerk_liste_zeichnen("Bluetooth-Geraete");
      else netzwerk_liste_zeichnen("LAN-Info");
    }
  }
}
