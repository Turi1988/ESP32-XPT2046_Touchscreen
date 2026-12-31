# ESP32 TFT – Turios Panel (V2.5)

Ein Touchscreen-Projekt für den ESP32: Das Gerät verbindet ein TFT-Menü mit Statusanzeigen, Netzwerkfunktionen, kleinen Spielen und praktischen Werkzeugen. Der zuvor im Hauptverzeichnis gezeigte Stand **V1.4** ist bereits als eigener Snapshot im [Versionsarchiv](versions/README.md) erhalten. Das Hauptverzeichnis enthält den Stand **V2.5**; der neueste vollständige Snapshot **V3.0** liegt im [Versionsarchiv](versions/README.md).

## Entstehung und Entwicklung

Das Projekt begann als kompakter ESP32-Aufbau mit einem 2,8-Zoll-TFT und resistivem XPT2046-Touch. Aus ersten Seiten für Temperatur, Wetter, Schalter und Spiele entwickelte sich schrittweise ein mehrteiliges Bedienpanel. Die Firmware wurde um SD-Speicherung, Netzwerkanbindung, Spiele und Programme, LED-Steuerung und eine Browseroberfläche ergänzt.

Die Archivordner bewahren die verfügbaren vollständigen Firmware-Stände aus dem bereitgestellten ZIP. Die Übersicht und die Lücken im gelieferten Versionsverlauf stehen unter [versions/README.md](versions/README.md); ausführliche Änderungsnotizen gibt es in [CHANGELOG.md](CHANGELOG.md).

## Aktueller Stand V2.5

V2.5 erweitert die Oberfläche um einen einheitlichen dunklen Kachelstil, farbige Icons und eine überarbeitete Statusleiste. Icons können von der SD-Karte geladen werden; wenn keine passende Datei vorhanden ist, zeichnet die Firmware Ersatzsymbole. Der SD-Kartenstart wurde robuster gestaltet.

### Funktionen

| Bereich | Funktionen |
| --- | --- |
| Start und Bedienung | SD-Bootlogos, Hauptmenü mit App-Kacheln, Touch-Bedienung, Standby-Anzeigen für Uhr, Wetter, Drei-Tage-Wetter und Temperaturen |
| Spiele | Snake, Rohr, Tycoon, Sudoku, Memory, Vier Gewinnt, Air Hockey, Tetris, Breakout und Tic-Tac-Toe |
| Programme | Paint, Rechner, Stoppuhr, Timer, Dateibrowser, Würfel, Lampe, Info, Netzwerk-Scanner, SD-Kartenansicht und WLED |
| Netzwerk | WLAN-Verbindung, Home-Assistant-Daten für Temperatur, Wetter und Schalter; Geräteübersicht und lokaler Webserver |
| Browseroberfläche | Systemstatus unter `/`, Einstellungen unter `/settings`, SD-Dateibrowser unter `/sd`, Downloads unter `/sd/download?path=` und Web-Update unter `/update` |
| LEDs und Rückmeldung | Sechs RGBW-LEDs für Status, Ambient-Licht, Verläufe und Ereigniseffekte; Vibrationsmotor und Buzzer |
| Speicherung | Einstellungen, Touch-Kalibrierung, Temperatur-Offsets, WLED-Geräte, Bootlogos, Paint-Dateien und Highscores auf SD |

Die Weboberfläche und Web-OTA sind im lokalen WLAN über die angezeigte IP oder `esp32-tft.local` erreichbar. Arduino-IDE-OTA ist optional und standardmäßig per `USE_ARDUINO_OTA 0` abgeschaltet.

## Entwicklung seit V1.4

- **V1.5:** Bootscreen, Logo und Menü erweitert.
- **V1.6:** Einstellungsmenü und Tetris ergänzt.
- **V1.7:** Breakout ergänzt.
- **V1.8:** Tic-Tac-Toe ergänzt.
- **V2.0:** LED-Steuerung und Beleuchtungsfunktionen.
- **V2.1:** Vibrations- und Buzzer-Feedback.
- **V2.2:** zentrale Pin-Konfiguration, Boot-LED-Animation und Spiele-/Ereigniseffekte.
- **V2.3:** WLED-Anbindung, gespeicherte Einstellungen, LED-Tests und Ambient-Verläufe.
- **V2.4:** Browseroberfläche, SD-Dateibrowser, LED-Layout und überarbeitete Web-OTA-Steuerung.
- **V2.5:** dunkles Oberflächendesign, Icons, Statusleisten-Layout und robusterer SD-Start.

