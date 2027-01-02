#pragma GCC optimize ("Os")
// ============================================================================
//  ESP32 TFT HAUPTPROGRAMM - GRUNDGERUEST (VERKNUEPFT MIT ALLEN SEITEN)
//  Kopfleiste + Hauptmenü + Standby (Uhr/Wetter/3Tage/Temp) + Bootscreen + Touch
//  Bibliotheken: TFT_eSPI, XPT2046_Touchscreen, SPI, WiFi, FS, SD,
//                ArduinoOTA, WebServer, ESPmDNS, Update
//  Zeitquelle: NTP ueber WLAN
//
//  NETZWERK (siehe esp32-tft-netzwerk.ino):
//  - ArduinoOTA  -> Update aus der Arduino-IDE (Netzwerk-Port)
//  - Web-OTA     -> http://<ip>/update  oder  http://esp32-tft.local/update
//  - SD-Zugriff  -> http://<ip>/sd       Dateien anzeigen + Download
//
//  PIN-BELEGUNG: siehe esp32-tft-pins.ino (zentrale Stelle aller GPIOs)
//  Touch / SD / LED / Feedback / Akku sind dort definiert.
// ============================================================================

#include <TFT_eSPI.h>
#include <SPI.h>
#include <WiFi.h>
#include <time.h>
#include <XPT2046_Touchscreen.h>
#include "FS.h"
#include "SD.h"
#include "secrets.h"
#include "esp32-tft-thermostat.h"
// PNGdec nur optional in esp32-tft-boot.ino (USE_BOOT_PNG) – spart Flash

// Fallback-Pins falls pins.ino noch nicht geladen (Arduino-Reihenfolge)
#ifndef TOUCH_CS_PIN
#define TOUCH_CS_PIN   27
#endif
#ifndef SD_CS_PIN
#define SD_CS_PIN      14
#endif
#ifndef AKKU_ADC_PIN
#define AKKU_ADC_PIN   35
#endif
#ifndef AKKU_MV_LEER
#define AKKU_MV_LEER   3000
#endif
#ifndef AKKU_MV_VOLL
#define AKKU_MV_VOLL   4200
#endif

TFT_eSPI tft = TFT_eSPI();

// ----------------------------------------------------------------------------
//  TOUCH-CONTROLLER EINRICHTEN
// ----------------------------------------------------------------------------
XPT2046_Touchscreen touchscreen(TOUCH_CS_PIN);

// Rohe Touch-Rueckgabewerte des XPT2046 liegen typischerweise zwischen circa
// 200 und 3900. Diese Werte ggf. anhand des seriellen Monitors feinjustieren,
// falls die Touch-Position nicht genau zum Angezeigten passt.
// Touch-Rohkalibrierung (laufzeitveraenderbar unter Einstellungen → Touch)
int TOUCH_ROH_X_MIN = 200;
int TOUCH_ROH_X_MAX = 3900;
int TOUCH_ROH_Y_MIN = 200;
int TOUCH_ROH_Y_MAX = 3900;

// Letzte Rohwerte (fuer Kalibrierung)
int touch_roh_x = 0;
int touch_roh_y = 0;

// ============================================================================
//  EINSTELLUNGSBEREICH - HIER SPAETER EIGENE WERTE EINTRAGEN
// ============================================================================

// WLAN kommt aus secrets.h – hier nur NTP
const char* NTP_SERVER = "pool.ntp.org";
const char* ZEITZONE   = "CET-1CEST,M3.5.0,M10.5.0/3";

// ---------- Bildschirmgroesse (Querformat) ----------
#define SCREEN_W 320
#define SCREEN_H 240

// ---------- Touch Kalibrierung ----------
uint16_t calData[5] = { 275, 3620, 264, 3532, 1 };

#define HEADER_HOEHE 22

// Standby-Timeout in Minuten (0 = aus). Aenderbar unter Einstellungen.
int standby_minuten = 10;

// Bildschirm-Rotation: 1 = normal (Querformat), 3 = 180° gedreht.
// Standard ab V1.9: 180° (3). Aenderbar unter Einstellungen → Display.
int bildschirm_rotation = 3;

// Bootscreen anzeigen? (Aenderbar unter Einstellungen → Boot)
bool boot_screen_aktiv = true;
// Web-OTA (/update) zur Laufzeit ein/ausschaltbar (Settings + Config)
bool ota_web_aktiv = true;
// Boot-Logo: Mode/Index in esp32-tft-boot.ino (boot_mode, boot_idx)

// Firmware-Version (Anzeige auf Info-Seite)
// V2.7: Spiel Turino (esp32-tft-farm.ino), V2.6 bleibt unveraendert im alten Ordner
#define FIRMWARE_VERSION "V3.2"

// ---------- Akku-Messung (GPIO siehe esp32-tft-pins.ino) ----------
// Pin idealerweise über Spannungsteiler 2:1 an Batterie-Plus.
// OHNE Teiler: Li-Ion 4.2 V am ADC kann den ESP32 beschädigen!
int     status_akku_prozent = 100; // 0…100
// status_akku: 0=leer, 1=1/4, 2=1/2, 3=3/4, 4=voll (Anzeige)

// ============================================================================
//  FARBEN (RGB565 - ueber TFT_eSPI Makro erzeugt)
// ============================================================================

#define FARBE_HINTERGRUND   tft.color565(28, 36, 48)
#define FARBE_HEADER        tft.color565(22, 28, 38)
#define FARBE_TEXT          tft.color565(240, 244, 250)
#define FARBE_RAHMEN        tft.color565(55, 68, 85)
#define FARBE_RAHMEN_AKTIV  tft.color565(120, 190, 255)

// Design 1 Soft Dark: einheitliche Kacheln, Farbe steckt in den Icons
#define FARBE_KACHEL            tft.color565(48, 58, 72)
#define FARBE_MENU_TEMPERATUREN FARBE_KACHEL
#define FARBE_MENU_WETTER       FARBE_KACHEL
#define FARBE_MENU_SPIELE       FARBE_KACHEL
#define FARBE_MENU_SCHALTER     FARBE_KACHEL
#define FARBE_MENU_EINSTELLUNGEN FARBE_KACHEL
#define FARBE_MENU_PROGRAMME    FARBE_KACHEL

// ============================================================================
//  SPIEL-KENNUNGEN
//  Zentral hier definiert, damit sie beim Zusammenbau durch die Arduino-IDE
//  (Reihenfolge: Hauptdatei zuerst, dann alphabetisch) bereits bekannt sind,
//  bevor esp32-tft-spiele.ino und die einzelnen Spiele-Dateien sie benutzen.
//  -1 = kein Spiel aktiv (wir sind auf der Uebersichtsseite)
// ============================================================================
#define SPIEL_KEINS        -1
#define SPIEL_SNAKE          0
#define SPIEL_PIPE_MANIA     1
#define SPIEL_TYCOON         2
#define SPIEL_SUDOKU         3
#define SPIEL_MEMORY         4
#define SPIEL_VIER_GEWINNT   5
#define SPIEL_AIR_HOCKEY     6
#define SPIEL_TETRIS         7
#define SPIEL_BREAKOUT       8
#define SPIEL_TICTACTOE      9
#define SPIEL_TURINO        10

int spiel_aktiv = SPIEL_KEINS;

// Tetris-Typen hier im Hauptfile, damit Arduino-Prototypen sie kennen
// (Arduino generiert Funktionsprototypen vor den Struct-Definitionen in anderen .ino)
struct TetrisStein {
  int art;
  int x, y;
  int rot;
};
struct TetrisHS {
  int punkte;
  char datum[18];
};

// Temp-Kalibrierung: Prototypen hier, damit Arduino sie vor
// esp32-tft-einstellungen.ino kennt (alphabetische Dateireihenfolge).
float temp_offset_lesen(int idx);
void temp_offset_aendern(int idx, float delta);
void temp_offset_speichern();
void temp_offset_laden();
void config_laden();
bool sd_mount_nur();
void sd_bus_sichern();
void sd_bus_freigeben();
void grafik_cache_leeren();
void wetter_nachladen_pruefen();
// Magenta-Matte auch bei kleinen Farbabweichungen in 24-Bit-Icons erkennen.
static inline bool icon_chroma_pixel(uint8_t r, uint8_t g, uint8_t b) {
  return r >= 230 && b >= 230 && g <= 80 && abs((int)r - (int)b) <= 35;
}
bool icon_bmp_zeichnen(const char* name, int cx, int cy);
bool grafik_zeichnen(const char* pfad, int cx, int cy, int ziel_w, int ziel_h);
bool grafik_symbol_zeichnen(const char* name, int cx, int cy, int w, int h);
bool ui_kachel_bmp_zeichnen(int theme, int x, int y, int w, int h);
bool ui_startleiste_bmp_zeichnen(int theme);
bool ui_hintergrund_bmp_zeichnen();
bool ui_hintergrund_soll_anzeigen();
void ui_inhalt_hintergrund_zeichnen();
bool ui_rahmen_zeichnen(const char* pfad, int x0, int y0, int w, int h);
void lampe_anzeigen();
void menu_kachel_name_zeichnen(const char* name, int x, int y, int w, int h);
void config_speichern();

