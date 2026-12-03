// ============================================================================
//  LED-STREIFEN  (SK6812 / WS2814 RGBW)
//  Eigene Datei: esp32-tft-led.ino
//
//  Hardware:
//    Typ:          SK6812 / WS2814 RGBW
//    Anzahl:       6 LEDs
//    Color Order:  GRB (+ White-Kanal)  →  NeoPixel: NEO_GRBW
//    Signalpin:    GPIO25  (D25)
//    Spannung:     5 V (typ. 55 mA pro LED bei voller Weiß-Helligkeit)
//    Protokoll:    WS281x 800 kHz
//
//  LED-Adressen (Index 0 … 5, von der Signal-Seite aus gezählt):
//    LED 0  →  Status WLAN
//    LED 1  →  Status Bluetooth
//    LED 2  →  Status SD-Karte
//    LED 3  →  Status Akku / Power
//    LED 4  →  Status OTA / Update
//    LED 5  →  Allgemein / Ambient / Fehler / Reserviert
//
//  Betriebsarten:
//    - Aus          : alle LEDs aus (Strom sparen)
//    - Aktiv (Std.) : Status-Modus oder Ambient, je nach Einstellung
//    - Ambient      : alle 6 LEDs in einer gewählten Farbe
//    - Status       : LEDs spiegeln Systemzustand (WLAN/BT/SD/Akku/OTA)
//    - Test         : kurze Demo-Sequenz (Chase / Farben)
//
//  Bibliothek: Adafruit NeoPixel
//    (Arduino-Bibliotheksverwaltung → „Adafruit NeoPixel“ installieren)
// ============================================================================

#include <Adafruit_NeoPixel.h>

// ----------------------------------------------------------------------------
//  Hardware-Definition
// ----------------------------------------------------------------------------
// Pins/Adressen: siehe esp32-tft-pins.ino (Fallback hier)
#ifndef LED_PIN
#define LED_PIN           25
#endif
#ifndef LED_ANZAHL
#define LED_ANZAHL        6
#endif
#define LED_TYP           (NEO_GRBW + NEO_KHZ800)

#ifndef LED_ADR_WLAN
#define LED_ADR_WLAN      0
#define LED_ADR_BT        1
#define LED_ADR_SD        2
#define LED_ADR_AKKU      3
#define LED_ADR_OTA       4
#define LED_ADR_ALLGEMEIN 5
#endif

// ----------------------------------------------------------------------------
//  Globale LED-Zustände (werden auf SD in /config.txt gespeichert)
// ----------------------------------------------------------------------------
bool  led_aktiv          = true;   // Master: An (Standard) / Aus
bool  led_ambient        = false;  // Ambient-Modus (Farbe auf allen LEDs)
bool  led_status_modus   = true;   // Status-LEDs (nur wenn Ambient aus)
bool  led_statusleiste_ambient = true; // Statusleiste in Ambient-Farbe tönen
uint8_t led_helligkeit   = 40;     // 0…255 (Standard eher dunkel → Strom/Augen)
uint8_t led_ambient_r    = 0;
uint8_t led_ambient_g    = 80;
uint8_t led_ambient_b    = 180;
uint8_t led_ambient_w    = 0;

// Interne Hilfsflags
static bool led_init_ok = false;
static unsigned long led_test_ende = 0;
static bool led_im_test = false;

Adafruit_NeoPixel led_strip(LED_ANZAHL, LED_PIN, LED_TYP);

// Vordefinierte Ambient-Farben (R,G,B,W) – Index für Farbwähler
struct LedFarbe {
  uint8_t r, g, b, w;
  const char* name;
};

static const LedFarbe LED_FARBEN[] = {
  { 255,   0,   0,  0, "Rot"     },
  { 255,  60,   0,  0, "Orange"  },
  { 255, 180,   0,  0, "Gelb"    },
  { 180, 255,   0,  0, "Limette" },
  {   0, 220,   0,  0, "Gruen"   },
  {   0, 200, 120,  0, "Mint"    },
  {   0, 180, 255,  0, "Cyan"    },
  {   0, 100, 255,  0, "Azur"    },
  {   0,  40, 255,  0, "Blau"    },
  { 100,   0, 255,  0, "Indigo"  },
  { 180,   0, 255,  0, "Violett" },
  { 255,   0, 180,  0, "Magenta" },
  { 255,  40, 120,  0, "Pink"    },
  { 255, 255, 255,  0, "Weiss"   },
  { 200, 180, 140, 40, "Warm"    },
  {   0,   0,   0, 80, "Weiss-W" },
};
static const int LED_FARBEN_ANZ = sizeof(LED_FARBEN) / sizeof(LED_FARBEN[0]);
static int led_farb_index = 8;  // Standard: Blau

