// ============================================================================
//  TEMPERATUREN-SEITE (view_index == 1)
//  6 Kacheln, 2 Reihen zu 3: Wohnzimmer, Schlafzimmer, Badezimmer,
//  Balkon, Serverschrank, Kinderzimmer
//  Nur Wohnzimmer und Schlafzimmer haben aktuell echte Sensordaten,
//  die anderen vier sind vorbereitete Platzhalter ohne Wert.
// ============================================================================

// ----------------------------------------------------------------------------
//  EINSTELLUNGSBEREICH - SCHWELLENWERTE PRO KACHEL
//  Je Kachel: untere Schwelle (Blau->Gruen) und obere Schwelle (Gruen->Rot)
//  Hier individuell fuer jeden Raum anpassen, besonders wichtig fuer
//  Balkon und Serverschrank.
// ----------------------------------------------------------------------------

float SCHWELLE_UNTEN_WOHNZIMMER   = 19.0;
float SCHWELLE_OBEN_WOHNZIMMER    = 25.0;

float SCHWELLE_UNTEN_SCHLAFZIMMER = 16.0;
float SCHWELLE_OBEN_SCHLAFZIMMER  = 22.0;

float SCHWELLE_UNTEN_BADEZIMMER   = 18.0;
float SCHWELLE_OBEN_BADEZIMMER    = 26.0;

float SCHWELLE_UNTEN_BALKON       = 0.0;
float SCHWELLE_OBEN_BALKON        = 30.0;

float SCHWELLE_UNTEN_SERVERSCHRANK = 15.0;
float SCHWELLE_OBEN_SERVERSCHRANK  = 35.0;

float SCHWELLE_UNTEN_KINDERZIMMER = 19.0;
float SCHWELLE_OBEN_KINDERZIMMER  = 24.0;

// ----------------------------------------------------------------------------
//  FARBEN FUER DIE TEMPERATURKACHELN (Grundfarbe je Raum, kraeftig/unterschiedlich)
// ----------------------------------------------------------------------------
#define FARBE_TEMP_WOHNZIMMER    tft.color565(40, 90, 150)
#define FARBE_TEMP_SCHLAFZIMMER  tft.color565(120, 60, 130)
#define FARBE_TEMP_BADEZIMMER    tft.color565(30, 140, 140)
#define FARBE_TEMP_BALKON        tft.color565(60, 130, 70)
#define FARBE_TEMP_SERVERSCHRANK tft.color565(150, 90, 30)
#define FARBE_TEMP_KINDERZIMMER  tft.color565(150, 60, 90)

// Ampelfarben fuer den Temperaturwert selbst (Blau/Gruen/Rot je nach Schwelle)
#define FARBE_TEMP_KALT tft.color565(80, 160, 255)
#define FARBE_TEMP_NORMAL tft.color565(120, 230, 120)
#define FARBE_TEMP_WARM tft.color565(255, 90, 90)

// ----------------------------------------------------------------------------
//  DATENSTRUKTUR EINER TEMPERATUR-KACHEL
// ----------------------------------------------------------------------------
struct TemperaturKachel {
  int x, y, breite, hoehe;
  uint16_t farbe;
  const char* name;
  bool hat_sensor;       // false = Platzhalter ohne echten Wert
  float wert_temp;       // aktueller Temperaturwert (nur gueltig wenn hat_sensor)
  float wert_feuchte;    // aktueller Feuchtewert (nur gueltig wenn hat_sensor)
  float schwelle_unten;
  float schwelle_oben;
};

TemperaturKachel temperatur_kacheln[6];

