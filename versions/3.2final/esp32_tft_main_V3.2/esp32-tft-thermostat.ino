// ============================================================================
//  THERMOSTAT-SEITE (view_index == 8)
//  Fritz!DECT 302 über Home Assistant (climate.*)
//  Layout: links Raum-Umschaltung, rechts Kreis-Thermostat + Schnellaktionen
// ============================================================================

#include <HTTPClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <math.h>
#include <string.h>
#include "esp32-tft-thermostat.h"

// Entity-IDs (Home Assistant)
const char* THERMO_ENTITY_WZ = "climate.wohnzimmer_fritzheizungwohnzimmer";
const char* THERMO_ENTITY_SZ = "climate.schlafzimmer_fritzheizungschlafzimmer";
// Fenster (optional – wenn Entity fehlt, bleibt Anzeige "unbekannt")
const char* THERMO_WINDOW_WZ = "binary_sensor.heizung_wohnzimmer_window_open";
const char* THERMO_WINDOW_SZ = "binary_sensor.heizung_schlafzimmer_window_open";

#define THERMO_RAUM_WZ 0
#define THERMO_RAUM_SZ 1

#define THERMO_TEMP_MIN 5.0f
#define THERMO_TEMP_MAX 30.0f
#define THERMO_TEMP_STEP 0.5f

// Layout (Querformat 320x240)
#define THERMO_SIDEBAR_W 64
#define THERMO_BTN_H     44

ThermoRaum thermo_raeume[2];
int thermo_raum_aktiv = THERMO_RAUM_WZ;
bool thermo_dragging = false;
float thermo_drag_soll = 22.0f;
unsigned long thermo_letzte_ha = 0;
#define THERMO_POLL_MS 8000

// Kreis-Geometrie (rechts vom Sidebar)
int thermo_cx, thermo_cy, thermo_r;

// ----------------------------------------------------------------------------
void thermo_init_raeume() {
  memset(&thermo_raeume[0], 0, sizeof(ThermoRaum) * 2);
  thermo_raeume[0].name = "Wohnzimmer";
  thermo_raeume[0].entity_id = THERMO_ENTITY_WZ;
  thermo_raeume[0].window_entity = THERMO_WINDOW_WZ;
  // gleiche Sensoren wie Temperatur-Seite (Fallback, wenn Climate keine Ist-Temp hat)
  thermo_raeume[0].ist_sensor = "sensor.esp01s_2_temperatur";
  thermo_raeume[0].ist_temp = NAN;
  thermo_raeume[0].soll_temp = 22.0f;
  thermo_raeume[0].aus = true;
  thermo_raeume[1].name = "Schlafzimmer";
  thermo_raeume[1].entity_id = THERMO_ENTITY_SZ;
  thermo_raeume[1].window_entity = THERMO_WINDOW_SZ;
  thermo_raeume[1].ist_sensor = "sensor.esp01s_7_temperatur";
  thermo_raeume[1].ist_temp = NAN;
  thermo_raeume[1].soll_temp = 20.0f;
  thermo_raeume[1].aus = true;
  thermo_raum_aktiv = THERMO_RAUM_WZ;
  thermo_dragging = false;
  thermo_cx = THERMO_SIDEBAR_W + (SCREEN_W - THERMO_SIDEBAR_W) / 2;
  thermo_cy = HEADER_HOEHE + 68;
  thermo_r = 46;
}