// Ambient-Animation: 0=fest, 1=Atem, 2=Lauflicht
uint8_t led_ambient_anim = 0;
static unsigned long led_anim_tick = 0;

// ----------------------------------------------------------------------------
//  Low-Level
// ----------------------------------------------------------------------------
static void led_helligkeit_anwenden() {
  if (!led_init_ok) return;
  led_strip.setBrightness(led_helligkeit);
}

static uint32_t led_farbe(uint8_t r, uint8_t g, uint8_t b, uint8_t w = 0) {
  return led_strip.Color(r, g, b, w);
}

void led_alle_aus() {
  if (!led_init_ok) return;
  led_strip.clear();
  led_strip.show();
}

void led_alle_setzen(uint8_t r, uint8_t g, uint8_t b, uint8_t w = 0) {
  if (!led_init_ok) return;
  uint32_t c = led_farbe(r, g, b, w);
  for (int i = 0; i < LED_ANZAHL; i++) led_strip.setPixelColor(i, c);
  led_strip.show();
}

void led_pixel_setzen(int idx, uint8_t r, uint8_t g, uint8_t b, uint8_t w = 0) {
  if (!led_init_ok || idx < 0 || idx >= LED_ANZAHL) return;
  led_strip.setPixelColor(idx, led_farbe(r, g, b, w));
}

void led_zeigen() {
  if (!led_init_ok) return;
  led_strip.show();
}

// ----------------------------------------------------------------------------
//  Initialisierung (einmal in setup() aufrufen)
// ----------------------------------------------------------------------------
void led_init() {
  led_strip.begin();
  led_strip.setBrightness(led_helligkeit);
  led_strip.clear();
  led_strip.show();
  led_init_ok = true;
  led_aktualisieren();
}

// ----------------------------------------------------------------------------
//  Aktuellen Modus auf die LEDs anwenden
// ----------------------------------------------------------------------------
void led_aktualisieren() {
  if (!led_init_ok) return;
  if (led_im_test && millis() < led_test_ende) return;  // Test läuft noch

  led_im_test = false;
  led_helligkeit_anwenden();

  if (!led_aktiv) {
    led_alle_aus();
    return;
  }

  if (led_ambient) {
    if (led_ambient_anim == 0) {
      led_alle_setzen(led_ambient_r, led_ambient_g, led_ambient_b, led_ambient_w);
    } else if (led_ambient_anim == 1) {
      // Atem: Helligkeit sanft auf/ab
      unsigned long t = millis() / 20;
      float phase = (t % 100) / 100.0f;
      if (phase > 0.5f) phase = 1.0f - phase;
      float f = 0.25f + phase * 1.5f;  // 0.25…1.0
      uint8_t r = (uint8_t)constrain((int)(led_ambient_r * f), 0, 255);
      uint8_t g = (uint8_t)constrain((int)(led_ambient_g * f), 0, 255);
      uint8_t b = (uint8_t)constrain((int)(led_ambient_b * f), 0, 255);
      uint8_t w = (uint8_t)constrain((int)(led_ambient_w * f), 0, 255);
      led_alle_setzen(r, g, b, w);
    } else {
      // Lauflicht
      int pos = (millis() / 120) % LED_ANZAHL;
      led_strip.clear();
      for (int i = 0; i < LED_ANZAHL; i++) {
        if (i == pos) {
          led_pixel_setzen(i, led_ambient_r, led_ambient_g, led_ambient_b, led_ambient_w);
        } else {
          led_pixel_setzen(i, led_ambient_r / 8, led_ambient_g / 8, led_ambient_b / 8, led_ambient_w / 8);
        }
      }
      led_zeigen();
    }
    return;
  }

  if (led_status_modus) {
    led_status_zeichnen();
    return;
  }

  // Fallback: aus
  led_alle_aus();
}