// ============================================================================
//  PROGRAMM-KENNUNGEN (Untermenue "Programme", view_index == 6)
// ============================================================================
#define PROG_KEINS      -1
#define PROG_PAINT       0
#define PROG_RECHNER     1
#define PROG_STOPPUHR    2
#define PROG_TIMER       3
#define PROG_DATEIEN     4
#define PROG_WUERFEL     5
#define PROG_LAMPE       6
#define PROG_INFO        7
#define PROG_NETZWERK    8
#define PROG_SD          9
#define PROG_WLED       10

int prog_aktiv = PROG_KEINS;

// ----------------------------------------------------------------------------
//  EINSTELLUNGS-KENNUNGEN (Untermenue "Einstellungen", view_index == 7)
// ----------------------------------------------------------------------------
#define EINST_KEINS       -1
#define EINST_STANDBY      0
#define EINST_UHRZEIT      1
#define EINST_TOUCH        2
#define EINST_HIGHSCORES   3
#define EINST_DISPLAY      4
#define EINST_TEMP         5
#define EINST_BOOT         6
#define EINST_LED          7
#define EINST_FEEDBACK     8
#define EINST_SD           9
#define EINST_OTA         10
#define EINST_THEMES      11

int einst_aktiv = EINST_KEINS;
// Farbthema: 0=dark, 1=silber, 2=blau, 3=neon_gruen, 4=neon_violett_cyan
int ui_theme = 0;
bool ui_themes_aktiv = true;
bool ui_statusleiste_theme_aktiv = true;
bool ui_kacheln_theme_aktiv = true;
bool ui_hintergrund_aktiv = true;
bool header_theme_geladen = false;
int einstellungen_seite = 0;
// Wenn SD-Seite (view 5) aus Einstellungen geöffnet wurde → Home zurück dorthin
int sd_parent_view = 0;

// LED-Prototypen (esp32-tft-led.ino)
void led_init();
void led_aktualisieren();
void led_status_zeichnen();
void led_config_anwenden(const String& key, const String& val);
void led_config_schreiben(File& f);
void led_fx_success();
void led_fx_fail();
void led_fx_win();
void led_fx_levelup();
void led_fx_flash(uint8_t r, uint8_t g, uint8_t b, unsigned long ms);
void led_fx_dice(int augen_summe);
void led_fx_paint565(uint16_t c);
void led_boot_animation(unsigned long dauer_ms);
void wled_ambient_sync();
void wled_laden();
void wled_starten();
void wled_zeichnen();
void wled_touch_behandeln();
void boot_logos_scannen();
const char* boot_logo_name(int idx);
extern int boot_mode;
extern int boot_idx;
extern int boot_logos_anzahl;
void einst_led_zeichnen();
void einst_led_touch_behandeln();
void einst_ota_zeichnen();
void einst_ota_touch_behandeln();
void einst_themes_zeichnen();
void einst_themes_touch_behandeln();

// Feedback-Prototypen (esp32-tft-feedback.ino)
void feedback_init();
void vibe_kurz();
void vibe_lang();
void vibe_doppelt_kurz();
void buzzer_kurz();
void buzzer_lang();
void feedback_akku_warn_25();
void feedback_akku_warn_reset();
void feedback_config_anwenden(const String& key, const String& val);
void feedback_config_schreiben(File& f);
void einst_feedback_zeichnen();
void einst_feedback_touch_behandeln();

// Akku
void akku_aktualisieren();

// ============================================================================
//  SD-TESTSTAND (von esp32-tft-sd.ino und esp32-tft-dateien.ino genutzt)
//  Hier im Hauptfile, weil die Arduino-IDE Dateien alphabetisch anhaengt
//  und dateien.ino sonst vor der Struktur-Definition kaeme.
// ============================================================================
#define SD_MAX_DATEIEN 6

struct SdDateiInfo {
  char name[24];
  uint32_t groesse;
  bool ist_ordner;
};

struct SdTestStand {
  bool mount_ok;
  bool write_ok;
  bool read_ok;
  uint8_t kartentyp;
  uint64_t groesse_bytes;
  uint64_t benutzt_bytes;
  uint32_t spi_hz;
  char meldung[96];
  int dateianzahl;
  SdDateiInfo dateien[SD_MAX_DATEIEN];
};

SdTestStand sd_stand;

// ============================================================================
//  GLOBALE ZUSTANDSVARIABLEN
// ============================================================================

int view_index = 0;

unsigned long letzte_touch_zeit = 0;
bool standby_aktiv = false;
// Die Lampe bleibt auch beim Wechsel der Ansicht eingeschaltet.
bool lampe_led_an = false;
int standby_unteransicht = 0;
unsigned long standby_letzter_wechsel = 0;
#define STANDBY_WECHSEL_INTERVALL 20000

int touch_x = 0;
int touch_y = 0;
bool touch_gerade_gedrueckt = false;
bool touch_wurde_losgelassen = true;

int blink_kachel_index = -1;
unsigned long blink_start_zeit = 0;
#define BLINK_DAUER_MS 200

// ============================================================================
//  STRUKTUR FUER EINE HAUPTMENUE-KACHEL
// ============================================================================
struct MenuKachel {
  int x, y, breite, hoehe;
  uint16_t farbe;
  const char* name;
  int ziel_view;
};

MenuKachel hauptmenu_kacheln[7];

// ============================================================================
//  SETUP
// ============================================================================
void setup() {
  Serial.begin(115200);

  // CS-Leitungen inaktiv (HIGH), bevor irgendwer den SPI-Bus anfasst.
  // GPIO14 hat beim Boot einen Pulldown - ohne das wuerde der SD-Slot
  // waehrend tft.init() mitselektiert.
  pinMode(TOUCH_CS_PIN, OUTPUT);
  digitalWrite(TOUCH_CS_PIN, HIGH);
  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH);
#ifdef TFT_CS
  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
#endif

  tft.init();
  tft.setRotation(bildschirm_rotation);
  tft.fillScreen(tft.color565(8, 16, 32));

  // Touch-Controller einrichten. Er teilt sich SCK/MOSI/MISO mit dem Display,
  // braucht aber ein eigenes CS-Pin (siehe TOUCH_CS_PIN oben).
  touchscreen.begin();
  touchscreen.setRotation(bildschirm_rotation);

  // SD: Power-On stabilisieren, dann NUR mounten (kein Schreibtest beim Boot)
  delay(600);
  sd_bus_sichern();
  delay(50);
  sd_mount_nur();
  if (!sd_stand.mount_ok) {
    delay(400);
    sd_mount_nur();
  }
  if (!sd_stand.mount_ok) {
    delay(500);
    sd_mount_nur();
  }
  // Config / Offsets / WLED erst nach stabilem Mount
  config_laden();
  temp_offset_laden();
  wled_laden();
  // Rotation aus Config anwenden
  tft.setRotation(bildschirm_rotation);
  touchscreen.setRotation(bildschirm_rotation);

  // LED-Streifen (SK6812 RGBW – Pin in esp32-tft-pins.ino)
  led_init();

  // Vibration + Buzzer (Pins in esp32-tft-pins.ino / feedback.ino)
  feedback_init();

  // Erste Akku-Messung
  analogSetPinAttenuation(AKKU_ADC_PIN, ADC_11db);
  akku_aktualisieren();

  // Bootscreen nur wenn aktiviert (SD sollte jetzt gemountet sein)
  if (boot_screen_aktiv) {
    boot_screen_zeigen();
  }

  // Layouts (kein Display noetig)
  hauptmenu_layout_aufbauen();
  temperaturseite_layout_aufbauen();
  spieleseite_layout_aufbauen();
  schalterseite_layout_aufbauen();
  sdseite_layout_aufbauen();
  programme_layout_aufbauen();

  // WLAN + NTP + Wetter (kann einige Sekunden dauern)
  wlan_und_zeit_einrichten();
  wetterwerte_aktualisieren();
  wettervorschau_aktualisieren();

  // OTA + SD-Webserver starten (nur wenn WLAN steht)
  netzwerk_dienste_einrichten();

  letzte_touch_zeit = millis();
  standby_letzter_wechsel = millis();

  bildschirm_komplett_neu_zeichnen();
}

