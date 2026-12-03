// ============================================================================
//  SCHALTER-SEITE (view_index == 4)
//  Eigene Datei: esp32-tft-schalter.ino
//
//  Beim Antippen wird der Dienst homeassistant.toggle fuer die Entity-ID der
//  Kachel aufgerufen. Der angezeigte Zustand (AN/AUS) wird zusaetzlich
//  regelmaessig aus Home Assistant zurueckgelesen.
//
//  HA_HOST, HA_PORT und HA_TOKEN sind in esp32-tft-temp.ino definiert und
//  werden unten per extern bekannt gemacht (noetig, weil diese Datei von der
//  Arduino-IDE VOR der Temperatur-Datei zusammengebaut wird).
//
//  NEUEN SCHALTER EINRICHTEN:
//  1) Bei "SCHALTER-NAMEN" den Klartext-Namen aendern.
//  2) Bei "ENTITY-IDS" die echte Entity-ID eintragen. Ein leerer String ""
//     bedeutet Platzhalter: es wird dann nichts an Home Assistant gesendet.
//  3) Fuer Taster/Szenen ohne Dauerzustand: hat_dauerzustand auf false setzen.
// ============================================================================

#include <HTTPClient.h>
#include <ArduinoJson.h>

extern const char* HA_HOST;
extern const int   HA_PORT;
extern const char* HA_TOKEN;

// wie oft der Schalterzustand aus Home Assistant zurueckgelesen wird
#define SCHALTER_AKTUALISIERUNG_MS 10000   // alle 10 Sekunden

unsigned long schalter_letzte_aktualisierung = 0;

// ----------------------------------------------------------------------------
//  SCHALTER-NAMEN  (hier Klartext-Bezeichnung nach Belieben aendern)
// ----------------------------------------------------------------------------
const char* SCHALTER_NAME_1 = "Licht";
const char* SCHALTER_NAME_2 = "Schalter 2";
const char* SCHALTER_NAME_3 = "Schalter 3";
const char* SCHALTER_NAME_4 = "Schalter 4";
const char* SCHALTER_NAME_5 = "Schalter 5";
const char* SCHALTER_NAME_6 = "Schalter 6";

// ----------------------------------------------------------------------------
//  ENTITY-IDS  (leerer String = Platzhalter ohne Home-Assistant-Anbindung)
// ----------------------------------------------------------------------------
const char* SCHALTER_ENTITY_1 = "switch.smart_plug";
const char* SCHALTER_ENTITY_2 = "";
const char* SCHALTER_ENTITY_3 = "";
const char* SCHALTER_ENTITY_4 = "";
const char* SCHALTER_ENTITY_5 = "";
const char* SCHALTER_ENTITY_6 = "";

// ----------------------------------------------------------------------------
//  FARBEN
// ----------------------------------------------------------------------------
#define FARBE_SCHALTER_AUS        tft.color565(40, 55, 80)
#define FARBE_SCHALTER_AN         tft.color565(30, 140, 90)
#define FARBE_RAHMEN_GEDRUECKT    tft.color565(255, 200, 0)

// ----------------------------------------------------------------------------
//  DATENSTRUKTUR EINER SCHALTER-KACHEL
// ----------------------------------------------------------------------------
struct SchalterKachel {
  int x, y, breite, hoehe;
  const char* name;
  const char* entity_id;
  bool zustand_an;
  bool hat_dauerzustand;   // true = an/aus-Schalter, false = Taster/Szene
};

SchalterKachel schalter_kacheln[6];

// merkt sich, welche Kachel gerade gedrueckt wird (farbliche Hervorhebung)
int schalter_gedrueckt_index = -1;
unsigned long schalter_gedrueckt_zeit = 0;
#define SCHALTER_GEDRUECKT_ANZEIGEDAUER 200  // ms