// ----------------------------------------------------------------------------
//  HA: climate State lesen
// ----------------------------------------------------------------------------
// Hilfsparser: Zahl hinter "key": aus Roh-JSON (Fallback ohne ArduinoJson-Filter)
static bool thermo_json_zahl(const String& payload, const char* key, float* out) {
  if (out == nullptr || key == nullptr) return false;
  String nadel = String("\"") + key + "\":";
  int i = payload.indexOf(nadel);
  if (i < 0) return false;
  i += nadel.length();
  while (i < (int)payload.length() && (payload[i] == ' ' || payload[i] == '\t')) i++;
  // null / fehlender Wert
  if (i < (int)payload.length() && payload[i] == 'n') return false;
  char buf[24];
  int n = 0;
  while (i < (int)payload.length() && n < 23) {
    char c = payload[i];
    if ((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+') {
      buf[n++] = c;
      i++;
    } else break;
  }
  if (n == 0) return false;
  buf[n] = 0;
  *out = atof(buf);
  return true;
}

static bool thermo_json_string(const String& payload, const char* key, char* out, size_t outlen) {
  if (out == nullptr || outlen < 2 || key == nullptr) return false;
  out[0] = 0;
  String nadel = String("\"") + key + "\":\"";
  int i = payload.indexOf(nadel);
  if (i < 0) return false;
  i += nadel.length();
  size_t n = 0;
  while (i < (int)payload.length() && n + 1 < outlen) {
    char c = payload[i++];
    if (c == '"') break;
    if (c == '\\' && i < (int)payload.length()) c = payload[i++];
    out[n++] = c;
  }
  out[n] = 0;
  return n > 0;
}

bool thermo_ha_state_lesen(ThermoRaum& r) {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (strcmp(HA_TOKEN, "DEIN_HA_LONG_LIVED_TOKEN") == 0) return false;

  String url = String(HA_BASE_URL) + "/api/states/" + r.entity_id;
  HTTPClient http;
  http.setTimeout(4000);
  http.begin(url);
  http.addHeader("Authorization", String("Bearer ") + HA_TOKEN);

  int code = http.GET();
  if (code != 200) {
    http.end();
    Serial.printf("Thermo HA GET %s -> HTTP %d\n", r.entity_id, code);
    return false;
  }
  String payload = http.getString();
  http.end();

  // 1) Robust: Roh-JSON – exakte Keys (nicht Teilstring)
  float ist = NAN, soll = NAN;
  bool hat_ist = thermo_json_zahl(payload, "current_temperature", &ist);
  if (!hat_ist) hat_ist = thermo_json_zahl(payload, "current_temp", &ist);
  if (!hat_ist) hat_ist = thermo_json_zahl(payload, "local_temperature", &ist);
  if (!hat_ist) hat_ist = thermo_json_zahl(payload, "ambient_temperature", &ist);

  // Soll: "temperature" darf nicht "current_temperature" matchen – Parser nutzt "\"temperature\":"
  bool hat_soll = thermo_json_zahl(payload, "temperature", &soll);
  if (!hat_soll) hat_soll = thermo_json_zahl(payload, "target_temp_high", &soll);
  if (!hat_soll) hat_soll = thermo_json_zahl(payload, "target_temperature", &soll);

  char st[24] = "";
  thermo_json_string(payload, "state", st, sizeof(st));
  if (st[0] == 0) {
    int si = payload.indexOf("\"state\":\"");
    if (si >= 0) {
      si += 9;
      int n = 0;
      while (si < (int)payload.length() && n < 23 && payload[si] != '"') st[n++] = payload[si++];
      st[n] = 0;
    }
  }

  char action[24] = "";
  thermo_json_string(payload, "hvac_action", action, sizeof(action));
  char preset[16] = "";
  if (!thermo_json_string(payload, "preset_mode", preset, sizeof(preset))) {
    preset[0] = 0;
  }

  // Debug: welche temp-Keys stecken in der Antwort?
  static unsigned long last_dump = 0;
  if (millis() - last_dump > 30000) {
    last_dump = millis();
    Serial.printf("Thermo payload len=%d entity=%s\n", payload.length(), r.entity_id);
    int pos = 0;
    int found = 0;
    while (found < 12 && pos < (int)payload.length()) {
      int t = payload.indexOf("temp", pos);
      if (t < 0) break;
      int from = t > 24 ? t - 24 : 0;
      int to = t + 40;
      if (to > (int)payload.length()) to = payload.length();
      Serial.printf("  ..%s..\n", payload.substring(from, to).c_str());
      pos = t + 4;
      found++;
    }
  }

  // 2) ArduinoJson mit Filter (klein, zuverlässig bei grossen Responses)
  if (!hat_ist || !hat_soll || st[0] == 0 || action[0] == 0) {
    StaticJsonDocument<192> filter;
    filter["state"] = true;
    filter["attributes"]["current_temperature"] = true;
    filter["attributes"]["temperature"] = true;
    filter["attributes"]["hvac_action"] = true;
    filter["attributes"]["preset_mode"] = true;
    filter["attributes"]["window_open"] = true;
    filter["attributes"]["local_temperature"] = true;

    StaticJsonDocument<768> doc;
    DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
    if (!err) {
      if (st[0] == 0) {
        const char* s = doc["state"] | "";
        strncpy(st, s, sizeof(st) - 1);
      }
      if (!hat_ist && !doc["attributes"]["current_temperature"].isNull()) {
        ist = doc["attributes"]["current_temperature"].as<float>();
        hat_ist = !isnan(ist);
      }
      if (!hat_ist && !doc["attributes"]["local_temperature"].isNull()) {
        ist = doc["attributes"]["local_temperature"].as<float>();
        hat_ist = !isnan(ist);
      }
      if (!hat_soll && !doc["attributes"]["temperature"].isNull()) {
        soll = doc["attributes"]["temperature"].as<float>();
        hat_soll = !isnan(soll);
      }
      if (action[0] == 0) {
        const char* a = doc["attributes"]["hvac_action"] | "";
        strncpy(action, a, sizeof(action) - 1);
      }
      if (preset[0] == 0 && !doc["attributes"]["preset_mode"].isNull()) {
        const char* pm = doc["attributes"]["preset_mode"] | "";
        strncpy(preset, pm, sizeof(preset) - 1);
      }
      if (!doc["attributes"]["window_open"].isNull()) {
        r.fenster_bekannt = true;
        JsonVariant v = doc["attributes"]["window_open"];
        if (v.is<bool>()) r.fenster_offen = v.as<bool>();
        else {
          const char* ws = v.as<const char*>();
          r.fenster_offen = (ws && (strcmp(ws, "on") == 0 || strcmp(ws, "true") == 0 || strcmp(ws, "open") == 0));
        }
      }
    } else {
      Serial.printf("Thermo JSON filter err %s: %s\n", r.entity_id, err.c_str());
    }
  }

  // 3) Fallback: Raumfühler von der Temperatur-Seite (ESP-Sensor)
  if (!hat_ist && r.ist_sensor != nullptr && r.ist_sensor[0] != '\0') {
    String surl = String(HA_BASE_URL) + "/api/states/" + r.ist_sensor;
    HTTPClient http2;
    http2.setTimeout(3000);
    http2.begin(surl);
    http2.addHeader("Authorization", String("Bearer ") + HA_TOKEN);
    int c2 = http2.GET();
    if (c2 == 200) {
      String sp = http2.getString();
      // sensor: state ist der Zahlenwert als String
      char sstate[24] = "";
      if (thermo_json_string(sp, "state", sstate, sizeof(sstate))) {
        ist = atof(sstate);
        if (!isnan(ist) && !(ist == 0.0f && sstate[0] != '0')) {
          hat_ist = true;
          Serial.printf("Thermo Ist-Fallback Sensor %s = %.1f\n", r.ist_sensor, (double)ist);
        } else if (sstate[0] != 0) {
          ist = atof(sstate);
          hat_ist = true;
          Serial.printf("Thermo Ist-Fallback Sensor %s = %.1f\n", r.ist_sensor, (double)ist);
        }
      }
    }
    http2.end();
  }

  r.aus = (strcmp(st, "off") == 0);
  r.heizt = (strcmp(action, "heating") == 0);
  if (!r.heizt && !r.aus && strcmp(st, "heat") == 0) {
    if (hat_ist && hat_soll && ist + 0.15f < soll) r.heizt = true;
    else if (action[0] == 0) r.heizt = true; // heat ohne action => als heizend anzeigen
  }

  if (hat_ist) r.ist_temp = ist;
  if (hat_soll) r.soll_temp = soll;
  strncpy(r.preset, preset, sizeof(r.preset) - 1);
  r.preset[sizeof(r.preset) - 1] = 0;

  r.daten_ok = hat_ist;
  r.letzte_aktualisierung = millis();
  Serial.printf("Thermo %s: ist=%.1f soll=%.1f state=%s action=%s preset=%s\n",
                r.entity_id,
                hat_ist ? (double)ist : -99.0,
                hat_soll ? (double)soll : -99.0,
                st, action, r.preset);
  return hat_ist || hat_soll;
}

bool thermo_ha_fenster_lesen(ThermoRaum& r) {
  if (r.window_entity == nullptr || r.window_entity[0] == '\0') return false;
  if (WiFi.status() != WL_CONNECTED) return false;
  if (strcmp(HA_TOKEN, "DEIN_HA_LONG_LIVED_TOKEN") == 0) return false;

  String url = String(HA_BASE_URL) + "/api/states/" + r.window_entity;
  HTTPClient http;
  http.setTimeout(2500);
  http.begin(url);
  http.addHeader("Authorization", String("Bearer ") + HA_TOKEN);
  int code = http.GET();
  if (code != 200) {
    http.end();
    return false;
  }
  String payload = http.getString();
  http.end();

  r.fenster_bekannt = true;
  if (payload.indexOf("\"state\":\"on\"") >= 0) {
    r.fenster_offen = true;
    return true;
  }
  if (payload.indexOf("\"state\":\"off\"") >= 0) {
    r.fenster_offen = false;
    return true;
  }
  // open/closed
  if (payload.indexOf("\"state\":\"open\"") >= 0) {
    r.fenster_offen = true;
    return true;
  }
  if (payload.indexOf("\"state\":\"closed\"") >= 0) {
    r.fenster_offen = false;
    return true;
  }
  return false;
}

bool thermo_ha_set_temp(const char* entity_id, float temp) {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (strcmp(HA_TOKEN, "DEIN_HA_LONG_LIVED_TOKEN") == 0) return false;

  String url = String(HA_BASE_URL) + "/api/services/climate/set_temperature";
  HTTPClient http;
  http.setTimeout(4000);
  http.begin(url);
  http.addHeader("Authorization", String("Bearer ") + HA_TOKEN);
  http.addHeader("Content-Type", "application/json");

  char body[128];
  snprintf(body, sizeof(body), "{\"entity_id\":\"%s\",\"temperature\":%.1f}", entity_id, (double)temp);
  int code = http.POST(body);
  http.end();
  return (code >= 200 && code < 300);
}

bool thermo_ha_set_hvac(const char* entity_id, const char* mode) {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (strcmp(HA_TOKEN, "DEIN_HA_LONG_LIVED_TOKEN") == 0) return false;

  String url = String(HA_BASE_URL) + "/api/services/climate/set_hvac_mode";
  HTTPClient http;
  http.setTimeout(4000);
  http.begin(url);
  http.addHeader("Authorization", String("Bearer ") + HA_TOKEN);
  http.addHeader("Content-Type", "application/json");

  char body[128];
  snprintf(body, sizeof(body), "{\"entity_id\":\"%s\",\"hvac_mode\":\"%s\"}", entity_id, mode);
  int code = http.POST(body);
  http.end();
  return (code >= 200 && code < 300);
}

bool thermo_ha_set_preset(const char* entity_id, const char* preset) {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (strcmp(HA_TOKEN, "DEIN_HA_LONG_LIVED_TOKEN") == 0) return false;
  if (entity_id == nullptr || preset == nullptr) return false;

  // Preset aktiviert typischerweise auch Heizen
  String url = String(HA_BASE_URL) + "/api/services/climate/set_preset_mode";
  HTTPClient http;
  http.setTimeout(4000);
  http.begin(url);
  http.addHeader("Authorization", String("Bearer ") + HA_TOKEN);
  http.addHeader("Content-Type", "application/json");

  char body[160];
  snprintf(body, sizeof(body), "{\"entity_id\":\"%s\",\"preset_mode\":\"%s\"}", entity_id, preset);
  int code = http.POST(body);
  http.end();
  return (code >= 200 && code < 300);
}

void thermo_daten_aktualisieren(bool force) {
  if (!force && (millis() - thermo_letzte_ha < THERMO_POLL_MS)) return;
  thermo_letzte_ha = millis();
  for (int i = 0; i < 2; i++) {
    thermo_ha_state_lesen(thermo_raeume[i]);
    thermo_ha_fenster_lesen(thermo_raeume[i]);
  }
}

// ----------------------------------------------------------------------------
//  Zeichnen: Arc (offener Kreis ca. 270°)
//  Winkel: 135° (unten links) bis 405°/45° (unten rechts), 0° = rechts, Uhrzeigersinn TFT
//  Wir zeichnen von startAngle bis endAngle mit TFT_eSPI drawArc falls vorhanden,
//  sonst Segment-Linien.
// ----------------------------------------------------------------------------
float thermo_temp_zu_winkel(float t) {
  // 5..30 °C → 135° .. 405° (270° Span)
  float n = (t - THERMO_TEMP_MIN) / (THERMO_TEMP_MAX - THERMO_TEMP_MIN);
  if (n < 0) n = 0;
  if (n > 1) n = 1;
  return 135.0f + n * 270.0f;
}

void thermo_arc_zeichnen(int cx, int cy, int r, float soll, bool heizt) {
  // Hintergrund-Bogen (grau)
  uint16_t bgArc = tft.color565(55, 62, 75);
  uint16_t fgArc = heizt ? tft.color565(230, 120, 40) : tft.color565(90, 150, 200);
  uint16_t knob = tft.color565(250, 250, 255);

  // Segmente alle 3°
  for (int a = 135; a <= 405; a += 3) {
    float rad1 = a * 0.0174532925f;
    float rad2 = (a + 3) * 0.0174532925f;
    int x1 = cx + (int)(cosf(rad1) * r);
    int y1 = cy + (int)(sinf(rad1) * r);
    int x2 = cx + (int)(cosf(rad2) * r);
    int y2 = cy + (int)(sinf(rad2) * r);
    tft.drawLine(x1, y1, x2, y2, bgArc);
    // dickerer Bogen: innere Linie
    int xi1 = cx + (int)(cosf(rad1) * (r - 4));
    int yi1 = cy + (int)(sinf(rad1) * (r - 4));
    int xi2 = cx + (int)(cosf(rad2) * (r - 4));
    int yi2 = cy + (int)(sinf(rad2) * (r - 4));
    tft.drawLine(xi1, yi1, xi2, yi2, bgArc);
  }

  float wEnd = thermo_temp_zu_winkel(soll);
  for (int a = 135; a <= (int)wEnd; a += 3) {
    float rad1 = a * 0.0174532925f;
    float rad2 = (a + 3) * 0.0174532925f;
    int x1 = cx + (int)(cosf(rad1) * r);
    int y1 = cy + (int)(sinf(rad1) * r);
    int x2 = cx + (int)(cosf(rad2) * r);
    int y2 = cy + (int)(sinf(rad2) * r);
    tft.drawLine(x1, y1, x2, y2, fgArc);
    int xi1 = cx + (int)(cosf(rad1) * (r - 4));
    int yi1 = cy + (int)(sinf(rad1) * (r - 4));
    int xi2 = cx + (int)(cosf(rad2) * (r - 4));
    int yi2 = cy + (int)(sinf(rad2) * (r - 4));
    tft.drawLine(xi1, yi1, xi2, yi2, fgArc);
  }

  // Knopf am Sollpunkt
  float wr = wEnd * 0.0174532925f;
  int kx = cx + (int)(cosf(wr) * (r - 2));
  int ky = cy + (int)(sinf(wr) * (r - 2));
  tft.fillCircle(kx, ky, 6, knob);
  tft.drawCircle(kx, ky, 6, fgArc);
}

void thermo_fenster_symbol(int x, int y, bool offen, bool bekannt) {
  const char* name = !bekannt ? "unbekannt" : offen ? "offen" : "geschlossen";
  char pfad[80];
  snprintf(pfad, sizeof(pfad), "/texturen/programme/thermostat/fenster_%s.bmp", name);
  if (grafik_zeichnen(pfad, x + 9, y + 8, 22, 18)) return;
  uint16_t col = bekannt ? (offen ? tft.color565(80, 180, 255) : tft.color565(140, 150, 165))
                         : tft.color565(90, 95, 110);
  // Fensterrahmen
  tft.drawRect(x, y, 18, 16, col);
  tft.drawLine(x + 9, y, x + 9, y + 15, col);
  tft.drawLine(x, y + 8, x + 17, y + 8, col);
  if (offen) {
    // leicht geöffnet: zweites Rechteck versetzt
    tft.drawRect(x + 4, y - 2, 18, 16, col);
  }
}

void thermo_sidebar_zeichnen() {
  int x0 = 0;
  int y0 = HEADER_HOEHE;
  tft.fillRect(x0, y0, THERMO_SIDEBAR_W, SCREEN_H - HEADER_HOEHE, tft.color565(22, 28, 38));
  tft.drawFastVLine(THERMO_SIDEBAR_W - 1, y0, SCREEN_H - HEADER_HOEHE, FARBE_RAHMEN);

  const char* labels[2] = { "Wohnz.", "Schlaf" };
  for (int i = 0; i < 2; i++) {
    int by = y0 + 10 + i * (THERMO_BTN_H + 10);
    bool sel = (thermo_raum_aktiv == i);
    uint16_t bg = sel ? tft.color565(50, 90, 130) : tft.color565(40, 48, 62);
    uint16_t br = sel ? tft.color565(120, 190, 255) : FARBE_RAHMEN;
    tft.fillRoundRect(4, by, THERMO_SIDEBAR_W - 10, THERMO_BTN_H, 8, bg);
    tft.drawRoundRect(4, by, THERMO_SIDEBAR_W - 10, THERMO_BTN_H, 8, br);
    // kleines Thermostat-Icon
    int icx = 4 + (THERMO_SIDEBAR_W - 10) / 2;
    int icy = by + 14;
    if (!grafik_zeichnen(sel ? "/texturen/programme/thermostat/thermostat_status_ausgewaehlt.bmp"
                             : "/texturen/programme/thermostat/thermostat_status_normal.bmp", icx, icy, 16, 16)) {
    tft.drawCircle(icx, icy, 7, FARBE_TEXT);
    tft.fillCircle(icx, icy, 3, sel ? tft.color565(255, 140, 40) : FARBE_TEXT);
    }
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bg);
    tft.drawString(labels[i], icx, by + THERMO_BTN_H - 12, 1);
  }
}