// ============================================================================
//  WLAN VERBINDEN UND NTP-ZEIT HOLEN
// ============================================================================
void wlan_und_zeit_einrichten() {
  WiFi.begin(WLAN_SSID, WLAN_PASSWORT);

  unsigned long start_versuch = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start_versuch < 15000) {
    delay(300);
  }

  if (WiFi.status() == WL_CONNECTED) {
    configTzTime(ZEITZONE, NTP_SERVER);
    struct tm zeitinfo;
    int versuche = 0;
    while (!getLocalTime(&zeitinfo) && versuche < 20) {
      delay(300);
      versuche++;
    }
  }
}
// ============================================================================
//  HAUPTMENUE LAYOUT AUFBAUEN
// ============================================================================
void hauptmenu_layout_aufbauen() {
  // Einheitliche 68x78-Kacheln wie auf Spiele- und Programmeseiten.
  int tile_w = 68;
  int tile_h = 78;
  int gap_x = 8;
  int gap_y = 8;
  int start_x = (SCREEN_W - (tile_w * 4 + gap_x * 3)) / 2;
  int start_y = HEADER_HOEHE + (SCREEN_H - HEADER_HOEHE - (tile_h * 2 + gap_y)) / 2;

  const int step = tile_w + gap_x;
  hauptmenu_kacheln[0] = { start_x, start_y, tile_w, tile_h, FARBE_MENU_TEMPERATUREN, "Temperaturen", 1 };
  hauptmenu_kacheln[1] = { start_x + step, start_y, tile_w, tile_h, FARBE_MENU_WETTER, "Wetter", 2 };
  hauptmenu_kacheln[2] = { start_x + step * 2, start_y, tile_w, tile_h, FARBE_MENU_SPIELE, "Spiele", 3 };
  hauptmenu_kacheln[3] = { start_x + step * 3, start_y, tile_w, tile_h, FARBE_MENU_SCHALTER, "Schalter", 4 };
  int y2 = start_y + tile_h + gap_y;
  int bottom_x = start_x + step / 2;
  hauptmenu_kacheln[4] = { bottom_x, y2, tile_w, tile_h, FARBE_MENU_EINSTELLUNGEN, "Einstellungen", 7 };
  hauptmenu_kacheln[5] = { bottom_x + step, y2, tile_w, tile_h, FARBE_MENU_PROGRAMME, "Programme", 6 };
  hauptmenu_kacheln[6] = { bottom_x + step * 2, y2, tile_w, tile_h, FARBE_KACHEL, "Thermostat", 8 };
}

// ============================================================================
//  HAUPTSCHLEIFE
// ============================================================================
void loop() {
  // OTA + Webserver bedienen (nicht blockierend)
  netzwerk_dienste_tick();

  touch_abfragen();

  unsigned long jetzt = millis();
  // standby_minuten == 0 → Standby deaktiviert
  if (standby_minuten > 0 && !lampe_led_an) {
    unsigned long standby_grenze_ms = (unsigned long)standby_minuten * 60UL * 1000UL;
    if (!standby_aktiv && (jetzt - letzte_touch_zeit > standby_grenze_ms)) {
      standby_aktiv = true;
      standby_unteransicht = 0;
      standby_letzter_wechsel = jetzt;
      bildschirm_komplett_neu_zeichnen();
    }
  }

  if (standby_aktiv) {
    if (jetzt - standby_letzter_wechsel > STANDBY_WECHSEL_INTERVALL) {
      standby_unteransicht = (standby_unteransicht + 1) % 4;
      standby_letzter_wechsel = jetzt;
      bildschirm_komplett_neu_zeichnen();
    }
  }

  if (blink_kachel_index != -1 && (jetzt - blink_start_zeit > BLINK_DAUER_MS)) {
    blink_kachel_index = -1;
    bool auf_uebersicht = (view_index == 0) ||
      (view_index == 3 && spiel_aktiv == SPIEL_KEINS) ||
      (view_index == 6 && prog_aktiv == PROG_KEINS) ||
      (view_index == 7 && einst_aktiv == EINST_KEINS);
    if (auf_uebersicht) {
      bildschirm_komplett_neu_zeichnen();
    }
  }

  if (view_index == 1 && !standby_aktiv) {
    temperaturseite_periodisch_aktualisieren();
  }
  wetter_nachladen_pruefen();
  if (view_index == 2 && !standby_aktiv) {
    wetterseite_periodisch_aktualisieren();
  }

  header_uhrzeit_aktualisieren();
  standby_uhr_aktualisieren();

  if (!standby_aktiv && view_index == 3 && spiel_aktiv != SPIEL_KEINS) {
    if (spiel_aktiv == SPIEL_SNAKE) {
      snake_schritt_ausfuehren();
    } else if (spiel_aktiv == SPIEL_PIPE_MANIA) {
      rohr_bauphase_pruefen();
      rohr_fliessphase_ausfuehren();
    } else if (spiel_aktiv == SPIEL_TYCOON) {
      tycoon_verkauf_tick_ausfuehren();
    } else if (spiel_aktiv == SPIEL_MEMORY) {
      memory_tick_ausfuehren();
    } else if (spiel_aktiv == SPIEL_AIR_HOCKEY) {
      hockey_tick_ausfuehren();
    } else if (spiel_aktiv == SPIEL_TETRIS) {
      tetris_tick_ausfuehren();
    } else if (spiel_aktiv == SPIEL_BREAKOUT) {
      breakout_tick_ausfuehren();
    } else if (spiel_aktiv == SPIEL_TICTACTOE) {
      tictactoe_tick_ausfuehren();
    } else if (spiel_aktiv == SPIEL_TURINO) {
      turino_tick_ausfuehren();
    }
  }

  if (!standby_aktiv && view_index == 4) {
    schalterseite_blink_zuruecksetzen();
  }

  if (!standby_aktiv && view_index == 8) {
    thermostat_loop_tick();
  }

  if (!standby_aktiv && view_index == 6 && prog_aktiv != PROG_KEINS) {
    if (prog_aktiv == PROG_STOPPUHR) {
      stoppuhr_tick_ausfuehren();
    } else if (prog_aktiv == PROG_TIMER) {
      timer_tick_ausfuehren();
    } else if (prog_aktiv == PROG_WUERFEL) {
      wuerfel_tick_ausfuehren();
    }
  }

  if (view_index == 6 && prog_aktiv == PROG_PAINT) {
    delay(12);
  } else {
    delay(30);
  }
}