// ----------------------------------------------------------------------------
//  LAYOUT AUFBAUEN (einmalig beim Start aufrufen, z.B. in setup())
// ----------------------------------------------------------------------------
void schalterseite_layout_aufbauen() {
  int tile_w = 90;
  int tile_h = 90;
  int gap_x = 12;
  int gap_y = 14;
  int start_x = (SCREEN_W - (tile_w * 3 + gap_x * 2)) / 2;
  int start_y = HEADER_HOEHE + 15;

  schalter_kacheln[0] = { start_x, start_y, tile_w, tile_h,
    SCHALTER_NAME_1, SCHALTER_ENTITY_1, false, true };

  schalter_kacheln[1] = { start_x + (tile_w + gap_x), start_y, tile_w, tile_h,
    SCHALTER_NAME_2, SCHALTER_ENTITY_2, false, true };

  schalter_kacheln[2] = { start_x + (tile_w + gap_x) * 2, start_y, tile_w, tile_h,
    SCHALTER_NAME_3, SCHALTER_ENTITY_3, false, true };

  int y2 = start_y + tile_h + gap_y;

  schalter_kacheln[3] = { start_x, y2, tile_w, tile_h,
    SCHALTER_NAME_4, SCHALTER_ENTITY_4, false, true };

  schalter_kacheln[4] = { start_x + (tile_w + gap_x), y2, tile_w, tile_h,
    SCHALTER_NAME_5, SCHALTER_ENTITY_5, false, true };

  schalter_kacheln[5] = { start_x + (tile_w + gap_x) * 2, y2, tile_w, tile_h,
    SCHALTER_NAME_6, SCHALTER_ENTITY_6, false, true };
}

// ----------------------------------------------------------------------------
//  TOGGLE-BEFEHL AN HOME ASSISTANT SENDEN (Dienst homeassistant.toggle)
//  Gibt true zurueck, wenn Home Assistant den Befehl akzeptiert hat
// ----------------------------------------------------------------------------
bool ha_schalter_umschalten(const char* entity_id) {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (entity_id == nullptr || strlen(entity_id) == 0) return false;

  HTTPClient http;
  String url = "http://" + String(HA_HOST) + ":" + String(HA_PORT) +
               "/api/services/homeassistant/toggle";

  http.begin(url);
  http.addHeader("Authorization", "Bearer " + String(HA_TOKEN));
  http.addHeader("Content-Type", "application/json");

  String koerper = String("{\"entity_id\":\"") + entity_id + "\"}";
  int http_code = http.POST(koerper);

  bool erfolg = (http_code == 200 || http_code == 201);
  if (!erfolg) {
    Serial.print("HA Toggle-Fehler bei ");
    Serial.print(entity_id);
    Serial.print(": ");
    Serial.println(http_code);
  }

  http.end();
  return erfolg;
}

// ----------------------------------------------------------------------------
//  ZUSTAND EINER ENTITY AUS HOME ASSISTANT LESEN
//  Rueckgabe: 1 = on, 0 = off, -1 = Fehler/unbekannt
// ----------------------------------------------------------------------------
int ha_schalter_zustand_holen(const char* entity_id) {
  if (WiFi.status() != WL_CONNECTED) return -1;
  if (entity_id == nullptr || strlen(entity_id) == 0) return -1;

  HTTPClient http;
  String url = "http://" + String(HA_HOST) + ":" + String(HA_PORT) +
               "/api/states/" + String(entity_id);

  http.begin(url);
  http.addHeader("Authorization", "Bearer " + String(HA_TOKEN));
  http.addHeader("Content-Type", "application/json");

  int http_code = http.GET();
  int ergebnis = -1;

  if (http_code == 200) {
    String antwort = http.getString();

    StaticJsonDocument<32> filter;
    filter["state"] = true;

    StaticJsonDocument<128> doc;
    DeserializationError fehler = deserializeJson(doc, antwort, DeserializationOption::Filter(filter));

    if (!fehler) {
      const char* zustand_text = doc["state"];
      if (zustand_text != nullptr) {
        if (strcmp(zustand_text, "on") == 0) ergebnis = 1;
        else if (strcmp(zustand_text, "off") == 0) ergebnis = 0;
      }
    }
  } else {
    Serial.print("HA Zustand-Fehler bei ");
    Serial.print(entity_id);
    Serial.print(": ");
    Serial.println(http_code);
  }

  http.end();
  return ergebnis;
}

// ----------------------------------------------------------------------------
//  SCHALTER-SEITE ZEICHNEN
//  Bei view_index == 4 aus bildschirm_komplett_neu_zeichnen() aufrufen
// ----------------------------------------------------------------------------
void schalterseite_zeichnen() {
  for (int i = 0; i < 6; i++) {
    SchalterKachel &k = schalter_kacheln[i];

    uint16_t grundfarbe = k.zustand_an ? FARBE_SCHALTER_AN : FARBE_SCHALTER_AUS;
    uint16_t rahmenfarbe = (i == schalter_gedrueckt_index) ? FARBE_RAHMEN_GEDRUECKT : FARBE_RAHMEN;

    tft.fillRoundRect(k.x, k.y, k.breite, k.hoehe, 8, grundfarbe);
    tft.drawRoundRect(k.x, k.y, k.breite, k.hoehe, 8, rahmenfarbe);
    if (i == schalter_gedrueckt_index) {
      tft.drawRoundRect(k.x + 1, k.y + 1, k.breite - 2, k.hoehe - 2, 7, FARBE_RAHMEN_GEDRUECKT);
    }

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, grundfarbe);
    tft.drawString(k.name, k.x + k.breite / 2, k.y + k.hoehe / 2 - 10, 2);

    tft.drawString(k.zustand_an ? "AN" : "AUS", k.x + k.breite / 2, k.y + k.hoehe / 2 + 15, 1);
  }
}

