// ============================================================================
//  FEEDBACK: Vibrationsmotor + Buzzer
//  Eigene Datei: esp32-tft-feedback.ino
//
//  Hardware (Pins hier eintragen – Standard-Platzhalter):
//    Vibrationsmotor  →  VIBE_PIN   (GPIO, z.B. 26)
//    Buzzer (passiv)  →  BUZZER_PIN (GPIO, z.B. 32)
//
//  Beide koennen per PWM (ledc) angesteuert werden:
//    - Vibration: kurze / lange Pulse, Intensitaet 0…100 %
//    - Buzzer:    kurze / lange Toene, Lautstaerke 0…100 %, Stumm-Schalter
//
//  Akku-Warnung: bei Unterschreiten von 25 % zweimal kurz vibrieren
//  (wird von akku_aktualisieren() aus dem Hauptfile ausgeloest).
// ============================================================================

// ---------- Pin-Definitionen (nur hier aendern) ----------
#ifndef VIBE_PIN
#define VIBE_PIN      26   // Vibrationsmotor (GPIO)
#endif
#ifndef BUZZER_PIN
#define BUZZER_PIN    32   // Passiver Buzzer (GPIO)
#endif

// LEDC (ESP32 Arduino Core 3.x API: ledcAttach / ledcWrite pro Pin)
#define VIBE_LEDC_FREQ   200      // Hz – Motor
#define BUZZER_LEDC_FREQ 2000     // Hz – Standardton
#define LEDC_RES_BITS    8        // 0…255

// ---------- Globale Einstellungen (werden auf SD gespeichert) ----------
bool     vibe_aktiv        = true;
uint8_t  vibe_intensitaet  = 80;   // 0…100 %
bool     buzzer_aktiv      = true;
bool     buzzer_stumm      = false;
uint8_t  buzzer_lautstaerke = 60;  // 0…100 %

// Interne Flags
static bool feedback_init_ok = false;
static bool akku_warn_25_gesendet = false;

// ----------------------------------------------------------------------------
//  Initialisierung (Core 3.x: ledcAttach(pin, freq, resolution))
// ----------------------------------------------------------------------------
void feedback_init() {
  // Vibration
  ledcAttach(VIBE_PIN, VIBE_LEDC_FREQ, LEDC_RES_BITS);
  ledcWrite(VIBE_PIN, 0);

  // Buzzer
  ledcAttach(BUZZER_PIN, BUZZER_LEDC_FREQ, LEDC_RES_BITS);
  ledcWrite(BUZZER_PIN, 0);

  feedback_init_ok = true;
}

// ----------------------------------------------------------------------------
//  Vibration
// ----------------------------------------------------------------------------
static uint8_t vibe_duty() {
  // 0…100 % → 0…255, mind. etwas spuerbar ab ~15 %
  if (vibe_intensitaet == 0) return 0;
  return (uint8_t)constrain((int)vibe_intensitaet * 255 / 100, 20, 255);
}

void vibe_aus() {
  if (!feedback_init_ok) return;
  ledcWrite(VIBE_PIN, 0);
}

void vibe_kurz() {
  if (!feedback_init_ok || !vibe_aktiv) return;
  ledcWrite(VIBE_PIN, vibe_duty());
  delay(60);
  ledcWrite(VIBE_PIN, 0);
}

void vibe_lang() {
  if (!feedback_init_ok || !vibe_aktiv) return;
  ledcWrite(VIBE_PIN, vibe_duty());
  delay(350);
  ledcWrite(VIBE_PIN, 0);
}

void vibe_doppelt_kurz() {
  if (!feedback_init_ok || !vibe_aktiv) return;
  vibe_kurz();
  delay(80);
  vibe_kurz();
}

// ----------------------------------------------------------------------------
//  Buzzer
// ----------------------------------------------------------------------------
static uint8_t buzzer_duty() {
  if (buzzer_stumm || buzzer_lautstaerke == 0) return 0;
  return (uint8_t)constrain((int)buzzer_lautstaerke * 255 / 100, 8, 255);
}

void buzzer_aus() {
  if (!feedback_init_ok) return;
  ledcWrite(BUZZER_PIN, 0);
}