// ============================================================================
//  TOUCH ABFRAGEN
//  Liest den XPT2046 aus, rechnet die rohen Werte auf Bildschirmkoordinaten
//  um (inklusive Drehung, passend zu tft.setRotation(1)) und leitet die
//  Beruehrung an die jeweils aktive Seite weiter.
// ============================================================================
void touch_abfragen() {
  if (!touchscreen.touched()) {
    if (view_index == 6 && prog_aktiv == PROG_PAINT) {
      paint_strich_ende();
    }
    touch_gerade_gedrueckt = false;
    touch_wurde_losgelassen = true;
    return;
  }

  // Sonderfall Air Hockey: der Schlaeger soll dem Finger folgen, solange er
  // gehalten wird - dafuer NICHT auf die uebliche Einzelklick-Entprellung
  // warten, sondern bei jeder Beruehrung sofort reagieren
  if (view_index == 3 && spiel_aktiv == SPIEL_AIR_HOCKEY) {
    TS_Point hockey_punkt = touchscreen.getPoint();
    touch_x = map(hockey_punkt.x, TOUCH_ROH_X_MIN, TOUCH_ROH_X_MAX, 0, SCREEN_W);
    touch_y = map(hockey_punkt.y, TOUCH_ROH_Y_MIN, TOUCH_ROH_Y_MAX, 0, SCREEN_H);
    touch_x = constrain(touch_x, 0, SCREEN_W - 1);
    touch_y = constrain(touch_y, 0, SCREEN_H - 1);
    letzte_touch_zeit = millis();

    if (touch_y >= 0 && touch_y <= HEADER_HOEHE &&
        touch_x >= SCREEN_W - 60 && touch_x <= SCREEN_W - 30) {
      if (!touch_wurde_losgelassen) return;
      touch_wurde_losgelassen = false;
      hockey_spiel_verlassen();
      spiel_aktiv = SPIEL_KEINS;
      view_index = 0;
      bildschirm_komplett_neu_zeichnen();
      return;
    }

    hockey_touch_halten();
    return;
  }

  // Breakout: Schlaeger folgt dem Finger waehrend des Spiels (halten)
  if (view_index == 3 && spiel_aktiv == SPIEL_BREAKOUT) {
    TS_Point bo_punkt = touchscreen.getPoint();
    touch_x = map(bo_punkt.x, TOUCH_ROH_X_MIN, TOUCH_ROH_X_MAX, 0, SCREEN_W);
    touch_y = map(bo_punkt.y, TOUCH_ROH_Y_MIN, TOUCH_ROH_Y_MAX, 0, SCREEN_H);
    touch_x = constrain(touch_x, 0, SCREEN_W - 1);
    touch_y = constrain(touch_y, 0, SCREEN_H - 1);
    letzte_touch_zeit = millis();

    // Home-Button (rechts oben)
    if (touch_y >= 0 && touch_y <= HEADER_HOEHE &&
        touch_x >= SCREEN_W - 36 && touch_x <= SCREEN_W - 2) {
      if (!touch_wurde_losgelassen) return;
      touch_wurde_losgelassen = false;
      breakout_spiel_verlassen();
      spiel_aktiv = SPIEL_KEINS;
      view_index = 0;
      bildschirm_komplett_neu_zeichnen();
      return;
    }

    breakout_touch_halten();
    return;
  }

  // Paint: Strich folgen, solange der Finger gehalten wird
  if (view_index == 6 && prog_aktiv == PROG_PAINT) {
    TS_Point paint_punkt = touchscreen.getPoint();
    touch_x = map(paint_punkt.x, TOUCH_ROH_X_MIN, TOUCH_ROH_X_MAX, 0, SCREEN_W);
    touch_y = map(paint_punkt.y, TOUCH_ROH_Y_MIN, TOUCH_ROH_Y_MAX, 0, SCREEN_H);
    touch_x = constrain(touch_x, 0, SCREEN_W - 1);
    touch_y = constrain(touch_y, 0, SCREEN_H - 1);
    letzte_touch_zeit = millis();

    if (touch_y >= 0 && touch_y <= HEADER_HOEHE &&
        touch_x >= SCREEN_W - 60 && touch_x <= SCREEN_W - 30) {
      if (!touch_wurde_losgelassen) return;
      touch_wurde_losgelassen = false;
      paint_verlassen();
      prog_aktiv = PROG_KEINS;
      view_index = 0;
      bildschirm_komplett_neu_zeichnen();
      return;
    }

    paint_touch_halten();
    return;
  }

  // Erst reagieren, wenn der Finger zwischendurch losgelassen wurde
  // (verhindert, dass ein einzelner Druck als viele Klicks gezaehlt wird)
  if (!touch_wurde_losgelassen) {
    return;
  }
  touch_wurde_losgelassen = false;

  TS_Point punkt = touchscreen.getPoint();
  touch_roh_x = punkt.x;
  touch_roh_y = punkt.y;

  // Rohwerte auf Bildschirmaufloesung abbilden. Die Achsen sind beim
  // XPT2046 gegenueber dem Display oft vertauscht/gespiegelt - falls die
  // Touch-Position nicht zum Antippen passt, hier X/Y tauschen oder
  // map()-Richtung umdrehen.
  touch_x = map(punkt.x, TOUCH_ROH_X_MIN, TOUCH_ROH_X_MAX, 0, SCREEN_W);
  touch_y = map(punkt.y, TOUCH_ROH_Y_MIN, TOUCH_ROH_Y_MAX, 0, SCREEN_H);
  touch_x = constrain(touch_x, 0, SCREEN_W - 1);
  touch_y = constrain(touch_y, 0, SCREEN_H - 1);
  touch_gerade_gedrueckt = true;
  letzte_touch_zeit = millis();

  if (standby_aktiv) {
    standby_aktiv = false;
    bildschirm_komplett_neu_zeichnen();
    touch_gerade_gedrueckt = false;
    return;
  }

  if (touch_y >= 0 && touch_y <= HEADER_HOEHE) {
    // Home-Button rechts (x ab SCREEN_W-34)
    if (touch_x >= SCREEN_W - 36 && touch_x <= SCREEN_W - 2) {
      if (view_index == 3 && spiel_aktiv != SPIEL_KEINS) {
        if (spiel_aktiv == SPIEL_SNAKE) {
          snake_spiel_verlassen();
        } else if (spiel_aktiv == SPIEL_PIPE_MANIA) {
          rohr_spiel_verlassen();
        } else if (spiel_aktiv == SPIEL_TYCOON) {
          tycoon_spiel_verlassen();
        } else if (spiel_aktiv == SPIEL_SUDOKU) {
          sudoku_spiel_verlassen();
        } else if (spiel_aktiv == SPIEL_MEMORY) {
          memory_spiel_verlassen();
        } else if (spiel_aktiv == SPIEL_VIER_GEWINNT) {
          vier_spiel_verlassen();
        } else if (spiel_aktiv == SPIEL_TETRIS) {
          tetris_spiel_verlassen();
        } else if (spiel_aktiv == SPIEL_BREAKOUT) {
          breakout_spiel_verlassen();
        } else if (spiel_aktiv == SPIEL_TICTACTOE) {
          tictactoe_spiel_verlassen();
        } else if (spiel_aktiv == SPIEL_TURINO) {
          turino_spiel_verlassen();
        }
        // SPIEL_AIR_HOCKEY wird bereits oben im Sonderfall behandelt
        spiel_aktiv = SPIEL_KEINS;
      }
      if (view_index == 6 && prog_aktiv != PROG_KEINS) {
        programm_aktiv_verlassen();
      }
      if (view_index == 7 && einst_aktiv != EINST_KEINS) {
        einst_aktiv = EINST_KEINS;
        bildschirm_komplett_neu_zeichnen();
        touch_gerade_gedrueckt = false;
        return;
      }
      // SD-Seite: zurück zu Einstellungen, falls von dort geöffnet
      if (view_index == 5 && sd_parent_view != 0) {
        view_index = sd_parent_view;
        sd_parent_view = 0;
        einst_aktiv = EINST_KEINS;
        bildschirm_komplett_neu_zeichnen();
        touch_gerade_gedrueckt = false;
        return;
      }
      view_index = 0;
      einst_aktiv = EINST_KEINS;
      sd_parent_view = 0;
      bildschirm_komplett_neu_zeichnen();
      touch_gerade_gedrueckt = false;
      return;
    }
  }

  if (view_index == 0) {
    for (int i = 0; i < 7; i++) {
      MenuKachel &k = hauptmenu_kacheln[i];
      if (touch_x >= k.x && touch_x <= k.x + k.breite &&
          touch_y >= k.y && touch_y <= k.y + k.hoehe) {
        blink_kachel_index = i;
        blink_start_zeit = millis();
        kachel_rahmen_zeichnen(k.x, k.y, k.breite, k.hoehe, FARBE_RAHMEN_AKTIV);
        if (k.ziel_view != -1) {
          view_index = k.ziel_view;
          // Der Blinktimer darf die frisch gezeichnete Zielseite nicht nach
          // BLINK_DAUER_MS nochmals komplett leeren und aufbauen.
          blink_kachel_index = -1;
          if (view_index == 8) {
            thermo_init_raeume();
            thermo_daten_aktualisieren(true);
          }
          bildschirm_komplett_neu_zeichnen();
        }
        touch_gerade_gedrueckt = false;
        return;
      }
    }
  } else if (view_index == 3) {
    if (spiel_aktiv == SPIEL_KEINS) {
      spieleseite_touch_behandeln();
      if (spiel_aktiv == SPIEL_SNAKE) {
        snake_spiel_starten();
      } else if (spiel_aktiv == SPIEL_PIPE_MANIA) {
        rohr_spiel_starten();
      } else if (spiel_aktiv == SPIEL_TYCOON) {
        tycoon_spiel_starten();
      } else if (spiel_aktiv == SPIEL_SUDOKU) {
        sudoku_spiel_starten();
      } else if (spiel_aktiv == SPIEL_MEMORY) {
        memory_spiel_starten();
      } else if (spiel_aktiv == SPIEL_VIER_GEWINNT) {
        vier_spiel_starten();
      } else if (spiel_aktiv == SPIEL_AIR_HOCKEY) {
        hockey_spiel_starten();
      } else if (spiel_aktiv == SPIEL_TETRIS) {
        tetris_spiel_starten();
      } else if (spiel_aktiv == SPIEL_BREAKOUT) {
        breakout_spiel_starten();
      } else if (spiel_aktiv == SPIEL_TICTACTOE) {
        tictactoe_spiel_starten();
      } else if (spiel_aktiv == SPIEL_TURINO) {
        turino_spiel_starten();
      }
    } else if (spiel_aktiv == SPIEL_SNAKE) {
      snake_touch_behandeln();
    } else if (spiel_aktiv == SPIEL_PIPE_MANIA) {
      rohr_touch_behandeln();
    } else if (spiel_aktiv == SPIEL_TYCOON) {
      tycoon_touch_behandeln();
    } else if (spiel_aktiv == SPIEL_SUDOKU) {
      sudoku_touch_behandeln();
    } else if (spiel_aktiv == SPIEL_MEMORY) {
      memory_touch_behandeln();
    } else if (spiel_aktiv == SPIEL_VIER_GEWINNT) {
      vier_touch_behandeln();
    } else if (spiel_aktiv == SPIEL_AIR_HOCKEY) {
      hockey_touch_behandeln();
    } else if (spiel_aktiv == SPIEL_TETRIS) {
      tetris_touch_behandeln();
    } else if (spiel_aktiv == SPIEL_BREAKOUT) {
      breakout_touch_behandeln();
    } else if (spiel_aktiv == SPIEL_TICTACTOE) {
      tictactoe_touch_behandeln();
    } else if (spiel_aktiv == SPIEL_TURINO) {
      turino_touch_behandeln();
    }
  } else if (view_index == 4) {
    schalterseite_touch_behandeln();
  } else if (view_index == 5) {
    sdseite_touch_behandeln();
  } else if (view_index == 8) {
    thermostat_touch_behandeln();
  } else if (view_index == 7) {
    if (einst_aktiv == EINST_KEINS) {
      einstellungen_touch_behandeln();
    } else if (einst_aktiv == EINST_STANDBY) {
      einst_standby_touch_behandeln();
    } else if (einst_aktiv == EINST_UHRZEIT) {
      einst_uhrzeit_touch_behandeln();
    } else if (einst_aktiv == EINST_TOUCH) {
      einst_touch_touch_behandeln();
    } else if (einst_aktiv == EINST_HIGHSCORES) {
      einst_highscores_touch_behandeln();
    } else if (einst_aktiv == EINST_DISPLAY) {
      einst_display_touch_behandeln();
    } else if (einst_aktiv == EINST_TEMP) {
      einst_temp_touch_behandeln();
    } else if (einst_aktiv == EINST_BOOT) {
      einst_boot_touch_behandeln();
    } else if (einst_aktiv == EINST_LED) {
      einst_led_touch_behandeln();
    } else if (einst_aktiv == EINST_FEEDBACK) {
      einst_feedback_touch_behandeln();
    } else if (einst_aktiv == EINST_OTA) {
      einst_ota_touch_behandeln();
    } else if (einst_aktiv == EINST_THEMES) {
      einst_themes_touch_behandeln();
    }
  } else if (view_index == 6) {
    if (prog_aktiv == PROG_KEINS) {
      programme_touch_behandeln();
      if (prog_aktiv == PROG_PAINT) {
        paint_starten();
      } else if (prog_aktiv == PROG_RECHNER) {
        rechner_starten();
      } else if (prog_aktiv == PROG_STOPPUHR) {
        stoppuhr_starten();
      } else if (prog_aktiv == PROG_TIMER) {
        timer_starten();
      } else if (prog_aktiv == PROG_DATEIEN) {
        dateien_starten();
      } else if (prog_aktiv == PROG_WUERFEL) {
        wuerfel_starten();
      } else if (prog_aktiv == PROG_LAMPE) {
        lampe_starten();
      } else if (prog_aktiv == PROG_INFO) {
        info_starten();
      } else if (prog_aktiv == PROG_NETZWERK) {
        netzwerk_starten();
      } else if (prog_aktiv == PROG_WLED) {
        wled_starten();
      } else if (prog_aktiv == PROG_SD) {
        // SD-Seite weiter ueber view_index 5 (bestehende Logik)
        prog_aktiv = PROG_KEINS;
        view_index = 5;
        bildschirm_komplett_neu_zeichnen();
      }
    } else if (prog_aktiv == PROG_RECHNER) {
      rechner_touch_behandeln();
    } else if (prog_aktiv == PROG_STOPPUHR) {
      stoppuhr_touch_behandeln();
    } else if (prog_aktiv == PROG_TIMER) {
      timer_touch_behandeln();
    } else if (prog_aktiv == PROG_DATEIEN) {
      dateien_touch_behandeln();
    } else if (prog_aktiv == PROG_WUERFEL) {
      wuerfel_touch_behandeln();
    } else if (prog_aktiv == PROG_LAMPE) {
      lampe_touch_behandeln();
    } else if (prog_aktiv == PROG_NETZWERK) {
      netzwerk_touch_behandeln();
    } else if (prog_aktiv == PROG_WLED) {
      wled_touch_behandeln();
    }
  }

  touch_gerade_gedrueckt = false;
}