// ----------------------------------------------------------------------------
//  TOUCH-BEHANDLUNG FUER DIE SCHALTER-SEITE
//  In touch_abfragen() aufrufen, wenn view_index == 4
// ----------------------------------------------------------------------------
void schalterseite_touch_behandeln() {
  for (int i = 0; i < 6; i++) {
    SchalterKachel &k = schalter_kacheln[i];
    if (touch_x >= k.x && touch_x <= k.x + k.breite &&
        touch_y >= k.y && touch_y <= k.y + k.hoehe) {

      schalter_gedrueckt_index = i;
      schalter_gedrueckt_zeit = millis();

      bool hat_entity = (k.entity_id != nullptr && strlen(k.entity_id) > 0);

      if (hat_entity) {
        // Gedrueckt-Rahmen sofort zeigen, da der HTTP-Aufruf kurz dauert
        schalterseite_zeichnen();

        bool erfolg = ha_schalter_umschalten(k.entity_id);
        if (erfolg && k.hat_dauerzustand) {
          // tatsaechlichen Zustand zurueckholen, falls moeglich
          int zustand = ha_schalter_zustand_holen(k.entity_id);
          if (zustand != -1) k.zustand_an = (zustand == 1);
          else k.zustand_an = !k.zustand_an;
        }
      } else if (k.hat_dauerzustand) {
        // Platzhalter ohne Entity-ID: nur lokal umschalten
        k.zustand_an = !k.zustand_an;
      }

      schalterseite_zeichnen();
      return;
    }
  }
}

// ----------------------------------------------------------------------------
//  GEDRUECKT-RAHMEN NACH KURZER ZEIT WIEDER ENTFERNEN
//  Regelmaessig in loop() aufrufen, wenn view_index == 4
// ----------------------------------------------------------------------------
void schalterseite_blink_zuruecksetzen() {
  if (schalter_gedrueckt_index != -1 &&
      millis() - schalter_gedrueckt_zeit > SCHALTER_GEDRUECKT_ANZEIGEDAUER) {
    schalter_gedrueckt_index = -1;
    schalterseite_zeichnen();
  }
}

// ----------------------------------------------------------------------------
//  ZUSTAENDE AUS HOME ASSISTANT AKTUALISIEREN
//  Fragt jede Kachel mit Entity-ID und Dauerzustand ab
// ----------------------------------------------------------------------------
void schalterzustaende_aktualisieren() {
  for (int i = 0; i < 6; i++) {
    SchalterKachel &k = schalter_kacheln[i];
    if (!k.hat_dauerzustand) continue;
    if (k.entity_id == nullptr || strlen(k.entity_id) == 0) continue;

    int zustand = ha_schalter_zustand_holen(k.entity_id);
    if (zustand != -1) k.zustand_an = (zustand == 1);
  }
}

// ----------------------------------------------------------------------------
//  PERIODISCHE AKTUALISIERUNG - IN loop() AUFRUFEN, WENN view_index == 4
//  Zeichnet nur neu, wenn sich ein Zustand tatsaechlich geaendert hat
// ----------------------------------------------------------------------------
void schalterseite_periodisch_aktualisieren() {
  unsigned long jetzt = millis();
  if (jetzt - schalter_letzte_aktualisierung < SCHALTER_AKTUALISIERUNG_MS) return;
  schalter_letzte_aktualisierung = jetzt;

  bool alte_zustaende[6];
  for (int i = 0; i < 6; i++) alte_zustaende[i] = schalter_kacheln[i].zustand_an;

  schalterzustaende_aktualisieren();

  bool geaendert = false;
  for (int i = 0; i < 6; i++) {
    if (alte_zustaende[i] != schalter_kacheln[i].zustand_an) geaendert = true;
  }
  if (geaendert) schalterseite_zeichnen();
}