void buzzer_ton(int freq_hz, int dauer_ms) {
  if (!feedback_init_ok || !buzzer_aktiv || buzzer_stumm) return;
  if (freq_hz < 100) freq_hz = 100;
  if (freq_hz > 8000) freq_hz = 8000;
  // Frequenz wechseln und Ton ausgeben (Core 3.x)
  ledcChangeFrequency(BUZZER_PIN, (uint32_t)freq_hz, LEDC_RES_BITS);
  ledcWrite(BUZZER_PIN, buzzer_duty());
  delay(dauer_ms);
  ledcWrite(BUZZER_PIN, 0);
}

void buzzer_kurz() {
  buzzer_ton(2200, 50);
}

void buzzer_lang() {
  buzzer_ton(1800, 280);
}

void buzzer_warn() {
  buzzer_ton(1500, 80);
  delay(40);
  buzzer_ton(1200, 120);
}

// ----------------------------------------------------------------------------
//  Akku-Warnung (25 %)
// ----------------------------------------------------------------------------
void feedback_akku_warn_25() {
  if (akku_warn_25_gesendet) return;
  akku_warn_25_gesendet = true;
  vibe_doppelt_kurz();
  buzzer_warn();
}

void feedback_akku_warn_reset() {
  // Wenn Akku wieder ueber 30 %: Warnung darf erneut ausgeloest werden
  akku_warn_25_gesendet = false;
}

// ----------------------------------------------------------------------------
//  Config laden / speichern (Zeilen in /config.txt)
// ----------------------------------------------------------------------------
void feedback_config_anwenden(const String& key, const String& val) {
  if (key == "vibe_aktiv") {
    vibe_aktiv = (val.toInt() != 0);
  } else if (key == "vibe_int") {
    vibe_intensitaet = (uint8_t)constrain(val.toInt(), 0, 100);
  } else if (key == "buzzer_aktiv") {
    buzzer_aktiv = (val.toInt() != 0);
  } else if (key == "buzzer_stumm") {
    buzzer_stumm = (val.toInt() != 0);
  } else if (key == "buzzer_vol") {
    buzzer_lautstaerke = (uint8_t)constrain(val.toInt(), 0, 100);
  }
}

void feedback_config_schreiben(File& f) {
  f.print("vibe_aktiv=");   f.println(vibe_aktiv ? 1 : 0);
  f.print("vibe_int=");     f.println(vibe_intensitaet);
  f.print("buzzer_aktiv="); f.println(buzzer_aktiv ? 1 : 0);
  f.print("buzzer_stumm="); f.println(buzzer_stumm ? 1 : 0);
  f.print("buzzer_vol=");   f.println(buzzer_lautstaerke);
}

// ----------------------------------------------------------------------------
//  EINSTELLUNGEN → Feedback (Vibration + Buzzer)
// ----------------------------------------------------------------------------
#define FARBE_EINST_FEEDBACK tft.color565(100, 80, 60)

// Unter-Register: 0 = Vibration, 1 = Buzzer
static int feedback_tab = 0;