// ============================================================================
//  BILDSCHIRM KOMPLETT NEU ZEICHNEN
// ============================================================================
void bildschirm_komplett_neu_zeichnen() {
  tft.fillScreen(FARBE_HINTERGRUND);
  ui_inhalt_hintergrund_zeichnen();

  if (standby_aktiv) {
    // 0=Uhr+Datum, 1=Wetter Bilk, 2=3-Tage, 3=Temperaturen
    if (standby_unteransicht == 0) {
      standby_grosse_uhr_zeichnen();
    } else if (standby_unteransicht == 1) {
      standby_wetter_bilk_zeichnen();
    } else if (standby_unteransicht == 2) {
      standby_wetter_vorschau_zeichnen();
    } else {
      standby_temperatur_zeichnen();
    }
    return;
  }

  header_zeichnen();

  if (view_index == 0) {
    hauptmenu_zeichnen();
  } else if (view_index == 1) {
    temperaturseite_zeichnen();
  } else if (view_index == 2) {
    wetterseite_zeichnen();
  } else if (view_index == 3) {
    if (spiel_aktiv == SPIEL_KEINS) {
      spieleseite_zeichnen();
    } else if (spiel_aktiv == SPIEL_SNAKE) {
      snake_spiel_starten();
    } else if (spiel_aktiv == SPIEL_PIPE_MANIA) {
      rohr_spiel_starten();
    } else if (spiel_aktiv == SPIEL_TYCOON) {
      tycoon_spiel_starten();
    } else if (spiel_aktiv == SPIEL_SUDOKU) {
      sudoku_spiel_starten();
    } else if (spiel_aktiv == SPIEL_MEMORY) {
      memory_spiel_starten();
    } else if (spiel_aktiv == SPIEL_VIER_GEWINNT) {
      vier_spiel_starten();
    } else if (spiel_aktiv == SPIEL_AIR_HOCKEY) {
      hockey_spiel_starten();
    } else if (spiel_aktiv == SPIEL_TETRIS) {
      tetris_spiel_starten();
    } else if (spiel_aktiv == SPIEL_BREAKOUT) {
      breakout_spiel_starten();
    } else if (spiel_aktiv == SPIEL_TICTACTOE) {
      tictactoe_spiel_starten();
    } else if (spiel_aktiv == SPIEL_TURINO) {
      turino_spiel_starten();
    }
  } else if (view_index == 4) {
    schalterseite_zeichnen();
  } else if (view_index == 5) {
    sdseite_zeichnen();
  } else if (view_index == 8) {
    thermostat_seite_zeichnen();
  } else if (view_index == 6) {
    if (prog_aktiv == PROG_KEINS) {
      programme_zeichnen();
    } else if (prog_aktiv == PROG_PAINT) {
      paint_starten();
    } else if (prog_aktiv == PROG_RECHNER) {
      rechner_starten();
    } else if (prog_aktiv == PROG_STOPPUHR) {
      stoppuhr_starten();
    } else if (prog_aktiv == PROG_TIMER) {
      timer_starten();
    } else if (prog_aktiv == PROG_DATEIEN) {
      dateien_starten();
    } else if (prog_aktiv == PROG_WUERFEL) {
      wuerfel_starten();
    } else if (prog_aktiv == PROG_LAMPE) {
      lampe_anzeigen();
    } else if (prog_aktiv == PROG_INFO) {
      info_starten();
    } else if (prog_aktiv == PROG_NETZWERK) {
      netzwerk_starten();
    } else if (prog_aktiv == PROG_WLED) {
      wled_zeichnen();
    }
  } else if (view_index == 7) {
    if (einst_aktiv == EINST_KEINS) {
      einstellungen_zeichnen();
    } else if (einst_aktiv == EINST_STANDBY) {
      einst_standby_zeichnen();
    } else if (einst_aktiv == EINST_UHRZEIT) {
      einst_uhrzeit_zeichnen();
    } else if (einst_aktiv == EINST_TOUCH) {
      einst_touch_zeichnen();
    } else if (einst_aktiv == EINST_HIGHSCORES) {
      einst_highscores_zeichnen();
    } else if (einst_aktiv == EINST_DISPLAY) {
      einst_display_zeichnen();
    } else if (einst_aktiv == EINST_TEMP) {
      einst_temp_zeichnen();
    } else if (einst_aktiv == EINST_BOOT) {
      einst_boot_zeichnen();
    } else if (einst_aktiv == EINST_LED) {
      einst_led_zeichnen();
    } else if (einst_aktiv == EINST_FEEDBACK) {
      einst_feedback_zeichnen();
    } else if (einst_aktiv == EINST_OTA) {
      einst_ota_zeichnen();
    } else if (einst_aktiv == EINST_THEMES) {
      einst_themes_zeichnen();
    }
  }
}

// ============================================================================
//  KOPFLEISTE: Uhrzeit + Status-Icons (WLAN/BT/SD/Akku/OTA) + Home
//  Icon-Bereich ca. x=78 … x=250, Home rechts.
// ============================================================================

// Bluetooth-Status: 0=aus, 1=an (spaeter echte BT-Logik)
int status_bt = 0;
// Akku-Anzeige 0..4 (0=leer, 1=1/4, 2=1/2, 3=3/4, 4=voll)
int status_akku = 4;

// Vorwaertsdeklaration (Ambient-Statusleiste)
static uint16_t header_bg_farbe();