// ----------------------------------------------------------------------------
//  Status-Modus: LEDs spiegeln Systemzustand
//  (wird z. B. aus header_zeichnen oder periodisch aufgerufen)
// ----------------------------------------------------------------------------
void led_status_zeichnen() {
  if (!led_init_ok || !led_aktiv || led_ambient || led_im_test) return;

  led_strip.clear();

  // LED 0 – WLAN
  if (WiFi.status() == WL_CONNECTED) {
    led_pixel_setzen(LED_ADR_WLAN, 0, 180, 0);       // grün
  } else {
    led_pixel_setzen(LED_ADR_WLAN, 120, 20, 0);      // dunkelorange
  }

  // LED 1 – Bluetooth (Platzhalter: status_bt aus Main)
  if (status_bt) {
    led_pixel_setzen(LED_ADR_BT, 0, 80, 220);        // blau
  } else {
    led_pixel_setzen(LED_ADR_BT, 30, 30, 40);        // dunkel
  }

  // LED 2 – SD
  if (sd_stand.mount_ok) {
    led_pixel_setzen(LED_ADR_SD, 0, 160, 120);       // türkis
  } else {
    led_pixel_setzen(LED_ADR_SD, 100, 20, 20);       // rot
  }

  // LED 3 – Akku (status_akku 0..4)
  if (status_akku >= 3) {
    led_pixel_setzen(LED_ADR_AKKU, 0, 180, 40);      // voll/grün
  } else if (status_akku == 2) {
    led_pixel_setzen(LED_ADR_AKKU, 180, 160, 0);     // mittel/gelb
  } else {
    led_pixel_setzen(LED_ADR_AKKU, 200, 40, 0);      // niedrig/orange
  }

  // LED 4 – OTA (kurz grün wenn aktiv – hier nur „bereit“)
  led_pixel_setzen(LED_ADR_OTA, 40, 40, 50);

  // LED 5 – Allgemein: leichtes Weiß wenn alles ok, sonst nichts
  bool alles_ok = (WiFi.status() == WL_CONNECTED) && sd_stand.mount_ok;
  if (alles_ok) {
    led_pixel_setzen(LED_ADR_ALLGEMEIN, 0, 0, 0, 20);  // schwaches Weiß
  }

  led_zeigen();
}

// ----------------------------------------------------------------------------
//  Test-Sequenz (nicht-blockierend über millis, hier einfache Chase)
// ----------------------------------------------------------------------------
void led_test_starten() {
  if (!led_init_ok) return;
  led_im_test = true;
  led_test_ende = millis() + 3500;

  // Schnelle Farb-Chase-Sequenz (blockierend, kurz)
  const uint32_t farben[] = {
    led_farbe(255, 0, 0),
    led_farbe(0, 255, 0),
    led_farbe(0, 0, 255),
    led_farbe(255, 255, 0),
    led_farbe(0, 255, 255),
    led_farbe(255, 0, 255),
    led_farbe(255, 255, 255, 0),
    led_farbe(0, 0, 0, 80),
  };
  const int n = sizeof(farben) / sizeof(farben[0]);

  led_helligkeit_anwenden();
  for (int runde = 0; runde < 2; runde++) {
    for (int f = 0; f < n; f++) {
      for (int i = 0; i < LED_ANZAHL; i++) {
        led_strip.clear();
        led_strip.setPixelColor(i, farben[f]);
        led_strip.show();
        delay(45);
      }
    }
  }
  // Alle kurz weiß
  led_alle_setzen(180, 180, 180, 40);
  delay(250);
  led_im_test = false;
  led_aktualisieren();
}

// ----------------------------------------------------------------------------
//  Config-Hilfen (von config_laden / config_speichern aus Main aufgerufen)
// ----------------------------------------------------------------------------
void led_config_anwenden(const String& key, const String& val) {
  if (key == "led_aktiv") {
    led_aktiv = (val.toInt() != 0);
  } else if (key == "led_ambient") {
    led_ambient = (val.toInt() != 0);
  } else if (key == "led_status") {
    led_status_modus = (val.toInt() != 0);
  } else if (key == "led_bri") {
    int v = val.toInt();
    if (v < 0) v = 0;
    if (v > 255) v = 255;
    led_helligkeit = (uint8_t)v;
  } else if (key == "led_r") {
    led_ambient_r = (uint8_t)constrain(val.toInt(), 0, 255);
  } else if (key == "led_g") {
    led_ambient_g = (uint8_t)constrain(val.toInt(), 0, 255);
  } else if (key == "led_b") {
    led_ambient_b = (uint8_t)constrain(val.toInt(), 0, 255);
  } else if (key == "led_w") {
    led_ambient_w = (uint8_t)constrain(val.toInt(), 0, 255);
  } else if (key == "led_fidx") {
    int i = val.toInt();
    if (i >= 0 && i < LED_FARBEN_ANZ) {
      led_farb_index = i;
      led_ambient_r = LED_FARBEN[i].r;
      led_ambient_g = LED_FARBEN[i].g;
      led_ambient_b = LED_FARBEN[i].b;
      led_ambient_w = LED_FARBEN[i].w;
    }
  } else if (key == "led_anim") {
    led_ambient_anim = (uint8_t)constrain(val.toInt(), 0, 2);
  } else if (key == "led_header") {
    led_statusleiste_ambient = (val.toInt() != 0);
  }
}

