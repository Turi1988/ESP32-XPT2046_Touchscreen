#pragma GCC optimize ("Os")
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
// Ambient-Farbverlauf: 0=aus, 1=Regenbogen, 2=Sonnenuntergang, 3=Ozean
uint8_t led_ambient_gradient = 0;
static unsigned long led_anim_tick = 0;
static unsigned long led_einzeln_test_ende = 0;
static int led_einzeln_test_idx = -1;

// ----------------------------------------------------------------------------
//  Event-Effekte (Spiele / Apps) – überschreiben kurz Status/Ambient
// ----------------------------------------------------------------------------
enum {
  LED_FX_NONE = 0,
  LED_FX_SUCCESS,   // äussere 2 LEDs grün (kurz)
  LED_FX_FAIL,      // alle rot pulsierend
  LED_FX_WIN,       // alle grün, kurze Feier
  LED_FX_DICE,      // zufällige LEDs (Würfel)
  LED_FX_PAINT,     // feste Farbe (Paint-Stift)
  LED_FX_FLASH,     // kurze Vollfarbe
  LED_FX_LEVEL      // Lauflicht in Akzentfarbe
};

static int           led_fx_typ = LED_FX_NONE;
static unsigned long led_fx_t0 = 0;   // Startzeit Effekt (Name != Funktion led_fx_start)
static unsigned long led_fx_dauer = 0;
static uint8_t       led_fx_r = 0, led_fx_g = 0, led_fx_b = 0, led_fx_w = 0;
static int           led_fx_param = 0;  // z.B. Würfel-Augen, Maske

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

// Effekt starten (nicht blockierend; wird in led_aktualisieren gezeichnet)
void led_fx_start(int typ, unsigned long dauer_ms, uint8_t r = 0, uint8_t g = 0, uint8_t b = 0, int param = 0) {
  if (!led_init_ok || !led_aktiv) return;
  led_fx_typ   = typ;
  led_fx_t0    = millis();
  led_fx_dauer = dauer_ms;
  led_fx_r = r; led_fx_g = g; led_fx_b = b; led_fx_w = 0;
  led_fx_param = param;
}

void led_fx_success()  { led_fx_start(LED_FX_SUCCESS, 600, 0, 220, 40); }
void led_fx_fail()     { led_fx_start(LED_FX_FAIL, 1800, 220, 20, 10); }
void led_fx_win()      { led_fx_start(LED_FX_WIN, 1400, 20, 220, 40); }
void led_fx_levelup()  { led_fx_start(LED_FX_LEVEL, 900, 40, 160, 255); }
void led_fx_flash(uint8_t r, uint8_t g, uint8_t b, unsigned long ms = 400) {
  led_fx_start(LED_FX_FLASH, ms, r, g, b);
}
void led_fx_dice(int augen_summe) {
  // param = Anzahl leuchtender LEDs (1…6), abgeleitet von Augenzahl
  int n = augen_summe;
  if (n < 1) n = 1;
  if (n > 6) n = 6;
  led_fx_start(LED_FX_DICE, 900, 255, 200, 40, n);
}
void led_fx_paint_rgb(uint8_t r, uint8_t g, uint8_t b) {
  led_fx_start(LED_FX_PAINT, 2500, r, g, b);
}
void led_fx_paint565(uint16_t c) {
  uint8_t r = (uint8_t)(((c >> 11) & 0x1F) * 255 / 31);
  uint8_t g = (uint8_t)(((c >> 5)  & 0x3F) * 255 / 63);
  uint8_t b = (uint8_t)(( c        & 0x1F) * 255 / 31);
  led_fx_paint_rgb(r, g, b);
}