static void icon_wlan(int cx, int cy, bool verbunden, int rssi) {
  const char* bild = !verbunden ? "wlan_getrennt" : rssi < -75 ? "wlan_schwach" : rssi < -60 ? "wlan_mittel" : "wlan_stark";
  if (grafik_symbol_zeichnen(bild, cx, cy, 18, 18)) return;
  uint16_t col = !verbunden ? tft.color565(180, 85, 75)
               : rssi < -75 ? tft.color565(220, 165, 65)
               : tft.color565(160, 220, 250);
  if (!verbunden) {
    tft.drawLine(cx - 5, cy - 5, cx + 5, cy + 5, col);
    tft.drawLine(cx + 5, cy - 5, cx - 5, cy + 5, col);
    return;
  }
  tft.fillCircle(cx, cy + 5, 1, col);
  tft.drawLine(cx - 3, cy + 1, cx, cy - 1, col);
  tft.drawLine(cx, cy - 1, cx + 3, cy + 1, col);
  if (rssi >= -75) {
    tft.drawLine(cx - 6, cy - 2, cx - 3, cy - 4, col);
    tft.drawLine(cx - 3, cy - 4, cx + 3, cy - 4, col);
    tft.drawLine(cx + 3, cy - 4, cx + 6, cy - 2, col);
  }
  if (rssi >= -60) {
    tft.drawLine(cx - 8, cy - 5, cx - 4, cy - 8, col);
    tft.drawLine(cx - 4, cy - 8, cx + 4, cy - 8, col);
    tft.drawLine(cx + 4, cy - 8, cx + 8, cy - 5, col);
  }
}

static void icon_bluetooth(int cx, int cy, bool an) {
  if (grafik_symbol_zeichnen(an ? "bluetooth_an" : "bluetooth_aus", cx, cy, 12, 16)) return;
  uint16_t col = an ? tft.color565(100, 160, 255) : tft.color565(90, 90, 100);
  // stilisiertes BT-Rune: vertikale Linie + Rauten
  tft.drawLine(cx, cy - 6, cx, cy + 6, col);
  tft.drawLine(cx, cy - 6, cx + 4, cy - 2, col);
  tft.drawLine(cx + 4, cy - 2, cx, cy + 1, col);
  tft.drawLine(cx, cy + 1, cx + 4, cy + 5, col);
  tft.drawLine(cx + 4, cy + 5, cx, cy + 6, col);
  tft.drawLine(cx, cy - 2, cx - 3, cy - 5, col);
  tft.drawLine(cx, cy + 3, cx - 3, cy + 6, col);
  if (!an) {
    tft.drawLine(cx - 5, cy - 6, cx + 5, cy + 6, tft.color565(140, 60, 60));
  }
}

static void icon_sd(int cx, int cy, bool ok) {
  if (grafik_symbol_zeichnen(ok ? "sd_status_bereit" : "sd_status_fehler", cx, cy, 12, 16)) return;
  uint16_t col = ok ? tft.color565(180, 210, 230) : tft.color565(100, 100, 110);
  // kleine SD-Karte
  tft.drawRoundRect(cx - 5, cy - 6, 10, 12, 1, col);
  tft.drawFastHLine(cx - 3, cy - 4, 6, col);
  tft.drawFastHLine(cx - 3, cy - 2, 6, col);
  if (ok) {
    // gruener Haken
    tft.drawLine(cx - 2, cy + 2, cx - 0, cy + 4, tft.color565(60, 200, 100));
    tft.drawLine(cx - 0, cy + 4, cx + 3, cy - 1, tft.color565(60, 200, 100));
  } else {
    tft.drawLine(cx - 4, cy - 5, cx + 4, cy + 5, tft.color565(220, 70, 70));
  }
}

static void icon_akku(int cx, int cy, int stufe) {
  char pfad[72];
  snprintf(pfad, sizeof(pfad), "/texturen/ui/symbole/akku_%d.bmp", stufe < 0 ? 0 : stufe > 4 ? 4 : stufe);
  if (grafik_zeichnen(pfad, cx, cy, 16, 12)) return;
  // stufe: 0 leer, 1=1/4, 2=1/2, 3=3/4, 4=voll
  uint16_t rahmen = tft.color565(180, 180, 190);
  if (stufe <= 0) rahmen = tft.color565(220, 70, 70);
  else if (stufe == 1) rahmen = tft.color565(220, 140, 50);
  else if (stufe >= 3) rahmen = tft.color565(60, 200, 100);

  tft.drawRect(cx - 7, cy - 4, 12, 8, rahmen);
  tft.fillRect(cx + 5, cy - 2, 2, 4, rahmen);  // Pluspol

  int fill_w = 0;
  if (stufe == 1) fill_w = 2;
  else if (stufe == 2) fill_w = 5;
  else if (stufe == 3) fill_w = 7;
  else if (stufe >= 4) fill_w = 10;
  if (fill_w > 0) {
    uint16_t fill = (stufe <= 1) ? tft.color565(220, 120, 40) : tft.color565(50, 180, 90);
    tft.fillRect(cx - 6, cy - 3, fill_w, 6, fill);
  }
}

static void icon_ota(int cx, int cy, bool bereit) {
  if (grafik_symbol_zeichnen(bereit ? "ota_status_bereit" : "ota_status_inaktiv", cx, cy, 16, 16)) return;
  uint16_t col = bereit ? tft.color565(80, 200, 220) : tft.color565(90, 90, 100);
  // zwei Pfeile im Kreis (vereinfacht)
  tft.drawCircle(cx, cy, 6, col);
  // Pfeil oben rechts
  tft.drawLine(cx - 2, cy - 4, cx + 3, cy - 4, col);
  tft.drawLine(cx + 3, cy - 4, cx + 1, cy - 6, col);
  // Pfeil unten links
  tft.drawLine(cx + 2, cy + 4, cx - 3, cy + 4, col);
  tft.drawLine(cx - 3, cy + 4, cx - 1, cy + 6, col);
}

// Home-Icon im gleichen Stil wie die Status-Icons (kleines Haus)
static void icon_home(int cx, int cy) {
  if (grafik_symbol_zeichnen("home", cx, cy, 16, 16)) return;
  uint16_t col = tft.color565(200, 210, 230);
  // Dach (Dreieck)
  tft.drawLine(cx,     cy - 6, cx - 6, cy,     col);
  tft.drawLine(cx,     cy - 6, cx + 6, cy,     col);
  tft.drawLine(cx - 6, cy,     cx + 6, cy,     col);
  // Hauskoerper
  tft.drawRect(cx - 5, cy, 10, 7, col);
  // Tuer
  tft.drawFastVLine(cx, cy + 2, 5, col);
  tft.drawFastVLine(cx + 1, cy + 2, 5, col);
}

void home_button_zeichnen() {
  // Bereich rechts freimachen und Haus-Icon zeichnen (kein klobiger Button)
  const int hb_x = SCREEN_W - 36;
  if (!header_theme_geladen) tft.fillRect(hb_x, 0, 36, HEADER_HOEHE, header_bg_farbe());
  icon_home(SCREEN_W - 18, HEADER_HOEHE / 2);
}

// Hintergrundfarbe der Statusleiste (kann bei Ambient abweichen)
static uint16_t header_bg_farbe() {
  // Ambient aktiv + Option „Statusleiste faerben“ → getönter Header
  extern bool led_ambient;
  extern bool led_statusleiste_ambient;
  extern uint8_t led_ambient_r, led_ambient_g, led_ambient_b;
  if (led_ambient && led_statusleiste_ambient) {
    // abgedunkelte Ambient-Farbe als Leisten-Hintergrund
    uint8_t r = (uint8_t)((int)led_ambient_r * 55 / 255);
    uint8_t g = (uint8_t)((int)led_ambient_g * 55 / 255);
    uint8_t b = (uint8_t)((int)led_ambient_b * 55 / 255);
    if (r < 8 && g < 12 && b < 20) return FARBE_HEADER;
    return tft.color565(r, g, b);
  }
  return FARBE_HEADER;
}

void header_status_icons_zeichnen() {
  // 22 Pixel hohe Leiste, feste, getrennte Bereiche. Home liegt bei x=302.
  const int cy = HEADER_HOEHE / 2;
  bool wlan_ok = WiFi.status() == WL_CONNECTED;
  int rssi = wlan_ok ? WiFi.RSSI() : -100;
  icon_wlan(155, cy, wlan_ok, rssi);
  icon_bluetooth(178, cy, status_bt != 0);
  icon_sd(199, cy, sd_stand.mount_ok);
  icon_akku(220, cy, status_akku);
  char pct[6];
  snprintf(pct, sizeof(pct), "%d%%", status_akku_prozent);
  uint16_t col = status_akku_prozent <= 20 ? tft.color565(220, 80, 70)
               : status_akku_prozent <= 40 ? tft.color565(220, 160, 60)
               : tft.color565(140, 210, 150);
  tft.setTextSize(1);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(col);
  tft.drawString(pct, 231, cy, 1);
  icon_ota(267, cy, wlan_ok && ota_web_aktiv);
}

void header_zeichnen() {
  uint16_t bg = header_bg_farbe();
  header_theme_geladen = ui_themes_aktiv && ui_statusleiste_theme_aktiv &&
                          ui_startleiste_bmp_zeichnen(ui_theme);
  if (!header_theme_geladen) {
    tft.fillRect(0, 0, SCREEN_W, HEADER_HOEHE, bg);
  }

  tft.setTextDatum(ML_DATUM);
  if (header_theme_geladen) tft.setTextColor(FARBE_TEXT);
  else tft.setTextColor(FARBE_TEXT, bg);
  tft.drawString(aktuelle_uhrzeit_als_text(), 4, HEADER_HOEHE / 2, 1);

  header_status_icons_zeichnen();
  home_button_zeichnen();
}