#define THERMO_PRESET_Y   (SCREEN_H - 62)
#define THERMO_ACTION_Y   (SCREEN_H - 32)
#define THERMO_BTN_ROW_H  26

static bool thermo_preset_ist(const ThermoRaum& r, const char* p) {
  if (r.preset[0] == 0 || p == nullptr) return false;
  if (strcasecmp(r.preset, p) == 0) return true;
  if (strcmp(p, "comfort") == 0 &&
      (strcasecmp(r.preset, "komfort") == 0 || strcasecmp(r.preset, "comfort") == 0))
    return true;
  return false;
}

void thermo_schnell_buttons(ThermoRaum& r) {
  // Screenshot 2: Zeile 1 = Eco / Komfort / Boost, Zeile 2 = Aus / Heizen
  int area_x = THERMO_SIDEBAR_W + 6;
  int area_w = SCREEN_W - THERMO_SIDEBAR_W - 12;
  int gap = 6;
  int bh = THERMO_BTN_ROW_H;

  int pby = THERMO_PRESET_Y;
  int pbw = (area_w - 2 * gap) / 3;
  const char* presets[] = { "eco", "comfort", "boost" };
  const char* labels[]  = { "Eco", "Komfort", "Boost" };

  for (int i = 0; i < 3; i++) {
    int bx = area_x + i * (pbw + gap);
    bool akt = thermo_preset_ist(r, presets[i]);
    uint16_t bg, br;
    if (i == 0) {
      bg = akt ? tft.color565(40, 120, 70) : tft.color565(40, 52, 58);
      br = akt ? tft.color565(80, 200, 120) : FARBE_RAHMEN;
    } else if (i == 1) {
      bg = akt ? tft.color565(180, 130, 30) : tft.color565(50, 48, 42);
      br = akt ? tft.color565(255, 190, 60) : FARBE_RAHMEN;
    } else {
      bg = akt ? tft.color565(40, 100, 150) : tft.color565(40, 50, 62);
      br = akt ? tft.color565(80, 180, 255) : FARBE_RAHMEN;
    }
    tft.fillRoundRect(bx, pby, pbw, bh, 7, bg);
    tft.drawRoundRect(bx, pby, pbw, bh, 7, br);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bg);
    tft.drawString(labels[i], bx + pbw / 2, pby + bh / 2, 1);
  }

  int by = THERMO_ACTION_Y;
  int bw = (area_w - gap) / 2;

  uint16_t aus_bg = r.aus ? tft.color565(90, 100, 115) : tft.color565(45, 52, 68);
  uint16_t aus_br = r.aus ? tft.color565(210, 215, 225) : FARBE_RAHMEN;
  tft.fillRoundRect(area_x, by, bw, bh, 7, aus_bg);
  tft.drawRoundRect(area_x, by, bw, bh, 7, aus_br);
  int px = area_x + 14;
  int py = by + bh / 2;
  tft.drawCircle(px, py + 1, 5, FARBE_TEXT);
  tft.fillRect(px - 1, py - 7, 3, 6, FARBE_TEXT);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(FARBE_TEXT, aus_bg);
  tft.drawString("Aus", area_x + 24, by + bh / 2, 2);

  int hx = area_x + bw + gap;
  bool heiz_akt = !r.aus && (r.heizt || thermo_preset_ist(r, "boost"));
  uint16_t heiz_bg = heiz_akt ? tft.color565(210, 95, 30)
                     : (!r.aus ? tft.color565(150, 70, 30) : tft.color565(50, 42, 40));
  uint16_t heiz_br = (!r.aus) ? tft.color565(255, 150, 50) : FARBE_RAHMEN;
  tft.fillRoundRect(hx, by, bw, bh, 7, heiz_bg);
  tft.drawRoundRect(hx, by, bw, bh, 7, heiz_br);
  int fx = hx + 12;
  int fy = by + bh / 2 + 2;
  tft.fillTriangle(fx, fy - 7, fx - 4, fy + 3, fx + 4, fy + 3, tft.color565(255, 210, 90));
  tft.fillCircle(fx, fy + 1, 2, tft.color565(255, 120, 40));
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(FARBE_TEXT, heiz_bg);
  tft.drawString("Heizen", hx + 22, by + bh / 2, 2);
}