// Effekt-Frame zeichnen; true = Effekt läuft noch
static bool led_fx_zeichnen() {
  if (led_fx_typ == LED_FX_NONE) return false;
  unsigned long jetzt = millis();
  unsigned long age = jetzt - led_fx_t0;
  if (age >= led_fx_dauer) {
    led_fx_typ = LED_FX_NONE;
    return false;
  }

  float t = (float)age / (float)led_fx_dauer;  // 0…1

  switch (led_fx_typ) {
    case LED_FX_SUCCESS: {
      // äussere LEDs 0 und 5 grün, kurz hell
      led_strip.clear();
      uint8_t bri = (t < 0.3f) ? 255 : (uint8_t)(255 * (1.0f - t));
      led_pixel_setzen(0, 0, bri, 20);
      led_pixel_setzen(LED_ANZAHL - 1, 0, bri, 20);
      led_zeigen();
      break;
    }
    case LED_FX_FAIL: {
      // rotes Pulsieren auf allen (Dreieckswelle, kein sin nötig)
      unsigned long zyklus = age % 400;
      float phase = (zyklus < 200) ? (zyklus / 200.0f) : (2.0f - zyklus / 200.0f);
      uint8_t r = (uint8_t)(led_fx_r * phase);
      uint8_t g = (uint8_t)(led_fx_g * phase * 0.3f);
      uint8_t b = (uint8_t)(led_fx_b * phase * 0.2f);
      led_alle_setzen(r, g, b, 0);
      break;
    }
    case LED_FX_WIN: {
      // grün + laufender Highlight
      int pos = (age / 80) % LED_ANZAHL;
      for (int i = 0; i < LED_ANZAHL; i++) {
        if (i == pos) led_pixel_setzen(i, 40, 255, 60);
        else          led_pixel_setzen(i, 0, 120, 20);
      }
      led_zeigen();
      break;
    }
    case LED_FX_DICE: {
      // währenddessen flackern, am Ende n LEDs an
      led_strip.clear();
      if (t < 0.7f) {
        for (int i = 0; i < LED_ANZAHL; i++) {
          if (random(0, 3) == 0)
            led_pixel_setzen(i, led_fx_r, led_fx_g, led_fx_b);
        }
      } else {
        int n = led_fx_param;
        if (n < 1) n = 1;
        if (n > LED_ANZAHL) n = LED_ANZAHL;
        for (int i = 0; i < n; i++)
          led_pixel_setzen(i, led_fx_r, led_fx_g, led_fx_b);
      }
      led_zeigen();
      break;
    }
    case LED_FX_PAINT: {
      led_alle_setzen(led_fx_r, led_fx_g, led_fx_b, 0);
      break;
    }
    case LED_FX_FLASH: {
      float f = (t < 0.5f) ? 1.0f : (1.0f - t) * 2.0f;
      led_alle_setzen((uint8_t)(led_fx_r * f), (uint8_t)(led_fx_g * f), (uint8_t)(led_fx_b * f), 0);
      break;
    }
    case LED_FX_LEVEL: {
      int pos = (age / 70) % LED_ANZAHL;
      led_strip.clear();
      for (int i = 0; i < LED_ANZAHL; i++) {
        int d = abs(i - pos);
        if (d == 0) led_pixel_setzen(i, led_fx_r, led_fx_g, led_fx_b);
        else if (d == 1) led_pixel_setzen(i, led_fx_r / 4, led_fx_g / 4, led_fx_b / 4);
      }
      led_zeigen();
      break;
    }
    default:
      led_fx_typ = LED_FX_NONE;
      return false;
  }
  return true;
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
//  Boot-Animation (blockierend, läuft parallel zum Bootscreen-Text/Logo)
//  Sanftes Auffüllen → Chase → kurzes Aufleuchten → Ausblendung
// ----------------------------------------------------------------------------
void led_boot_animation(unsigned long dauer_ms) {
  if (!led_init_ok || !led_aktiv) {
    delay(dauer_ms);
    return;
  }

  // Während Boot etwas heller wirken lassen, danach wieder Normalhelligkeit
  uint8_t bri_alt = led_helligkeit;
  uint8_t bri_boot = (bri_alt < 80) ? 100 : bri_alt;
  if (bri_boot > 180) bri_boot = 180;
  led_strip.setBrightness(bri_boot);

  unsigned long t0 = millis();
  // Phasenanteile an der Gesamtdauer
  const float P_FILL  = 0.35f;  // von außen nach innen / Auffüllen
  const float P_CHASE = 0.35f;  // Lauflicht
  const float P_GLOW  = 0.15f;  // alle hell
  // Rest = Fade-out

  while (true) {
    unsigned long age = millis() - t0;
    if (age >= dauer_ms) break;
    float t = (float)age / (float)dauer_ms;  // 0…1

    if (t < P_FILL) {
      // Auffüllen: LEDs nacheinander in Cyan/Blau
      float p = t / P_FILL;
      int an = (int)(p * (LED_ANZAHL + 1));
      led_strip.clear();
      for (int i = 0; i < LED_ANZAHL; i++) {
        if (i < an) {
          // Verlauf Blau → Cyan
          uint8_t g = (uint8_t)(40 + i * 25);
          uint8_t b = 220;
          led_pixel_setzen(i, 10, g, b);
        }
      }
      led_zeigen();
    } else if (t < P_FILL + P_CHASE) {
      // Chase mit weichem Schweif
      float p = (t - P_FILL) / P_CHASE;
      int pos = (int)(p * (LED_ANZAHL * 3));  // mehrfach durchlaufen
      pos %= LED_ANZAHL;
      led_strip.clear();
      for (int i = 0; i < LED_ANZAHL; i++) {
        int d = i - pos;
        if (d < 0) d += LED_ANZAHL;
        if (d == 0) {
          led_pixel_setzen(i, 80, 200, 255);
        } else if (d == 1) {
          led_pixel_setzen(i, 20, 80, 160);
        } else if (d == 2) {
          led_pixel_setzen(i, 5, 20, 50);
        }
      }
      led_zeigen();
    } else if (t < P_FILL + P_CHASE + P_GLOW) {
      // kurzes warmes Weiß/Gold
      float p = (t - P_FILL - P_CHASE) / P_GLOW;
      float f = (p < 0.5f) ? (p * 2.0f) : (2.0f - p * 2.0f);
      uint8_t v = (uint8_t)(40 + f * 180);
      led_alle_setzen(v, (uint8_t)(v * 0.85f), (uint8_t)(v * 0.45f), (uint8_t)(v * 0.15f));
    } else {
      // sanft ausblenden
      float p = (t - P_FILL - P_CHASE - P_GLOW) / (1.0f - P_FILL - P_CHASE - P_GLOW);
      if (p > 1.0f) p = 1.0f;
      float f = 1.0f - p;
      uint8_t v = (uint8_t)(f * 120);
      led_alle_setzen((uint8_t)(v * 0.3f), (uint8_t)(v * 0.5f), v, 0);
    }

    delay(25);
  }

  led_strip.setBrightness(bri_alt);
  led_fx_typ = LED_FX_NONE;
  led_aktualisieren();
}

// ----------------------------------------------------------------------------
//  Aktuellen Modus auf die LEDs anwenden
// ----------------------------------------------------------------------------
void led_aktualisieren() {
  if (!led_init_ok) return;
  if (led_im_test && millis() < led_test_ende) return;  // Sequenz-Test
  if (led_im_test && led_einzeln_test_idx >= 0 && millis() < led_einzeln_test_ende) return;
  if (led_im_test && led_einzeln_test_idx >= 0 && millis() >= led_einzeln_test_ende) {
    led_im_test = false;
    led_einzeln_test_idx = -1;
  }

  led_im_test = false;
  led_helligkeit_anwenden();

  if (!led_aktiv) {
    led_fx_typ = LED_FX_NONE;
    led_alle_aus();
    return;
  }

  // Event-Effekt hat Vorrang vor Ambient/Status
  if (led_fx_zeichnen()) return;

  if (led_ambient) {
    if (led_ambient_gradient >= 1 && led_ambient_gradient <= 3) {
      led_gradient_setzen();
      return;
    }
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

// Einzel-LED testen (Index 0..5), kurz leuchten lassen
void led_test_einzeln(int idx) {
  if (!led_init_ok) return;
  if (idx < 0 || idx >= LED_ANZAHL) return;
  led_im_test = true;
  led_einzeln_test_idx = idx;
  led_einzeln_test_ende = millis() + 1200;
  led_helligkeit_anwenden();
  led_strip.clear();
  // Funktionsfarben analog Status
  uint8_t r=255,g=255,b=255,w=0;
  if (idx == LED_ADR_WLAN) { r=0; g=220; b=40; }
  else if (idx == LED_ADR_BT) { r=40; g=100; b=255; }
  else if (idx == LED_ADR_SD) { r=0; g=200; b=180; }
  else if (idx == LED_ADR_AKKU) { r=255; g=180; b=0; }
  else if (idx == LED_ADR_OTA) { r=180; g=80; b=255; }
  else { r=220; g=220; b=220; w=40; }
  led_strip.setPixelColor(idx, led_farbe(r, g, b, w));
  led_strip.show();
}

static void led_gradient_setzen() {
  // 3 Verlaeufe ueber die 6 LEDs, Phase aus Zeit
  unsigned long t = millis() / 30;
  for (int i = 0; i < LED_ANZAHL; i++) {
    float pos = (float)i / (float)(LED_ANZAHL - 1);
    float phase = pos + (t % 200) / 200.0f;
    if (phase > 1.0f) phase -= 1.0f;
    uint8_t r=0,g=0,b=0,w=0;
    if (led_ambient_gradient == 1) {
      // Regenbogen
      float h = phase * 6.0f;
      int hi = (int)h;
      float f = h - hi;
      float q = 1.0f - f;
      switch (hi % 6) {
        case 0: r=255; g=(uint8_t)(f*255); b=0; break;
        case 1: r=(uint8_t)(q*255); g=255; b=0; break;
        case 2: r=0; g=255; b=(uint8_t)(f*255); break;
        case 3: r=0; g=(uint8_t)(q*255); b=255; break;
        case 4: r=(uint8_t)(f*255); g=0; b=255; break;
        default: r=255; g=0; b=(uint8_t)(q*255); break;
      }
    } else if (led_ambient_gradient == 2) {
      // Sonnenuntergang: Orange -> Rot -> Violett
      if (phase < 0.5f) {
        float u = phase * 2.0f;
        r = 255; g = (uint8_t)(140 - u * 100); b = (uint8_t)(u * 40);
      } else {
        float u = (phase - 0.5f) * 2.0f;
        r = (uint8_t)(255 - u * 80); g = (uint8_t)(40 - u * 40); b = (uint8_t)(40 + u * 160);
      }
    } else {
      // Ozean: Cyan -> Blau -> Tuerkis
      if (phase < 0.5f) {
        float u = phase * 2.0f;
        r = 0; g = (uint8_t)(180 + u * 40); b = (uint8_t)(200 - u * 40);
      } else {
        float u = (phase - 0.5f) * 2.0f;
        r = 0; g = (uint8_t)(220 - u * 100); b = (uint8_t)(160 + u * 80);
      }
    }
    led_strip.setPixelColor(i, led_farbe(r, g, b, w));
  }
  led_strip.show();
}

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
  } else if (key == "led_grad") {
    led_ambient_gradient = (uint8_t)constrain(val.toInt(), 0, 3);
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
  f.print("led_grad=");    f.println(led_ambient_gradient);
}

// ----------------------------------------------------------------------------
//  EINSTELLUNGEN → LED  (UI mit Registerkarten)
// ----------------------------------------------------------------------------
// Tab 0 = Steuerung/Test, Tab 1 = Ambient (Farben + Animation)
// Button-IDs:
//   100/101 = Tabs
//   1/2 Aktiv, 3/4 Ambient, 5/6 Status, 7 Test
//   10/11 Helligkeit
//   40/41/42 Animation (nicht 30– – kollidiert mit Farb-IDs 20…35)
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

    // Einzel-LED-Test (benannt nach Funktion)
    y += 30;
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("LED testen", SCREEN_W / 2, y, 1);
    y += 14;
    const char* led_namen[] = { "WLAN", "BT", "SD", "Akku", "OTA", "Allg" };
    int ew = 48, eh = 22, eg = 4;
    int total_ew = 6 * ew + 5 * eg;
    int ex0 = (SCREEN_W - total_ew) / 2;
    for (int i = 0; i < 6; i++) {
      int ex = ex0 + i * (ew + eg);
      tft.fillRoundRect(ex, y, ew, eh, 4, FARBE_EINST_BTN);
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(FARBE_TEXT, FARBE_EINST_BTN);
      tft.drawString(led_namen[i], ex + ew / 2, y + eh / 2, 1);
      einst_btn_add(ex, y, ew, eh, 50 + i);  // 50..55
    }
    y += eh + 8;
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
      einst_btn_add(ax, y, aw, ah, 40 + a);  // 40/41/42 – nicht 30 (Farb-IDs!)
      ax += aw + 10;
    }

    // Farbverlaeufe
    y += ah + 10;
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(tft.color565(180, 190, 200), FARBE_HINTERGRUND);
    tft.drawString("Farbverlauf", SCREEN_W / 2, y, 1);
    y += 14;
    const char* grad_namen[] = { "Regenbg.", "Sonne", "Ozean" };
    int gw = 90, gh = 26;
    int total_gw = 3 * gw + 2 * 8;
    int gx = (SCREEN_W - total_gw) / 2;
    for (int g = 0; g < 3; g++) {
      bool akt = (led_ambient_gradient == (g + 1));
      uint16_t bg = akt ? FARBE_EINST_BTN_AKTIV : FARBE_EINST_BTN;
      tft.fillRoundRect(gx, y, gw, gh, 6, bg);
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(FARBE_TEXT, bg);
      tft.drawString(grad_namen[g], gx + gw / 2, y + gh / 2, 1);
      einst_btn_add(gx, y, gw, gh, 60 + g);  // 60/61/62
      gx += gw + 8;
    }
    y += gh + 6;
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(tft.color565(140, 150, 160), FARBE_HINTERGRUND);
    if (led_ambient_gradient > 0) {
      tft.drawString("Verlauf aktiv (nochmal = aus)", SCREEN_W / 2, y, 1);
    } else {
      const char* an = (led_ambient_anim == 1) ? "Atem" : (led_ambient_anim == 2) ? "Lauf" : "Fest";
      char anim_hinweis[44];
      snprintf(anim_hinweis, sizeof(anim_hinweis), "%s%s", an, led_ambient ? " · Ambient an" : " · Ambient wird aktiviert");
      tft.drawString(anim_hinweis, SCREEN_W / 2, y, 1);
    }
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
  } else if (id >= 50 && id <= 55) {
    led_test_einzeln(id - 50);
    return;
  } else if (id == 10) {
    if (led_helligkeit >= 15) { led_helligkeit -= 15; geaendert = true; }
    else if (led_helligkeit > 0) { led_helligkeit = 0; geaendert = true; }
  } else if (id == 11) {
    if (led_helligkeit <= 240) { led_helligkeit += 15; geaendert = true; }
    else if (led_helligkeit < 255) { led_helligkeit = 255; geaendert = true; }
  } else if (id >= 20 && id < 20 + LED_FARBEN_ANZ) {
    int fi = id - 20;
    if (fi != led_farb_index || led_ambient_gradient != 0) {
      led_farb_index = fi;
      led_ambient_r = LED_FARBEN[fi].r;
      led_ambient_g = LED_FARBEN[fi].g;
      led_ambient_b = LED_FARBEN[fi].b;
      led_ambient_w = LED_FARBEN[fi].w;
      led_ambient_gradient = 0;
      if (!led_ambient) led_ambient = true;
      geaendert = true;
    }
  } else if (id >= 40 && id <= 42) {
    // Animation wählen (IDs 40–42, getrennt von Farb-IDs 20–35)
    uint8_t a = (uint8_t)(id - 40);
    led_ambient_anim = a;
    led_ambient_gradient = 0;  // Verlauf aus wenn klassische Anim
    if (!led_ambient) led_ambient = true;
    geaendert = true;
  } else if (id >= 60 && id <= 62) {
    uint8_t g = (uint8_t)(id - 59);  // 1..3
    if (led_ambient_gradient == g) led_ambient_gradient = 0;
    else led_ambient_gradient = g;
    if (led_ambient_gradient > 0) {
      led_ambient = true;
      led_ambient_anim = 0;
    }
    geaendert = true;
  }

  if (geaendert) {
    config_speichern();
    led_aktualisieren();
    wled_ambient_sync();  // sync ausgewählte WLEDs (falls Modul geladen)
    bildschirm_komplett_neu_zeichnen();
  }
}