// ----------------------------------------------------------------------------
//  Akku-Messung (GPIO35)
// ----------------------------------------------------------------------------
void akku_aktualisieren() {
  // Mittelwert aus mehreren Samples gegen Rauschen
  const int N = 8;
  uint32_t sum = 0;
  for (int i = 0; i < N; i++) {
    sum += analogReadMilliVolts(AKKU_ADC_PIN);
    delay(2);
  }
  int mv = (int)(sum / N);

  // Linear auf 0…100 % abbilden
  int pct;
  if (mv <= AKKU_MV_LEER) pct = 0;
  else if (mv >= AKKU_MV_VOLL) pct = 100;
  else pct = (int)((long)(mv - AKKU_MV_LEER) * 100L / (AKKU_MV_VOLL - AKKU_MV_LEER));

  status_akku_prozent = pct;

  // Stufen fuer Icon: 0 leer, 1=1/4, 2=1/2, 3=3/4, 4=voll
  if (pct <= 5)       status_akku = 0;
  else if (pct <= 30) status_akku = 1;
  else if (pct <= 55) status_akku = 2;
  else if (pct <= 80) status_akku = 3;
  else                status_akku = 4;

  // Warnung bei <= 25 % (einmalig, bis wieder > 30 %)
  if (pct <= 25) {
    feedback_akku_warn_25();
  } else if (pct > 30) {
    feedback_akku_warn_reset();
  }
}

unsigned long letzte_uhrzeit_aktualisierung = 0;
unsigned long letzte_akku_aktualisierung = 0;
void header_uhrzeit_aktualisieren() {
  if (standby_aktiv) return;
  unsigned long jetzt = millis();
  if (jetzt - letzte_uhrzeit_aktualisierung < 1000) return;
  letzte_uhrzeit_aktualisierung = jetzt;

  // LED-Status / Ambient-Animation aktualisieren
  led_aktualisieren();

  // Akku alle 5 s neu messen
  if (jetzt - letzte_akku_aktualisierung >= 5000) {
    letzte_akku_aktualisierung = jetzt;
    akku_aktualisieren();
  }

  // Ganze Leiste neu zeichnen, damit Themen-BMP und Status-Icons sauber bleiben.
  header_zeichnen();
}

unsigned long letzte_standby_uhr_aktualisierung = 0;
void standby_uhr_aktualisieren() {
  if (!standby_aktiv || standby_unteransicht != 0) return;
  unsigned long jetzt = millis();
  if (jetzt - letzte_standby_uhr_aktualisierung < 1000) return;
  letzte_standby_uhr_aktualisierung = jetzt;
  standby_grosse_uhr_zeichnen();
}

// ============================================================================
//  ZEIT-HILFSFUNKTIONEN (NTP, ueber die interne ESP32-Systemzeit)
// ============================================================================
String aktuelle_uhrzeit_als_text() {
  struct tm zeitinfo;
  if (!getLocalTime(&zeitinfo, 0)) {
    return "--:--";
  }
  char puffer[6];
  strftime(puffer, sizeof(puffer), "%H:%M", &zeitinfo);
  return String(puffer);
}

String aktuelles_datum_als_text() {
  struct tm zeitinfo;
  if (!getLocalTime(&zeitinfo, 0)) {
    return "--.--.----";
  }
  char puffer[11];
  strftime(puffer, sizeof(puffer), "%d.%m.%Y", &zeitinfo);
  return String(puffer);
}

// ============================================================================
//  GEMEINSAMER KACHEL-STIL (Hauptmenü / Spiele / Programme)
// ============================================================================
// Moderne App-Icon-Kachel: starke Rundung, leichter „Glanz“ oben, Symbol + Label
void hintergrund_fuellen() {
  // Soft Dark Verlauf (Design 1) – Zeile fuer Zeile, ohne SD
  for (int y = 0; y < SCREEN_H; y++) {
    int t = y * 255 / (SCREEN_H - 1);
    uint8_t r = (uint8_t)(28 + (18 - 28) * t / 255);
    uint8_t g = (uint8_t)(36 + (24 - 36) * t / 255);
    uint8_t b = (uint8_t)(48 + (40 - 48) * t / 255);
    tft.drawFastHLine(0, y, SCREEN_W, tft.color565(r, g, b));
  }
}

// Beschriftungen bleiben innerhalb der Kachel. Lange Namen werden umgebrochen.
void menu_kachel_name_zeichnen(const char* name, int x, int y, int w, int h) {
  if (!name || !name[0]) return;
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT);
  tft.setTextSize(1);
  const int cx = x + w / 2;
  const int innenbreite = w - 16;
  const int unten = y + h - 21;
  if (tft.textWidth(name, 1) <= innenbreite) {
    tft.drawString(name, cx, unten, 1);
    return;
  }
  String text(name), oben, rest;
  int trennstelle = -1, beste = 32767;
  for (int i = 1; i < (int)text.length(); i++) {
    bool leer = text[i] == ' ';
    String a = text.substring(0, i) + (leer ? "" : "-");
    String b = text.substring(i + (leer ? 1 : 0));
    int aw = tft.textWidth(a, 1), bw = tft.textWidth(b, 1);
    if (aw > innenbreite || bw > innenbreite) continue;
    int wert = (leer ? 0 : 100) + abs(aw - bw);
    if (wert < beste) { beste = wert; trennstelle = i; }
  }
  if (trennstelle >= 0) {
    bool leer = text[trennstelle] == ' ';
    oben = text.substring(0, trennstelle) + (leer ? "" : "-");
    rest = text.substring(trennstelle + (leer ? 1 : 0));
    tft.drawString(oben, cx, unten - 10, 1);
    tft.drawString(rest, cx, unten, 1);
  } else {
    // Sehr lange Namen bleiben ebenfalls innerhalb der Kachel.
    while (text.length() && tft.textWidth(text + "...", 1) > innenbreite)
      text.remove(text.length() - 1);
    tft.drawString(text + "...", cx, unten, 1);
  }
}

void menu_kachel_zeichnen(int x, int y, int w, int h, uint16_t farbe, bool aktiv) {
  if (ui_themes_aktiv && ui_kacheln_theme_aktiv &&
      ui_kachel_bmp_zeichnen(ui_theme, x, y, w, h)) {
    if (aktiv) {
      int rahmen_r = (w < 80) ? 8 : 10;
      if (rahmen_r > h / 3) rahmen_r = h / 3;
      if (rahmen_r < 4) rahmen_r = 4;
      tft.drawRoundRect(x, y, w, h, rahmen_r, FARBE_RAHMEN_AKTIV);
      tft.drawRoundRect(x + 1, y + 1, w - 2, h - 2, rahmen_r - 1, FARBE_RAHMEN_AKTIV);
    }
    return;
  }
  // Radius an Kachelgroesse, aber nie so gross, dass Ecken „Hoerner“ bilden
  int r = (w < 80) ? 8 : 10;
  if (r > h / 3) r = h / 3;
  if (r < 4) r = 4;
  tft.fillRoundRect(x, y, w, h, r, farbe);

  // oberer Glanz: flacher Streifen mit kleinem Radius (nicht r-2 bei niedriger Hoehe!)
  int gh = h / 4;
  if (gh > 12) gh = 12;
  if (gh < 5) gh = 5;
  int R = ((farbe >> 11) & 0x1F);
  int G = ((farbe >> 5) & 0x3F);
  int B = (farbe & 0x1F);
  R = R + (31 - R) / 2;
  G = G + (63 - G) / 2;
  B = B + (31 - B) / 2;
  uint16_t mix = (uint16_t)((R << 11) | (G << 5) | B);
  int rg = 4;  // bewusst klein → keine Ecken-Artefakte („Hoerner“)
  tft.fillRoundRect(x + 2, y + 2, w - 4, gh, rg, mix);

  // nur ein sauberer Aussenrahmen (kein doppelter Innenrand, der Ecken verzieht)
  uint16_t rahmen = aktiv ? FARBE_RAHMEN_AKTIV : tft.color565(30, 40, 55);
  tft.drawRoundRect(x, y, w, h, r, rahmen);
  if (aktiv) tft.drawRoundRect(x + 1, y + 1, w - 2, h - 2, r > 1 ? r - 1 : 1, FARBE_RAHMEN_AKTIV);
}