void einst_feedback_zeichnen() {
  einst_btn_clear();
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);

  // Titel
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("Feedback", SCREEN_W / 2, HEADER_HOEHE + 3, 2);

  // Tabs
  int tab_y = HEADER_HOEHE + 22;
  int tab_w = 140;
  int tab_h = 24;
  int tab0_x = 12;
  int tab1_x = SCREEN_W - 12 - tab_w;

  uint16_t tab_aktiv = FARBE_EINST_BTN_AKTIV;
  uint16_t tab_inakt = FARBE_EINST_BTN;

  tft.fillRoundRect(tab0_x, tab_y, tab_w, tab_h, 5, feedback_tab == 0 ? tab_aktiv : tab_inakt);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, feedback_tab == 0 ? tab_aktiv : tab_inakt);
  tft.drawString("Vibration", tab0_x + tab_w / 2, tab_y + tab_h / 2, 1);
  einst_btn_add(tab0_x, tab_y, tab_w, tab_h, 100);

  tft.fillRoundRect(tab1_x, tab_y, tab_w, tab_h, 5, feedback_tab == 1 ? tab_aktiv : tab_inakt);
  tft.setTextColor(FARBE_TEXT, feedback_tab == 1 ? tab_aktiv : tab_inakt);
  tft.drawString("Buzzer", tab1_x + tab_w / 2, tab_y + tab_h / 2, 1);
  einst_btn_add(tab1_x, tab_y, tab_w, tab_h, 101);

  int y = tab_y + tab_h + 12;
  int btn_w = 52, btn_h = 26;

  if (feedback_tab == 0) {
    // --- Vibration ---
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Aktiv", 10, y + 12, 1);

    int x = 70;
    uint16_t bgAn = vibe_aktiv ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAn);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bgAn);
    tft.drawString("An", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 1);

    x += btn_w + 8;
    uint16_t bgAus = (!vibe_aktiv) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAus);
    tft.setTextColor(FARBE_TEXT, bgAus);
    tft.drawString("Aus", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 2);

    // Intensitaet
    y += 36;
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Intens.", 10, y + 12, 1);

    int hb_w = 32;
    x = 70;
    tft.fillRoundRect(x, y, hb_w, btn_h, 5, FARBE_EINST_BTN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("-", x + hb_w / 2, y + btn_h / 2, 2);
    einst_btn_add(x, y, hb_w, btn_h, 10);

    char hb[8];
    snprintf(hb, sizeof(hb), "%d", (int)vibe_intensitaet);
    tft.fillRect(x + hb_w + 4, y, 44, btn_h, tft.color565(30, 40, 55));
    tft.setTextColor(FARBE_TEXT, tft.color565(30, 40, 55));
    tft.drawString(hb, x + hb_w + 4 + 22, y + btn_h / 2, 2);

    x = x + hb_w + 4 + 44 + 4;
    tft.fillRoundRect(x, y, hb_w, btn_h, 5, FARBE_EINST_BTN);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("+", x + hb_w / 2, y + btn_h / 2, 2);
    einst_btn_add(x, y, hb_w, btn_h, 11);

    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(140, 150, 160), FARBE_HINTERGRUND);
    tft.drawString("%", x + hb_w + 4, y + 12, 1);

    // Test-Buttons
    y += 40;
    int tw = 100;
    int tx = 20;
    tft.fillRoundRect(tx, y, tw, btn_h, 6, FARBE_EINST_BTN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("Kurz", tx + tw / 2, y + btn_h / 2, 2);
    einst_btn_add(tx, y, tw, btn_h, 20);

    tx = SCREEN_W - 20 - tw;
    tft.fillRoundRect(tx, y, tw, btn_h, 6, FARBE_EINST_BTN);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("Lang", tx + tw / 2, y + btn_h / 2, 2);
    einst_btn_add(tx, y, tw, btn_h, 21);

    y += 34;
    tw = 140;
    tx = (SCREEN_W - tw) / 2;
    tft.fillRoundRect(tx, y, tw, btn_h, 6, FARBE_EINST_BTN);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("2x Kurz (Warn)", tx + tw / 2, y + btn_h / 2, 1);
    einst_btn_add(tx, y, tw, btn_h, 22);

  } else {
    // --- Buzzer ---
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Aktiv", 10, y + 12, 1);

    int x = 70;
    uint16_t bgAn = buzzer_aktiv ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAn);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bgAn);
    tft.drawString("An", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 1);

    x += btn_w + 8;
    uint16_t bgAus = (!buzzer_aktiv) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAus);
    tft.setTextColor(FARBE_TEXT, bgAus);
    tft.drawString("Aus", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 2);

    // Stumm
    y += 34;
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Stumm", 10, y + 12, 1);

    x = 70;
    bgAn = buzzer_stumm ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAn);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bgAn);
    tft.drawString("An", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 3);

    x += btn_w + 8;
    bgAus = (!buzzer_stumm) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAus);
    tft.setTextColor(FARBE_TEXT, bgAus);
    tft.drawString("Aus", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 4);

    // Lautstaerke
    y += 36;
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Lautst.", 10, y + 12, 1);

    int hb_w = 32;
    x = 70;
    tft.fillRoundRect(x, y, hb_w, btn_h, 5, FARBE_EINST_BTN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("-", x + hb_w / 2, y + btn_h / 2, 2);
    einst_btn_add(x, y, hb_w, btn_h, 10);

    char hb[8];
    snprintf(hb, sizeof(hb), "%d", (int)buzzer_lautstaerke);
    tft.fillRect(x + hb_w + 4, y, 44, btn_h, tft.color565(30, 40, 55));
    tft.setTextColor(FARBE_TEXT, tft.color565(30, 40, 55));
    tft.drawString(hb, x + hb_w + 4 + 22, y + btn_h / 2, 2);

    x = x + hb_w + 4 + 44 + 4;
    tft.fillRoundRect(x, y, hb_w, btn_h, 5, FARBE_EINST_BTN);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("+", x + hb_w / 2, y + btn_h / 2, 2);
    einst_btn_add(x, y, hb_w, btn_h, 11);

    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(140, 150, 160), FARBE_HINTERGRUND);
    tft.drawString("%", x + hb_w + 4, y + 12, 1);

    // Test
    y += 40;
    int tw = 100;
    int tx = 20;
    tft.fillRoundRect(tx, y, tw, btn_h, 6, FARBE_EINST_BTN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("Kurz", tx + tw / 2, y + btn_h / 2, 2);
    einst_btn_add(tx, y, tw, btn_h, 20);

    tx = SCREEN_W - 20 - tw;
    tft.fillRoundRect(tx, y, tw, btn_h, 6, FARBE_EINST_BTN);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("Lang", tx + tw / 2, y + btn_h / 2, 2);
    einst_btn_add(tx, y, tw, btn_h, 21);
  }

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(tft.color565(130, 140, 150), FARBE_HINTERGRUND);
  tft.drawString("Home = zurueck", SCREEN_W / 2, SCREEN_H - 12, 1);
}