void thermostat_seite_zeichnen() {
  // Hintergrund rechts
  tft.fillRect(THERMO_SIDEBAR_W, HEADER_HOEHE, SCREEN_W - THERMO_SIDEBAR_W,
               SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);
  thermo_sidebar_zeichnen();

  ThermoRaum& r = thermo_raeume[thermo_raum_aktiv];
  float soll = thermo_dragging ? thermo_drag_soll : r.soll_temp;

  // Titel
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  char titel[40];
  snprintf(titel, sizeof(titel), "Heizung %s", r.name);
  tft.drawString(titel, thermo_cx, HEADER_HOEHE + 4, 2);

  // Kreis
  thermo_arc_zeichnen(thermo_cx, thermo_cy, thermo_r, soll, !r.aus && r.heizt);

  // Status in der Mitte
  tft.setTextDatum(MC_DATUM);
  const char* status = r.aus ? "Aus" : (r.heizt ? "Heizen" : "Bereit");
  uint16_t stCol = r.aus ? tft.color565(150, 155, 165)
                         : (r.heizt ? tft.color565(255, 160, 60) : tft.color565(140, 190, 220));
  tft.setTextColor(stCol, FARBE_HINTERGRUND);
  tft.drawString(status, thermo_cx, thermo_cy - 22, 2);

  // Ist-Temperatur groß
  char istBuf[16];
  if (r.daten_ok && !isnan(r.ist_temp)) {
    snprintf(istBuf, sizeof(istBuf), "%.1f", (double)r.ist_temp);
    for (char* p = istBuf; *p; p++) if (*p == '.') *p = ',';
  } else {
    snprintf(istBuf, sizeof(istBuf), "--,-");
  }
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString(istBuf, thermo_cx - 6, thermo_cy + 2, 4);
  tft.setTextDatum(ML_DATUM);
  tft.drawString("C", thermo_cx + 28, thermo_cy - 2, 2);

  // Soll darunter
  char sollBuf[24];
  snprintf(sollBuf, sizeof(sollBuf), "Soll %.1f C", (double)soll);
  for (char* p = sollBuf; *p; p++) if (*p == '.') *p = ',';
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(tft.color565(160, 170, 185), FARBE_HINTERGRUND);
  tft.drawString(sollBuf, thermo_cx, thermo_cy + 26, 1);

  // Fenster-Status (über den Shortcut-Buttons)
  int fx = THERMO_SIDEBAR_W + 12;
  int fy = SCREEN_H - 84;
  thermo_fenster_symbol(fx, fy, r.fenster_offen, r.fenster_bekannt);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  const char* ftxt = !r.fenster_bekannt ? "Fenster ?"
                     : (r.fenster_offen ? "Fenster offen" : "Fenster zu");
  tft.drawString(ftxt, fx + 24, fy + 8, 1);

  thermo_schnell_buttons(r);
}