// ----------------------------------------------------------------------------
//  LAYOUT AUFBAUEN (einmalig beim Start aufrufen, z.B. in setup())
// ----------------------------------------------------------------------------
void temperaturseite_layout_aufbauen() {
  int tile_w = 95;
  int tile_h = 85;
  int gap_x = 8;
  int gap_y = 10;
  int start_x = (SCREEN_W - (tile_w * 3 + gap_x * 2)) / 2;
  int start_y = HEADER_HOEHE + 12;

  // Reihe 1
  temperatur_kacheln[0] = { start_x, start_y, tile_w, tile_h,
    FARBE_TEMP_WOHNZIMMER, "Wohnzimmer", true, 0, 0,
    SCHWELLE_UNTEN_WOHNZIMMER, SCHWELLE_OBEN_WOHNZIMMER };

  temperatur_kacheln[1] = { start_x + (tile_w + gap_x), start_y, tile_w, tile_h,
    FARBE_TEMP_SCHLAFZIMMER, "Schlafzimmer", true, 0, 0,
    SCHWELLE_UNTEN_SCHLAFZIMMER, SCHWELLE_OBEN_SCHLAFZIMMER };

  temperatur_kacheln[2] = { start_x + (tile_w + gap_x) * 2, start_y, tile_w, tile_h,
    FARBE_TEMP_BADEZIMMER, "Badezimmer", false, 0, 0,
    SCHWELLE_UNTEN_BADEZIMMER, SCHWELLE_OBEN_BADEZIMMER };

  // Reihe 2
  int y2 = start_y + tile_h + gap_y;
  temperatur_kacheln[3] = { start_x, y2, tile_w, tile_h,
    FARBE_TEMP_BALKON, "Balkon", false, 0, 0,
    SCHWELLE_UNTEN_BALKON, SCHWELLE_OBEN_BALKON };

  temperatur_kacheln[4] = { start_x + (tile_w + gap_x), y2, tile_w, tile_h,
    FARBE_TEMP_SERVERSCHRANK, "Serverschrank", false, 0, 0,
    SCHWELLE_UNTEN_SERVERSCHRANK, SCHWELLE_OBEN_SERVERSCHRANK };

  temperatur_kacheln[5] = { start_x + (tile_w + gap_x) * 2, y2, tile_w, tile_h,
    FARBE_TEMP_KINDERZIMMER, "Kinderzimmer", false, 0, 0,
    SCHWELLE_UNTEN_KINDERZIMMER, SCHWELLE_OBEN_KINDERZIMMER };
}

// ----------------------------------------------------------------------------
//  SENSORWERTE AKTUALISIEREN
//  TODO: hier die echten Werte eintragen, sobald die Anbindung an
//  Home Assistant (z.B. per API oder MQTT) steht. Aktuell Platzhalter-Nullen.
// ----------------------------------------------------------------------------
void temperaturwerte_aktualisieren() {
  // Beispiel, sobald Anbindung existiert:
  // temperatur_kacheln[0].wert_temp = ha_wert_wohnzimmer_temp();
  // temperatur_kacheln[0].wert_feuchte = ha_wert_wohnzimmer_feuchte();
  // temperatur_kacheln[1].wert_temp = ha_wert_schlafzimmer_temp();
  // temperatur_kacheln[1].wert_feuchte = ha_wert_schlafzimmer_feuchte();
}

// ----------------------------------------------------------------------------
//  FARBE FUER EINEN TEMPERATURWERT ANHAND DER SCHWELLEN BESTIMMEN
// ----------------------------------------------------------------------------
uint16_t temperatur_ampelfarbe(float wert, float unten, float oben) {
  if (wert <= unten) return FARBE_TEMP_KALT;
  if (wert >= oben) return FARBE_TEMP_WARM;
  return FARBE_TEMP_NORMAL;
}

// ----------------------------------------------------------------------------
//  TEMPERATURSEITE ZEICHNEN
//  Bei view_index == 1 aus bildschirm_komplett_neu_zeichnen() aufrufen
// ----------------------------------------------------------------------------
void temperaturseite_zeichnen() {
  for (int i = 0; i < 6; i++) {
    TemperaturKachel &k = temperatur_kacheln[i];

    tft.fillRoundRect(k.x, k.y, k.breite, k.hoehe, 8, k.farbe);
    tft.drawRoundRect(k.x, k.y, k.breite, k.hoehe, 8, FARBE_RAHMEN);

    int mitte_x = k.x + k.breite / 2;

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, k.farbe);
    tft.drawString(k.name, mitte_x, k.y + 16, 1);

    if (k.hat_sensor) {
      uint16_t ampelfarbe = temperatur_ampelfarbe(k.wert_temp, k.schwelle_unten, k.schwelle_oben);
      tft.setTextColor(ampelfarbe, k.farbe);
      char temp_text[12];
      snprintf(temp_text, sizeof(temp_text), "%.1f C", k.wert_temp);
      tft.drawString(temp_text, mitte_x, k.y + 42, 2);

      tft.setTextColor(FARBE_TEXT, k.farbe);
      char feuchte_text[10];
      snprintf(feuchte_text, sizeof(feuchte_text), "%.0f %%", k.wert_feuchte);
      tft.drawString(feuchte_text, mitte_x, k.y + 66, 1);
    } else {
      // Platzhalter-Kachel ohne echten Sensor
      tft.setTextColor(tft.color565(200, 200, 200), k.farbe);
      tft.drawString("-- C", mitte_x, k.y + 42, 2);
      tft.drawString("kein Sensor", mitte_x, k.y + 66, 1);
    }
  }
}