void led_config_schreiben(File& f) {
  f.print("led_aktiv=");  f.println(led_aktiv ? 1 : 0);
  f.print("led_ambient="); f.println(led_ambient ? 1 : 0);
  f.print("led_status=");  f.println(led_status_modus ? 1 : 0);
  f.print("led_bri=");     f.println(led_helligkeit);
  f.print("led_r=");       f.println(led_ambient_r);
  f.print("led_g=");       f.println(led_ambient_g);
  f.print("led_b=");       f.println(led_ambient_b);
  f.print("led_w=");       f.println(led_ambient_w);
  f.print("led_fidx=");    f.println(led_farb_index);
  f.print("led_anim=");    f.println(led_ambient_anim);
  f.print("led_header=");  f.println(led_statusleiste_ambient ? 1 : 0);
}

// ----------------------------------------------------------------------------
//  EINSTELLUNGEN → LED  (UI mit Registerkarten)
// ----------------------------------------------------------------------------
// Tab 0 = Steuerung/Test, Tab 1 = Ambient (Farben + Animation)
// Button-IDs:
//   100/101 = Tabs
//   1/2 Aktiv, 3/4 Ambient, 5/6 Status, 7 Test
//   10/11 Helligkeit
//   30/31/32 Animation
//   20… = Farbwahl

#define FARBE_EINST_LED tft.color565(90, 70, 130)

static int led_ui_tab = 0;  // 0=Steuerung, 1=Ambient

