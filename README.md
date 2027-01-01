# TuriOS – ESP32 Touchscreen-Oberfläche

## Finale Versionsstände

- [3.0final](versions/3.0final/) enthält den finalen V3.0-Sketch und die zugehörigen SD-Grafiken.
- [3.1final](versions/3.1final/) enthält den finalen V3.1-Sketch, SD-Grafiken und die Grafikübersicht.

In jedem Ordner liegt der Arduino-Sketch im passenden Unterordner. Den Inhalt von sd/ auf die SD-Karte kopieren. Lokale Zugangsdaten, Konfigurationen und Spielstände sind ausgelassen.

## Bisherige Stände

TuriOS ist eine Touch-Oberfläche für einen ESP32 mit 2,8-Zoll-ILI9341-TFT (240×320 Pixel, im Querformat 320×240) und resistivem XPT2046-Touch. Dieser README beschreibt den neuesten vollständigen Stand **V3.0**. Der Snapshot mit Sketch und SD-Dateien liegt unter [`versions/esp32_tft_main_V3.0/`](versions/esp32_tft_main_V3.0/). Der ältere Sketch im Repository-Stamm ist weiterhin V2.5.

## Was seit V2.5 hinzugekommen ist

- **V2.6 – Thermostat:** Wohnzimmer und Schlafzimmer mit Home-Assistant-Anbindung, Solltemperatur, Heizmodus und Fensterstatus.
- **V2.7 – Turino:** Farmspiel mit einer größeren Welt und folgender Kamera, Feldern, Pflanzen, Brunnen und Gießkanne, Tieren, Laden, Versandkiste, Hausausbau, Energie und SD-Spielstand.
- **V2.8 – Icons:** zusätzliche SD-Icons für Menüs und Programme.
- **V2.9 – UI-Themes:** Auswahl von `dark`, `silber`, `blau`, `neon_gruen` und `neon_violett_cyan`. Die Kachel- und Startleisten-BMPs werden von SD geladen und die Auswahl wird gespeichert.
- **V3.0 – Bedienung und Webserver:** WLED-Namen-Eingabe mit vollständigen Tasten und funktionsfähigen Aktionsknöpfen; korrigiertes Layout der WLED-Steuerseite mit HTTP-Rückmeldung; kein doppeltes Neuzeichnen beim Öffnen der Spiele-, Einstellungen- und Programmeseiten; OTA-Hinweis zum benötigten `.bin`-Format; Upload neuer oder ersetzender Dateien direkt im SD-Dateibrowser. Die Themes lassen sich global sowie für Statusleiste, Kacheln und Hintergrund getrennt schalten. Menükacheln sind einheitlich 68×78 Pixel groß; Einstellungen haben deshalb zwei Seiten. 24-Bit-Hintergrund-BMPs (320×218) können aus `/ui/hintergrundbilder/` geladen werden.

Eine ausführliche Liste steht im [V3.0-Changelog](versions/esp32_tft_main_V3.0/CHANGELOG.md). Die verfügbaren Snapshots sind in der [Versionsübersicht](versions/README.md) aufgeführt.

## Funktionen in V3.0

| Bereich | Inhalt |
| --- | --- |
| Oberfläche | Hauptmenü, Spiele-, Programme- und Einstellungsseiten, Statusleiste und Touch-Steuerung |
| Themes | fünf Themes; globaler Schalter und separate Schalter für Statusleiste, Kacheln und Hintergrund; Auswahl bleibt in `/config.txt` gespeichert |
| Spiele | Snake, Rohr, Tycoon, Sudoku, Memory, Vier Gewinnt, Air Hockey, Tetris, Breakout, Tic-Tac-Toe und Turino |
| Programme | Paint, Rechner, Stoppuhr, Timer, Dateien, Würfel, Lampe, Info, Netzwerk-Scanner, SD-Kartenansicht und WLED |
| Home Assistant | Temperatur, Wetter, Schalter und Thermostate für Wohnzimmer und Schlafzimmer |
| WLED | Geräte speichern, Ein/Aus, Helligkeit, Farbe und Effekte steuern, optional Ambient-Sync |
| LEDs und Rückmeldung | sechs RGBW-LEDs für Status, Ambient-Licht und Effekte, Vibrationsmotor und Buzzer |
| Speicherung | Einstellungen, Touch-Kalibrierung, WLED-Geräte, Bootlogos, Paint-Dateien, Highscores und Turino-Spielstand auf SD |
| Browser | Status und Einstellungen, SD-Dateien durchsuchen/herunterladen/hochladen und Firmware per Web-OTA aktualisieren |