void thermostat_seite_oeffnen() {
  thermo_init_raeume();
  thermo_daten_aktualisieren(true);
  thermostat_seite_zeichnen();
}

// Winkel aus Touch relativ zum Zentrum
float thermo_touch_winkel(int tx, int ty) {
  float dx = (float)(tx - thermo_cx);
  float dy = (float)(ty - thermo_cy);
  float a = atan2f(dy, dx) * 57.2957795f; // -180..180
  if (a < 0) a += 360.0f;
  // Clamp auf 135..405 (405 = 45+360)
  if (a < 135.0f && a > 45.0f) {
    // tote Zone unten: nächstgelegenen Rand
    if (a < 90.0f) a = 45.0f;
    else a = 135.0f;
  }
  if (a <= 45.0f) a += 360.0f; // 0..45 → 360..405
  if (a < 135.0f) a = 135.0f;
  if (a > 405.0f) a = 405.0f;
  return a;
}

float thermo_winkel_zu_temp(float a) {
  float n = (a - 135.0f) / 270.0f;
  float t = THERMO_TEMP_MIN + n * (THERMO_TEMP_MAX - THERMO_TEMP_MIN);
  // 0.5-Schritte
  t = roundf(t * 2.0f) / 2.0f;
  if (t < THERMO_TEMP_MIN) t = THERMO_TEMP_MIN;
  if (t > THERMO_TEMP_MAX) t = THERMO_TEMP_MAX;
  return t;
}

