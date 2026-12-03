// ============================================================================
//  WETTER-SEITE (view_index == 2)
//  Eigene Datei: esp32_tft_wetter.ino
//  Zeigt aktuelle Wetterdaten der Station Duesseldorf-Bilk (DWD):
//  Symbol farbig, Temperatur, Zustand, Luftfeuchtigkeit, Wind, Luftdruck.
//  Datenquelle: TODO - Anbindung an Home Assistant (API/MQTT) noch offen,
//  bis dahin liefern die Variablen unten Platzhalterwerte.
// ============================================================================

// ----------------------------------------------------------------------------
//  AKTUELLE WETTERWERTE (werden spaeter von Home Assistant befuellt)
//  TODO: hier echte Werte eintragen, sobald HA-Anbindung steht
// ----------------------------------------------------------------------------
float wetter_temperatur = 0.0;
float wetter_luftfeuchte = 0.0;
float wetter_wind = 0.0;
float wetter_luftdruck = 0.0;
String wetter_zustand = "cloudy";   // moegliche Werte siehe Zuordnung unten

// ----------------------------------------------------------------------------
//  ZUSTANDS-ZUORDNUNG: HA-Zustand -> Anzeigetext, Symbol, Farbe
//  Die Symbole sind einfache, mit TFT_eSPI gezeichnete Formen
//  (kein Icon-Font noetig, dadurch unabhaengig von zusaetzlichen Bibliotheken)
// ----------------------------------------------------------------------------

struct WetterZustand {
  const char* schluessel;   // HA-Zustandswert
  const char* anzeigetext;
  uint16_t farbe;
};

WetterZustand wetter_zustaende[] = {
  { "sunny",          "Sonnig",             0 },  // Farben werden zur Laufzeit per color565 gesetzt (siehe unten)
  { "clear-night",     "Klar",               0 },
  { "partlycloudy",    "Teils bewoelkt",     0 },
  { "cloudy",           "Bewoelkt",           0 },
  { "rainy",            "Regen",              0 },
  { "pouring",          "Starkregen",         0 },
  { "snowy",             "Schnee",             0 },
  { "snowy-rainy",       "Schneeregen",        0 },
  { "fog",                "Nebel",              0 },
  { "windy",               "Windig",             0 },
  { "lightning",            "Gewitter",           0 },
  { "lightning-rainy",       "Gewitter mit Regen", 0 },
  { "hail",                    "Hagel",              0 }
};
#define ANZAHL_WETTERZUSTAENDE 13

// ----------------------------------------------------------------------------
//  FARBE FUER EINEN WETTERZUSTAND ERMITTELN (zur Laufzeit, da tft.color565
//  erst nach tft.init() nutzbar ist)
// ----------------------------------------------------------------------------
uint16_t wetter_farbe_fuer_zustand(String zustand) {
  if (zustand == "sunny")              return tft.color565(255, 200, 0);
  if (zustand == "clear-night")        return tft.color565(180, 190, 255);
  if (zustand == "partlycloudy")       return tft.color565(230, 210, 120);
  if (zustand == "cloudy")             return tft.color565(200, 200, 200);
  if (zustand == "rainy")              return tft.color565(70, 150, 255);
  if (zustand == "pouring")            return tft.color565(30, 100, 255);
  if (zustand == "snowy")              return tft.color565(220, 240, 255);
  if (zustand == "snowy-rainy")        return tft.color565(150, 200, 255);
  if (zustand == "fog")                return tft.color565(170, 170, 180);
  if (zustand == "windy")              return tft.color565(120, 220, 200);
  if (zustand == "lightning")          return tft.color565(255, 230, 0);
  if (zustand == "lightning-rainy")    return tft.color565(255, 230, 0);
  if (zustand == "hail")               return tft.color565(180, 220, 255);
  return tft.color565(200, 200, 200);
}

String wetter_text_fuer_zustand(String zustand) {
  for (int i = 0; i < ANZAHL_WETTERZUSTAENDE; i++) {
    if (zustand == wetter_zustaende[i].schluessel) {
      return String(wetter_zustaende[i].anzeigetext);
    }
  }
  return "Unbekannt";
}

