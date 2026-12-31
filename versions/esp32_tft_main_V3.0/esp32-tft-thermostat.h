// ============================================================================
//  Thermostat-Typen (Header, damit Arduino-Prototypen den Struct kennen)
// ============================================================================
#pragma once

struct ThermoRaum {
  const char* name;
  const char* entity_id;
  const char* window_entity;
  const char* ist_sensor;   // Fallback-Raumfühler (ESP), falls Climate keine Ist-Temp liefert
  float ist_temp;
  float soll_temp;
  bool heizt;
  bool aus;
  bool fenster_offen;
  bool fenster_bekannt;
  bool daten_ok;
  char preset[16];   // eco / comfort / boost / none / ...
  unsigned long letzte_aktualisierung;
};

void thermo_init_raeume();
void thermo_daten_aktualisieren(bool force);
void thermostat_seite_zeichnen();
void thermostat_seite_oeffnen();
void thermostat_touch_behandeln();
void thermostat_loop_tick();