void thermostat_touch_behandeln() {
  // Sidebar Raumwahl
  if (touch_x < THERMO_SIDEBAR_W) {
    int y0 = HEADER_HOEHE;
    for (int i = 0; i < 2; i++) {
      int by = y0 + 10 + i * (THERMO_BTN_H + 10);
      if (touch_y >= by && touch_y <= by + THERMO_BTN_H) {
        if (thermo_raum_aktiv != i) {
          thermo_raum_aktiv = i;
          thermo_dragging = false;
          vibe_kurz();
      buzzer_kurz();
          thermostat_seite_zeichnen();
        }
        return;
      }
    }
    return;
  }

  ThermoRaum& r = thermo_raeume[thermo_raum_aktiv];
  int area_x = THERMO_SIDEBAR_W + 6;
  int area_w = SCREEN_W - THERMO_SIDEBAR_W - 12;
  int gap = 6;
  int bh = THERMO_BTN_ROW_H;

  // Presets Eco / Komfort / Boost
  int pby = THERMO_PRESET_Y;
  int pbw = (area_w - 2 * gap) / 3;
  if (touch_y >= pby && touch_y <= pby + bh) {
    const char* presets[] = { "eco", "comfort", "boost" };
    for (int i = 0; i < 3; i++) {
      int bx = area_x + i * (pbw + gap);
      if (touch_x >= bx && touch_x <= bx + pbw) {
        vibe_kurz();
        buzzer_kurz();
        // Preset setzt Modus; HA schaltet i.d.R. auch HVAC
        if (thermo_ha_set_preset(r.entity_id, presets[i])) {
          strncpy(r.preset, presets[i], sizeof(r.preset) - 1);
          r.aus = false;
          led_fx_flash(80, 180, 255, 250);
        }
        // sicherheitshalber heat aktivieren
        thermo_ha_set_hvac(r.entity_id, "heat");
        delay(250);
        thermo_ha_state_lesen(r);
        thermostat_seite_zeichnen();
        return;
      }
    }
  }

  int by = THERMO_ACTION_Y;
  int bw = (area_w - gap) / 2;

  // Button Aus
  if (touch_y >= by && touch_y <= by + bh && touch_x >= area_x && touch_x <= area_x + bw) {
    vibe_kurz();
    buzzer_kurz();
    if (thermo_ha_set_hvac(r.entity_id, "off")) {
      r.aus = true;
      r.heizt = false;
      r.preset[0] = 0;
      led_fx_flash(200, 100, 20, 280);
    }
    delay(200);
    thermo_ha_state_lesen(r);
    thermostat_seite_zeichnen();
    return;
  }

  // Button Heizen
  int hx = area_x + bw + gap;
  if (touch_y >= by && touch_y <= by + bh && touch_x >= hx && touch_x <= hx + bw) {
    vibe_kurz();
    buzzer_kurz();
    if (thermo_ha_set_hvac(r.entity_id, "heat")) {
      r.aus = false;
      r.heizt = true;
      led_fx_flash(255, 120, 30, 280);
    }
    thermo_ha_set_temp(r.entity_id, r.soll_temp);
    delay(200);
    thermo_ha_state_lesen(r);
    thermostat_seite_zeichnen();
    return;
  }

  // Arc / Feinjustage: Ring um thermo_cx/cy
  int dx = touch_x - thermo_cx;
  int dy = touch_y - thermo_cy;
  int dist2 = dx * dx + dy * dy;
  int rMin = (thermo_r - 18) * (thermo_r - 18);
  int rMax = (thermo_r + 16) * (thermo_r + 16);
  if (dist2 >= rMin && dist2 <= rMax) {
    float a = thermo_touch_winkel(touch_x, touch_y);
    float t = thermo_winkel_zu_temp(a);
    thermo_dragging = true;
    thermo_drag_soll = t;
    // live neu zeichnen (nur Kreisbereich grob)
    thermostat_seite_zeichnen();
    // beim Loslassen wird in loop mit thermo_touch_ende gesetzt – hier sofort senden
    r.soll_temp = t;
    thermo_ha_set_temp(r.entity_id, t);
    if (r.aus) {
      thermo_ha_set_hvac(r.entity_id, "heat");
      r.aus = false;
    }
    vibe_kurz();
      buzzer_kurz();
    thermo_dragging = false;
    delay(150);
    thermo_ha_state_lesen(r);
    thermostat_seite_zeichnen();
  }
}

void thermostat_loop_tick() {
  if (view_index != 8) return;
  if (millis() - thermo_letzte_ha >= THERMO_POLL_MS) {
    float alt_ist = thermo_raeume[thermo_raum_aktiv].ist_temp;
    bool alt_heiz = thermo_raeume[thermo_raum_aktiv].heizt;
    bool alt_aus = thermo_raeume[thermo_raum_aktiv].aus;
    bool alt_fen = thermo_raeume[thermo_raum_aktiv].fenster_offen;
    thermo_daten_aktualisieren(true);
    ThermoRaum& r = thermo_raeume[thermo_raum_aktiv];
    if (r.ist_temp != alt_ist || r.heizt != alt_heiz || r.aus != alt_aus || r.fenster_offen != alt_fen) {
      thermostat_seite_zeichnen();
    }
  }
}