// ----------------------------------------------------------------------------
//  EINFACHES WETTERSYMBOL ZEICHNEN (gezeichnete Form statt Icon-Font)
//  mitte_x/mitte_y = Zentrum des Symbols, radius = ungefaehre Groesse
// ----------------------------------------------------------------------------
void wettersymbol_zeichnen(int mitte_x, int mitte_y, int radius, String zustand, uint16_t farbe) {
  if (zustand == "sunny") {
    tft.fillCircle(mitte_x, mitte_y, radius / 2, farbe);
    for (int winkel = 0; winkel < 360; winkel += 45) {
      float rad = winkel * 3.14159 / 180.0;
      int x1 = mitte_x + cos(rad) * (radius / 2 + 4);
      int y1 = mitte_y + sin(rad) * (radius / 2 + 4);
      int x2 = mitte_x + cos(rad) * (radius + 4);
      int y2 = mitte_y + sin(rad) * (radius + 4);
      tft.drawLine(x1, y1, x2, y2, farbe);
    }
  } else if (zustand == "clear-night") {
    tft.fillCircle(mitte_x, mitte_y, radius / 2, farbe);
    tft.fillCircle(mitte_x + radius / 3, mitte_y - radius / 4, radius / 2 - 2, FARBE_HINTERGRUND);
  } else if (zustand == "rainy" || zustand == "pouring" || zustand == "snowy-rainy") {
    tft.fillRoundRect(mitte_x - radius, mitte_y - radius / 3, radius * 2, radius / 2, 8, tft.color565(200, 200, 200));
    for (int i = -1; i <= 1; i++) {
      tft.drawLine(mitte_x + i * 10, mitte_y + radius / 4, mitte_x + i * 10 - 4, mitte_y + radius, farbe);
    }
  } else if (zustand == "snowy") {
    tft.fillRoundRect(mitte_x - radius, mitte_y - radius / 3, radius * 2, radius / 2, 8, tft.color565(200, 200, 200));
    for (int i = -1; i <= 1; i++) {
      tft.fillCircle(mitte_x + i * 10, mitte_y + radius / 2, 2, farbe);
    }
  } else if (zustand == "lightning" || zustand == "lightning-rainy") {
    tft.fillRoundRect(mitte_x - radius, mitte_y - radius / 3, radius * 2, radius / 2, 8, tft.color565(160, 160, 170));
    tft.fillTriangle(mitte_x - 4, mitte_y + radius / 4, mitte_x + 6, mitte_y + radius / 4, mitte_x - 2, mitte_y + radius, farbe);
  } else if (zustand == "fog") {
    for (int i = 0; i < 4; i++) {
      tft.drawFastHLine(mitte_x - radius, mitte_y - radius / 2 + i * 8, radius * 2, farbe);
    }
  } else if (zustand == "windy") {
    for (int i = 0; i < 3; i++) {
      tft.drawFastHLine(mitte_x - radius, mitte_y - radius / 2 + i * 10, radius * 2 - i * 10, farbe);
    }
  } else if (zustand == "hail") {
    tft.fillRoundRect(mitte_x - radius, mitte_y - radius / 3, radius * 2, radius / 2, 8, tft.color565(200, 200, 200));
    for (int i = -1; i <= 1; i++) {
      tft.fillCircle(mitte_x + i * 10, mitte_y + radius / 2, 3, farbe);
    }
  } else {
    // cloudy, partlycloudy, Standardfall: Wolke
    tft.fillRoundRect(mitte_x - radius, mitte_y - radius / 3, radius * 2, radius / 2, 8, farbe);
    tft.fillCircle(mitte_x - radius / 2, mitte_y - radius / 3, radius / 2, farbe);
    tft.fillCircle(mitte_x + radius / 3, mitte_y - radius / 2, radius / 2, farbe);
    if (zustand == "partlycloudy") {
      tft.fillCircle(mitte_x - radius - 6, mitte_y - radius, radius / 3, tft.color565(255, 200, 0));
    }
  }
}

// ----------------------------------------------------------------------------
//  WERTE AKTUALISIEREN
//  TODO: hier echte HA-Werte eintragen, sobald Anbindung steht
// ----------------------------------------------------------------------------
void wetterwerte_aktualisieren() {
  // Beispiel, sobald Anbindung existiert:
  // wetter_temperatur = ha_wert_wetter_temp();
  // wetter_luftfeuchte = ha_wert_wetter_feuchte();
  // wetter_wind = ha_wert_wetter_wind();
  // wetter_luftdruck = ha_wert_wetter_druck();
  // wetter_zustand = ha_wert_wetter_zustand();
}

// ----------------------------------------------------------------------------
//  WETTERSEITE ZEICHNEN
//  Bei view_index == 2 aus bildschirm_komplett_neu_zeichnen() aufrufen
// ----------------------------------------------------------------------------
void wetterseite_zeichnen() {
  int mitte_x = SCREEN_W / 2;

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("WETTER BILK", mitte_x, HEADER_HOEHE + 18, 2);

  uint16_t zustandsfarbe = wetter_farbe_fuer_zustand(wetter_zustand);
  String zustandstext = wetter_text_fuer_zustand(wetter_zustand);

  // Symbol links, Temperatur rechts daneben
  wettersymbol_zeichnen(90, HEADER_HOEHE + 65, 26, wetter_zustand, zustandsfarbe);

  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  char temp_text[12];
  snprintf(temp_text, sizeof(temp_text), "%.1f C", wetter_temperatur);
  tft.drawString(temp_text, 200, HEADER_HOEHE + 65, 4);

  // Zustandstext mittig
  tft.drawString(zustandstext, mitte_x, HEADER_HOEHE + 105, 2);

  // Detailwerte darunter
  char feuchte_text[32];
  snprintf(feuchte_text, sizeof(feuchte_text), "Luftfeuchtigkeit: %.0f %%", wetter_luftfeuchte);
  tft.drawString(feuchte_text, mitte_x, HEADER_HOEHE + 140, 1);

  char wind_text[24];
  snprintf(wind_text, sizeof(wind_text), "Wind: %.0f km/h", wetter_wind);
  tft.drawString(wind_text, mitte_x, HEADER_HOEHE + 162, 1);

  char druck_text[24];
  snprintf(druck_text, sizeof(druck_text), "Luftdruck: %.0f hPa", wetter_luftdruck);
  tft.drawString(druck_text, mitte_x, HEADER_HOEHE + 184, 1);
}