## V3.0-Sketch und SD-Karte

Öffne in der Arduino-IDE den Ordner `versions/esp32_tft_main_V3.0` und darin `esp32_tft_main_V3.0.ino`. Die weiteren `.ino`-Dateien müssen daneben liegen. Für die vollständigen Themes, Icons, Bootlogos und Turino-Sprites kopiere den Inhalt von `versions/esp32_tft_main_V3.0/sd/` in das Stammverzeichnis der SD-Karte. Die Struktur sieht zum Beispiel so aus:

```text
SD-Karte/
├── boot/                    Bootlogos
├── icons/                   Programm- und Spiele-Icons
├── sprites/turino/          RGB565-Rohsprites für Turino
└── ui/
    ├── kachel/              Kachelgrafiken der fünf Themes
    ├── startleiste/         Startleisten der fünf Themes
    └── hintergrundbilder/   24-Bit-BMP, 320×218 Pixel
```

Laufzeitdateien wie Konfiguration, Highscores und Spielstände werden vom Gerät auf der SD-Karte erstellt.

## Webserver und Updates

Im lokalen WLAN ist der Webserver über `http://<IP>/` oder `http://esp32-tft.local/` erreichbar.

| Adresse | Funktion |
| --- | --- |
| `/` | Gerätestatus und Navigation |
| `/settings` | ausgewählte Geräteeinstellungen ändern |
| `/sd` | SD-Dateibrowser mit Ordnernavigation, Download und Upload in den geöffneten Ordner; gleiche Dateinamen werden ersetzt |
| `/update` | Web-OTA für Firmware |

Für `/update` braucht man eine **kompilierte ESP32-Firmwaredatei `.bin`**, zum Beispiel `esp32_tft_main_V3.0.ino.bin`. `.ino`-Dateien und ZIP-Archive sind keine OTA-Firmware. Arduino-IDE-OTA über den Netzwerk-Port ist optional und benötigt `USE_ARDUINO_OTA 1`; Web-OTA ist davon unabhängig.

## Bauen

1. ESP32-Board-Support in der Arduino-IDE installieren und das passende Board auswählen.
2. `TFT_eSPI/User_Setup.h` für das ILI9341-Display und dessen Anschlüsse einrichten.
3. **TFT_eSPI**, **XPT2046_Touchscreen** und **Adafruit NeoPixel** installieren. PNGdec wird nur für optionales PNG-Bootlogo verwendet.
4. `secrets_example.h` lokal als `secrets.h` kopieren und WLAN-/Home-Assistant-Werte eintragen. `secrets.h` wird nicht im Repository gespeichert.
5. Für Web-OTA eine passende Partition wählen, zum Beispiel **Minimal SPIFFS (1.9MB APP with OTA)**.

Der Sketch wurde für ein ESP32-Board mit passender TFT_eSPI-Konfiguration entwickelt. Pinbelegung und Kalibrierung können je nach Board abweichen.

## Hardware und Pins

| Signal | GPIO / Typ |
| --- | --- |
| ESP32 | z. B. ESP32-WROOM-32 |
| TFT | 2,8 Zoll ILI9341, 240×320, SPI; Querformat 320×240 |
| Touch | XPT2046, resistiv, SPI |
| SD | Micro-SD-Slot am Displaymodul, SPI |
| SPI SCK / MOSI / MISO | 18 / 23 / 19 |
| Touch-CS / SD-CS | 27 / 14 |
| RGBW-LEDs | sechs SK6812, Daten GPIO25 |
| Vibration / Buzzer | GPIO26 / GPIO32 |
| Akku-Messung | ADC GPIO35 über Spannungsteiler |

TFT-CS, DC und Reset werden in `TFT_eSPI/User_Setup.h` festgelegt. Einen Li-Ion-Akku niemals direkt an GPIO35 anschließen; einen Spannungsteiler verwenden und die ADC-Kalibrierung zur eigenen Hardware passend einstellen.

## Repository

- [`versions/esp32_tft_main_V3.0/`](versions/esp32_tft_main_V3.0/) – neuester vollständiger Sketch, README, Changelog, Werkzeuge und SD-Assets
- [`versions/README.md`](versions/README.md) – Übersicht aller archivierten Versionen
- `CHANGELOG.md` – Änderungsverlauf des Projekts
- Repository-Stamm – historischer V2.5-Snapshot