Die im ZIP fehlenden vollständigen Hauptsketches V1.2 und V1.3 sind nicht als Codeversionen aufgeführt. Die Versionsübersicht unterscheidet verfügbare Dateien von rekonstruierten Änderungsnotizen.

## Hardware

| Bauteil | Vorgesehene Ausführung |
| --- | --- |
| Mikrocontroller | ESP32, zum Beispiel ESP32-WROOM-32 |
| Display | 2,8 Zoll, ILI9341, 240 × 320 Pixel; Oberfläche im Querformat mit 320 × 240 Pixel |
| Touch | Resistiver XPT2046 |
| Speicher | Micro-SD-Slot am Displaymodul |
| LED-Streifen | Sechs SK6812 RGBW, Datenleitung GPIO25 |
| Vibrationsmotor | GPIO26 |
| Buzzer | GPIO32 |
| Akkumessung | ADC GPIO35 über Spannungsteiler |

Display, Touch und SD teilen SPI: SCK GPIO18, MOSI GPIO23 und MISO GPIO19. Touch-CS liegt auf GPIO27, SD-CS auf GPIO14. Display-CS, DC und Reset werden in der Konfiguration der TFT_eSPI-Bibliothek festgelegt. Die zentrale Projektdatei für die übrigen GPIOs ist [esp32-tft-pins.ino](esp32-tft-pins.ino).

**Akkuschutz:** Einen Li-Ion-Akku niemals direkt an GPIO35 anschließen. Die Zellenspannung kann den ESP32-Eingang beschädigen. Verwende einen Spannungsteiler und passe die ADC-Kalibrierwerte in `esp32-tft-pins.ino` an.

## Bauen und Starten

1. Installiere in der Arduino-IDE den ESP32-Board-Support und wähle das passende ESP32-Board.
2. Öffne im Hauptverzeichnis `esp32_tft_main_V2.5.ino`. Die zugehörigen `.ino`-Module müssen im selben Verzeichnis liegen.
3. Richte `TFT_eSPI/User_Setup.h` für dein ILI9341-Display und dessen Display-Pins ein.
4. Installiere die Bibliotheken **TFT_eSPI**, **XPT2046_Touchscreen** und **Adafruit NeoPixel**. Die übrigen verwendeten ESP32-Bibliotheken gehören zum ESP32-Core. PNGdec wird nur für optionales PNG-Bootlogo benötigt.
5. Kopiere `secrets_example.h` lokal als `secrets.h` und trage dort WLAN- und Home-Assistant-Werte ein. Die echte `secrets.h` wird ignoriert und gehört nicht ins Repository.
6. Für Web-OTA eine Partition mit ausreichend Platz für OTA verwenden, zum Beispiel **Minimal SPIFFS (1.9MB APP with OTA)**. ArduinoOTA über die IDE muss zusätzlich per `USE_ARDUINO_OTA 1` aktiviert werden.

Die Einstellungen und Laufzeitdateien werden auf der SD-Karte abgelegt. Beispielordner für Bootlogos und weitere SD-Inhalte sind in den Versionsdateien beziehungsweise den zugehörigen Projektkommentaren beschrieben.

## Ordner und Einstiegspunkte

- `esp32_tft_main_V2.5.ino` – aktueller Hauptsketch im Repository-Stamm.
- `esp32-tft-*.ino` – Seiten, Spiele, Netzwerk-, LED-, Touch- und SD-Module.
- `esp32-tft-pins.ino` – zentrale Pinbelegung.
- `secrets_example.h` – Vorlage für lokale Zugangsdaten.
- `CHANGELOG.md` – detaillierte Änderungsnotizen.
- `versions/` – unveränderte, getrennte Versions-Snapshots mit eigener [Übersicht](versions/README.md).

## Status

Der Stand im Hauptverzeichnis entspricht V2.5 aus dem Versionsarchiv. Das Archiv bewahrt weiterhin auch V1.4 und die weiteren vollständigen Stände. Das Projekt ist auf die oben genannte Hardware und deren Pinbelegung ausgelegt; TFT_eSPI-Pins, Touch-Kalibrierung und ADC-Kalibrierung müssen zur eigenen Platine passen.