void einst_feedback_touch_behandeln() {
  int id = einst_btn_hit();
  if (id < 0) return;

  bool geaendert = false;

  if (id == 100) {
    if (feedback_tab != 0) { feedback_tab = 0; bildschirm_komplett_neu_zeichnen(); }
    return;
  }
  if (id == 101) {
    if (feedback_tab != 1) { feedback_tab = 1; bildschirm_komplett_neu_zeichnen(); }
    return;
  }

  if (feedback_tab == 0) {
    // Vibration
    if (id == 1) {
      if (!vibe_aktiv) { vibe_aktiv = true; geaendert = true; }
    } else if (id == 2) {
      if (vibe_aktiv) { vibe_aktiv = false; geaendert = true; }
    } else if (id == 10) {
      if (vibe_intensitaet >= 10) { vibe_intensitaet -= 10; geaendert = true; }
      else if (vibe_intensitaet > 0) { vibe_intensitaet = 0; geaendert = true; }
    } else if (id == 11) {
      if (vibe_intensitaet <= 90) { vibe_intensitaet += 10; geaendert = true; }
      else if (vibe_intensitaet < 100) { vibe_intensitaet = 100; geaendert = true; }
    } else if (id == 20) {
      vibe_kurz();
      return;
    } else if (id == 21) {
      vibe_lang();
      return;
    } else if (id == 22) {
      vibe_doppelt_kurz();
      return;
    }
  } else {
    // Buzzer
    if (id == 1) {
      if (!buzzer_aktiv) { buzzer_aktiv = true; geaendert = true; }
    } else if (id == 2) {
      if (buzzer_aktiv) { buzzer_aktiv = false; geaendert = true; }
    } else if (id == 3) {
      if (!buzzer_stumm) { buzzer_stumm = true; geaendert = true; }
    } else if (id == 4) {
      if (buzzer_stumm) { buzzer_stumm = false; geaendert = true; }
    } else if (id == 10) {
      if (buzzer_lautstaerke >= 10) { buzzer_lautstaerke -= 10; geaendert = true; }
      else if (buzzer_lautstaerke > 0) { buzzer_lautstaerke = 0; geaendert = true; }
    } else if (id == 11) {
      if (buzzer_lautstaerke <= 90) { buzzer_lautstaerke += 10; geaendert = true; }
      else if (buzzer_lautstaerke < 100) { buzzer_lautstaerke = 100; geaendert = true; }
    } else if (id == 20) {
      buzzer_kurz();
      return;
    } else if (id == 21) {
      buzzer_lang();
      return;
    }
  }

  if (geaendert) {
    config_speichern();
    bildschirm_komplett_neu_zeichnen();
  }
}