// Hauptmenü-Symbole (gefüllt, etwas größer)
static void hauptmenu_symbol_zeichnen(int idx, int cx, int cy, uint16_t col) {
  switch (idx) {
    case 0: { // Thermometer
      tft.fillRoundRect(cx - 4, cy - 14, 8, 18, 3, col);
      tft.fillCircle(cx, cy + 8, 7, col);
      tft.fillRoundRect(cx - 1, cy - 10, 2, 14, 1, tft.color565(40, 40, 50));
      break;
    }
    case 1: { // Sonne + Wolke
      tft.fillCircle(cx - 4, cy - 4, 8, col);
      for (int i = 0; i < 8; i++) {
        int dx = (i == 0 || i == 4) ? 0 : (i < 4 ? 11 : -11);
        int dy = (i == 2 || i == 6) ? 0 : (i < 2 || i > 6 ? -11 : 11);
        if (i == 1 || i == 3) { dx = 8; dy = (i == 1) ? -8 : 8; }
        if (i == 5 || i == 7) { dx = -8; dy = (i == 5) ? 8 : -8; }
        tft.drawLine(cx - 4, cy - 4, cx - 4 + dx, cy - 4 + dy, col);
      }
      tft.fillCircle(cx + 6, cy + 6, 7, col);
      tft.fillCircle(cx - 2, cy + 8, 6, col);
      break;
    }
    case 2: { // Gamepad
      tft.fillRoundRect(cx - 14, cy - 8, 28, 16, 6, col);
      tft.fillCircle(cx - 7, cy, 3, tft.color565(30, 30, 40));
      tft.fillCircle(cx + 6, cy - 2, 2, tft.color565(30, 30, 40));
      tft.fillCircle(cx + 9, cy + 2, 2, tft.color565(30, 30, 40));
      break;
    }
    case 3: { // Power
      tft.fillCircle(cx, cy + 1, 10, col);
      tft.fillCircle(cx, cy + 1, 6, tft.color565(30, 30, 40));
      tft.fillRect(cx - 2, cy - 12, 4, 10, col);
      break;
    }
    case 4: { // Zahnrad
      tft.fillCircle(cx, cy, 9, col);
      for (int a = 0; a < 6; a++) {
        // grobe Zähne an 6 Positionen
        int dx = (a == 0) ? 0 : (a == 1) ? 10 : (a == 2) ? 10 : (a == 3) ? 0 : (a == 4) ? -10 : -10;
        int dy = (a == 0) ? -10 : (a == 1) ? -6 : (a == 2) ? 6 : (a == 3) ? 10 : (a == 4) ? 6 : -6;
        tft.fillRect(cx + dx - 3, cy + dy - 3, 6, 6, col);
      }
      tft.fillCircle(cx, cy, 4, tft.color565(30, 30, 40));
      break;
    }
    case 5: { // App-Raster 2x2
      for (int r = 0; r < 2; r++)
        for (int c = 0; c < 2; c++)
          tft.fillRoundRect(cx - 10 + c * 12, cy - 10 + r * 12, 10, 10, 3, col);
      break;
    }
    case 6: { // Thermostat / Temperatur-Kreis
      tft.drawCircle(cx, cy, 11, col);
      tft.drawCircle(cx, cy, 8, col);
      tft.fillCircle(cx, cy + 2, 3, col);
      tft.fillRect(cx - 1, cy - 10, 3, 8, col);
      break;
    }
  }
}

void hauptmenu_zeichnen() {
  static const char* icon_namen[] = {
    "temp", "wetter", "spiele", "schalter", "einst", "prog", "thermo"
  };
  for (int i = 0; i < 7; i++) {
    MenuKachel &k = hauptmenu_kacheln[i];
    bool aktiv = (blink_kachel_index == i);
    menu_kachel_zeichnen(k.x, k.y, k.breite, k.hoehe, k.farbe, aktiv);

    int cx = k.x + k.breite / 2;
    int cy = k.y + k.hoehe / 2 - 16;
    if (!icon_bmp_zeichnen(icon_namen[i], cx, cy)) {
      hauptmenu_symbol_zeichnen(i, cx, cy, FARBE_TEXT);
    }

    menu_kachel_name_zeichnen(k.name, k.x, k.y, k.breite, k.hoehe);
  }
}

void kachel_rahmen_zeichnen(int x, int y, int w, int h, uint16_t farbe) {
  int r = (w < 80) ? 8 : 10;
  if (r > h / 3) r = h / 3;
  if (r < 4) r = 4;
  tft.drawRoundRect(x, y, w, h, r, farbe);
}

// ============================================================================
//  STANDBY-ANSICHTEN
// ============================================================================
void standby_grosse_uhr_zeichnen() {
  tft.fillScreen(FARBE_HINTERGRUND);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString(aktuelle_uhrzeit_als_text(), SCREEN_W / 2, SCREEN_H / 2 - 28, 7);
  tft.drawString(aktuelles_datum_als_text(), SCREEN_W / 2, SCREEN_H / 2 + 36, 4);
  tft.setTextColor(tft.color565(140, 160, 180), FARBE_HINTERGRUND);
  tft.drawString("Standby", SCREEN_W / 2, SCREEN_H - 16, 1);
}

void standby_wetter_bilk_zeichnen() {
  tft.fillScreen(FARBE_HINTERGRUND);
  wetterseite_details_zeichnen();
}

void standby_wetter_vorschau_zeichnen() {
  tft.fillScreen(FARBE_HINTERGRUND);
  wetterseite_vorschau_zeichnen();
}

void standby_temperatur_zeichnen() {
  tft.fillScreen(FARBE_HINTERGRUND);
  temperaturseite_zeichnen();
}

// ============================================================================
//  CONFIG AUF SD  (/config.txt)
//  Zeilen: key=value  (rot, standby, boot)
// ============================================================================
void config_laden() {
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  File f = SD.open("/config.txt", FILE_READ);
  if (!f) { sd_bus_freigeben(); return; }
  while (f.available()) {
    String z = f.readStringUntil('\n');
    z.trim();
    if (z.length() < 3) continue;
    int k = z.indexOf('=');
    if (k <= 0) continue;
    String key = z.substring(0, k);
    String val = z.substring(k + 1);
    key.trim(); val.trim();
    if (key == "rot") {
      int r = val.toInt();
      if (r == 1 || r == 3) bildschirm_rotation = r;
    } else if (key == "standby") {
      standby_minuten = val.toInt();
      if (standby_minuten < 0) standby_minuten = 0;
    } else if (key == "boot") {
      boot_screen_aktiv = (val.toInt() != 0);
    } else if (key == "ota_web") {
      ota_web_aktiv = (val.toInt() != 0);
    } else if (key == "boot_mode") {
      boot_mode = val.toInt();
      if (boot_mode < 0) boot_mode = 0;
      if (boot_mode > 1) boot_mode = 1;
    } else if (key == "boot_idx") {
      boot_idx = val.toInt();
      if (boot_idx < 0) boot_idx = 0;
    } else if (key == "ui_theme") {
      int thema = val.toInt();
      if (thema >= 0 && thema < 5) ui_theme = thema;
    } else if (key == "ui_themes") {
      ui_themes_aktiv = (val.toInt() != 0);
    } else if (key == "ui_statusleiste_theme") {
      ui_statusleiste_theme_aktiv = (val.toInt() != 0);
    } else if (key == "ui_kacheln_theme") {
      ui_kacheln_theme_aktiv = (val.toInt() != 0);
    } else if (key == "ui_hintergrund") {
      ui_hintergrund_aktiv = (val.toInt() != 0);
    } else if (key == "txmin") {
      TOUCH_ROH_X_MIN = val.toInt();
    } else if (key == "txmax") {
      TOUCH_ROH_X_MAX = val.toInt();
    } else if (key == "tymin") {
      TOUCH_ROH_Y_MIN = val.toInt();
    } else if (key == "tymax") {
      TOUCH_ROH_Y_MAX = val.toInt();
    } else if (key.startsWith("led_")) {
      led_config_anwenden(key, val);
    } else if (key.startsWith("vibe_") || key.startsWith("buzzer_")) {
      feedback_config_anwenden(key, val);
    }
  }
  f.close();
  sd_bus_freigeben();
}

void config_speichern() {
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  File f = SD.open("/config.txt", FILE_WRITE);
  if (!f) { sd_bus_freigeben(); return; }
  f.print("rot="); f.println(bildschirm_rotation);
  f.print("standby="); f.println(standby_minuten);
  f.print("boot="); f.println(boot_screen_aktiv ? 1 : 0);
  f.print("ota_web="); f.println(ota_web_aktiv ? 1 : 0);
  f.print("boot_mode="); f.println(boot_mode);
  f.print("boot_idx="); f.println(boot_idx);
  f.print("ui_theme="); f.println(ui_theme);
  f.print("ui_themes="); f.println(ui_themes_aktiv ? 1 : 0);
  f.print("ui_statusleiste_theme="); f.println(ui_statusleiste_theme_aktiv ? 1 : 0);
  f.print("ui_kacheln_theme="); f.println(ui_kacheln_theme_aktiv ? 1 : 0);
  f.print("ui_hintergrund="); f.println(ui_hintergrund_aktiv ? 1 : 0);
  f.print("txmin="); f.println(TOUCH_ROH_X_MIN);
  f.print("txmax="); f.println(TOUCH_ROH_X_MAX);
  f.print("tymin="); f.println(TOUCH_ROH_Y_MIN);
  f.print("tymax="); f.println(TOUCH_ROH_Y_MAX);
  led_config_schreiben(f);
  feedback_config_schreiben(f);
  f.close();
  sd_bus_freigeben();
}