void einst_led_zeichnen() {
  einst_btn_clear();
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("LED-Streifen", SCREEN_W / 2, HEADER_HOEHE + 2, 2);

  // Tabs
  int tab_y = HEADER_HOEHE + 20;
  int tab_w = 140;
  int tab_h = 22;
  int tab0_x = 12;
  int tab1_x = SCREEN_W - 12 - tab_w;
  uint16_t tab_aktiv = FARBE_EINST_BTN_AKTIV;
  uint16_t tab_inakt = FARBE_EINST_BTN;

  tft.fillRoundRect(tab0_x, tab_y, tab_w, tab_h, 5, led_ui_tab == 0 ? tab_aktiv : tab_inakt);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, led_ui_tab == 0 ? tab_aktiv : tab_inakt);
  tft.drawString("Steuerung", tab0_x + tab_w / 2, tab_y + tab_h / 2, 1);
  einst_btn_add(tab0_x, tab_y, tab_w, tab_h, 100);

  tft.fillRoundRect(tab1_x, tab_y, tab_w, tab_h, 5, led_ui_tab == 1 ? tab_aktiv : tab_inakt);
  tft.setTextColor(FARBE_TEXT, led_ui_tab == 1 ? tab_aktiv : tab_inakt);
  tft.drawString("Ambient", tab1_x + tab_w / 2, tab_y + tab_h / 2, 1);
  einst_btn_add(tab1_x, tab_y, tab_w, tab_h, 101);

  int y = tab_y + tab_h + 10;
  int btn_w = 52, btn_h = 24;

  if (led_ui_tab == 0) {
    // --- Steuerung / Test ---
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Aktiv", 10, y + 10, 1);

    int x = 70;
    uint16_t bgAn = led_aktiv ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAn);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bgAn);
    tft.drawString("An", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 1);

    x += btn_w + 8;
    uint16_t bgAus = (!led_aktiv) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAus);
    tft.setTextColor(FARBE_TEXT, bgAus);
    tft.drawString("Aus", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 2);

    // Ambient An/Aus
    y += 30;
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Ambient", 10, y + 10, 1);

    x = 70;
    bgAn = led_ambient ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAn);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bgAn);
    tft.drawString("An", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 3);

    x += btn_w + 8;
    bgAus = (!led_ambient) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAus);
    tft.setTextColor(FARBE_TEXT, bgAus);
    tft.drawString("Aus", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 4);

    // Status-LEDs + Statusleiste-Faerbung (kompakt in einer Zeile-Gruppe)
    y += 28;
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Status", 10, y + 10, 1);

    x = 70;
    bgAn = led_status_modus ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAn);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bgAn);
    tft.drawString("An", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 5);

    x += btn_w + 8;
    bgAus = (!led_status_modus) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAus);
    tft.setTextColor(FARBE_TEXT, bgAus);
    tft.drawString("Aus", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 6);

    // Statusleiste in Ambient-Farbe (An/Aus)
    y += 28;
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Leiste", 10, y + 10, 1);

    x = 70;
    bgAn = led_statusleiste_ambient ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAn);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bgAn);
    tft.drawString("An", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 12);

    x += btn_w + 8;
    bgAus = (!led_statusleiste_ambient) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
    tft.fillRoundRect(x, y, btn_w, btn_h, 5, bgAus);
    tft.setTextColor(FARBE_TEXT, bgAus);
    tft.drawString("Aus", x + btn_w / 2, y + btn_h / 2, 1);
    einst_btn_add(x, y, btn_w, btn_h, 13);

    // Helligkeit
    y += 28;
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Helligk.", 10, y + 10, 1);

    int hb_w = 32;
    x = 70;
    tft.fillRoundRect(x, y, hb_w, btn_h, 5, FARBE_EINST_BTN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("-", x + hb_w / 2, y + btn_h / 2, 2);
    einst_btn_add(x, y, hb_w, btn_h, 10);

    char hb[8];
    snprintf(hb, sizeof(hb), "%d", (int)((led_helligkeit * 100) / 255));
    tft.fillRect(x + hb_w + 4, y, 40, btn_h, tft.color565(30, 40, 55));
    tft.setTextColor(FARBE_TEXT, tft.color565(30, 40, 55));
    tft.drawString(hb, x + hb_w + 4 + 20, y + btn_h / 2, 2);

    x = x + hb_w + 4 + 40 + 4;
    tft.fillRoundRect(x, y, hb_w, btn_h, 5, FARBE_EINST_BTN);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("+", x + hb_w / 2, y + btn_h / 2, 2);
    einst_btn_add(x, y, hb_w, btn_h, 11);

    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tft.color565(140, 150, 160), FARBE_HINTERGRUND);
    tft.drawString("%", x + hb_w + 4, y + 10, 1);

    // Test
    y += 34;
    int test_w = 120;
    int test_x = (SCREEN_W - test_w) / 2;
    tft.fillRoundRect(test_x, y, test_w, btn_h + 2, 6, FARBE_EINST_BTN);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
    tft.drawString("Test-Sequenz", test_x + test_w / 2, y + (btn_h + 2) / 2, 2);
    einst_btn_add(test_x, y, test_w, btn_h + 2, 7);

  } else {
    // --- Ambient: Farben (2 Reihen) + Animation ---
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Ambient-Farbe", SCREEN_W / 2, y, 1);
    y += 14;

    int sw = 28;
    int gap = 6;
    int cols = 8;
    int rows = 2;
    int total_w = cols * sw + (cols - 1) * gap;
    int sx0 = (SCREEN_W - total_w) / 2;

    for (int i = 0; i < LED_FARBEN_ANZ && i < cols * rows; i++) {
      int col = i % cols;
      int row = i / cols;
      int px = sx0 + col * (sw + gap);
      int py = y + row * (sw + 4);
      uint16_t c = tft.color565(LED_FARBEN[i].r, LED_FARBEN[i].g, LED_FARBEN[i].b);
      if (LED_FARBEN[i].r < 40 && LED_FARBEN[i].g < 40 && LED_FARBEN[i].b < 40 && LED_FARBEN[i].w > 0) {
        c = tft.color565(200, 180, 140);
      }
      tft.fillRoundRect(px, py, sw, sw, 4, c);
      if (i == led_farb_index) {
        tft.drawRoundRect(px - 1, py - 1, sw + 2, sw + 2, 4, FARBE_RAHMEN_AKTIV);
        tft.drawRoundRect(px, py, sw, sw, 4, TFT_WHITE);
      } else {
        tft.drawRoundRect(px, py, sw, sw, 4, FARBE_RAHMEN);
      }
      einst_btn_add(px, py, sw, sw, 20 + i);
    }

    y += 2 * (sw + 4) + 8;
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(tft.color565(160, 170, 180), FARBE_HINTERGRUND);
    char fn[28];
    snprintf(fn, sizeof(fn), "%s", LED_FARBEN[led_farb_index].name);
    tft.drawString(fn, SCREEN_W / 2, y, 1);

    // Animation (grosse, gut treffbare Buttons)
    y += 14;
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Animation", SCREEN_W / 2, y, 1);
    y += 14;

    const char* anim_namen[] = { "Fest", "Atem", "Lauf" };
    int aw = 80;
    int ah = 28;
    int total_aw = 3 * aw + 2 * 10;
    int ax = (SCREEN_W - total_aw) / 2;
    for (int a = 0; a < 3; a++) {
      uint16_t bg = (led_ambient_anim == a) ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
      tft.fillRoundRect(ax, y, aw, ah, 6, bg);
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(FARBE_TEXT, bg);
      tft.drawString(anim_namen[a], ax + aw / 2, y + ah / 2, 2);
      einst_btn_add(ax, y, aw, ah, 30 + a);
      ax += aw + 10;
    }

    // Hinweis
    y += ah + 8;
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(tft.color565(140, 150, 160), FARBE_HINTERGRUND);
    tft.drawString(led_ambient ? "Ambient aktiv" : "Auswahl aktiviert Ambient", SCREEN_W / 2, y, 1);
  }

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(tft.color565(130, 140, 150), FARBE_HINTERGRUND);
  tft.drawString("Home = zurueck", SCREEN_W / 2, SCREEN_H - 10, 1);
}

void einst_led_touch_behandeln() {
  int id = einst_btn_hit();
  if (id < 0) return;

  bool geaendert = false;

  if (id == 100) {
    if (led_ui_tab != 0) { led_ui_tab = 0; bildschirm_komplett_neu_zeichnen(); }
    return;
  }
  if (id == 101) {
    if (led_ui_tab != 1) { led_ui_tab = 1; bildschirm_komplett_neu_zeichnen(); }
    return;
  }

  if (id == 1) {
    if (!led_aktiv) { led_aktiv = true; geaendert = true; }
  } else if (id == 2) {
    if (led_aktiv) { led_aktiv = false; geaendert = true; }
  } else if (id == 3) {
    if (!led_ambient) { led_ambient = true; geaendert = true; }
  } else if (id == 4) {
    if (led_ambient) { led_ambient = false; geaendert = true; }
  } else if (id == 5) {
    if (!led_status_modus) { led_status_modus = true; geaendert = true; }
  } else if (id == 6) {
    if (led_status_modus) { led_status_modus = false; geaendert = true; }
  } else if (id == 12) {
    if (!led_statusleiste_ambient) { led_statusleiste_ambient = true; geaendert = true; }
  } else if (id == 13) {
    if (led_statusleiste_ambient) { led_statusleiste_ambient = false; geaendert = true; }
  } else if (id == 7) {
    led_test_starten();
    bildschirm_komplett_neu_zeichnen();
    return;
  } else if (id == 10) {
    if (led_helligkeit >= 15) { led_helligkeit -= 15; geaendert = true; }
    else if (led_helligkeit > 0) { led_helligkeit = 0; geaendert = true; }
  } else if (id == 11) {
    if (led_helligkeit <= 240) { led_helligkeit += 15; geaendert = true; }
    else if (led_helligkeit < 255) { led_helligkeit = 255; geaendert = true; }
  } else if (id >= 20 && id < 20 + LED_FARBEN_ANZ) {
    int fi = id - 20;
    if (fi != led_farb_index) {
      led_farb_index = fi;
      led_ambient_r = LED_FARBEN[fi].r;
      led_ambient_g = LED_FARBEN[fi].g;
      led_ambient_b = LED_FARBEN[fi].b;
      led_ambient_w = LED_FARBEN[fi].w;
      geaendert = true;
    }
  } else if (id >= 30 && id <= 32) {
    // Animation wählen – Ambient automatisch aktivieren, damit Effekt sichtbar wird
    uint8_t a = (uint8_t)(id - 30);
    if (led_ambient_anim != a || !led_ambient) {
      led_ambient_anim = a;
      if (!led_ambient) led_ambient = true;
      geaendert = true;
    }
  }

  if (geaendert) {
    config_speichern();
    led_aktualisieren();
    bildschirm_komplett_neu_zeichnen();
  }
}
