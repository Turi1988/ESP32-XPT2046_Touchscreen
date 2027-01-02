# ESP32 TFT – Versionenübersicht

Dieses Archiv enthält die verfügbaren vollständigen Firmware-Snapshots aus `esp32-tft.zip` sowie die ergänzten Stände bis V3.2. Jeder Stand liegt in einem eigenen, mit dem Hauptsketch benannten Ordner und lässt sich separat in der Arduino-IDE öffnen. **V2.5** bleibt zusätzlich im Repository-Stamm; V2.9 und V3.0 liegen als vollständige Archiv-Snapshots unter `versions/`. Der zuvor im Stamm gezeigte Stand **V1.4** ist ebenfalls archiviert.

## Finale Stände

- [3.0final](3.0final/) mit Sketch und SD-Grafiken
- [3.1final](3.1final/) mit Sketch, SD-Grafiken und Grafikübersicht
- [3.2final](3.2final/) mit Sketch, SD-Grafiken und Dokumentation

## Enthaltene Stände

| Stand | Hauptsketch | Überblick |
| --- | --- | --- |
| V1.0 (27.09.2026) | `esp32_tft_main_V1_20260927214702.ino` | Früher Grundstand mit Spiele-, Temperatur-, Wetter- und Schaltermodulen. |
| V1.1 | `esp32_tft_main_V1.1.ino` | Früher vollständiger Snapshot; die Archivdateien zeigen gegenüber V1.0 keine zusätzlichen Moduldateien. |
| V1.4 | `esp32_tft_main_V1.4.ino` | Datei-/SD- und Netzwerkmodule, Paint, Rechner und zusätzliche Programme; README dokumentiert Netzwerkdienste und OTA. |
| V1.5 | `esp32_tft_main_V1.5.ino` | Bootscreen/Logo und Menüerweiterungen. Im ZIP lag dieser Stand im Ordner `esp32_tft_main_V1.5o`. |
| V1.6 | `esp32_tft_main_V1.6.ino` | Einstellungsmenü und Tetris. |
| V1.7 | `esp32_tft_main_V1.7.ino` | Breakout ergänzt. |
| V1.8 | `esp32_tft_main_V1.8.ino` | Tic-Tac-Toe ergänzt. |
| V2.0 | `esp32_tft_main_V2.ino` | LED-Modul und Beleuchtungsfunktionen. |
| V2.1 | `esp32_tft_main_V2.1.ino` | Feedback über Vibrationsmotor und Buzzer. |
| V2.2 | `esp32_tft_main_V2.2.ino` | Zentrale Pin-Konfiguration. |
| V2.3 | `esp32_tft_main_V2.3.ino` | WLED-Integration. |
| V2.4 | `esp32_tft_main_V2.4.ino` | Web-Oberfläche, SD-Dateibrowser und LED-Layout laut Changelog. |
| V2.5 | `esp32_tft_main_V2.5.ino` | Neuester Hauptsketch im Archiv; dunkles Oberflächendesign, Icons, Statusleisten-Überarbeitung und robusterer SD-Start. Die mitgelieferte README nennt noch V2.4. |
| V2.9 | `esp32_tft_main_V2.9.ino` | Einstellbare UI-Themes mit SD-BMPs, Byte-/Transparenzbehandlung für Kachelgrafiken und das Turino-Farmspiel. UI- und Turino-SD-Dateien liegen im Versionsordner unter `sd/`. |
| V3.0 | `esp32_tft_main_V3.0.ino` | WLED-Eingabe- und Layout-Fixes, Upload im SD-Dateibrowser, Theme-Schalter für Statusleiste/Kacheln/Hintergrund, 320×218-BMP-Hintergründe und einheitliche 68×78-Kacheln mit zweitseitigem Einstellungsmenü. SD-Icons, Bootlogos, UI-Themes und Turino-Sprites liegen unter `sd/`. |
| V3.1 | `esp32_tft_main_V3.1.ino` | Eigene BMP-Symbole, Wettergrafiken und überarbeitete SD-Struktur. |
| V3.2 | `esp32_tft_main_V3.2.ino` | Theme- und Ladeverbesserungen, Wetterrahmen, Turino-Bodentexturen und verbundene Zäune. |


Die Beschreibungen stammen aus Dateinamen, Moduländerungen und den mitgelieferten README-/Changelog-Dateien. V1.2 und V1.3 erscheinen zwar als Ordnernamen im ZIP, enthalten dort aber keinen vollständigen Hauptsketch und werden daher nicht als vollständige Code-Stände aufgeführt.

## Ordner öffnen

Öffne in der Arduino-IDE den Ordner des gewünschten Standes oder direkt die passende `.ino`-Datei. Die Hauptdatei und die dazugehörigen Module liegen gemeinsam in diesem Ordner.

Beispiel: `versions/esp32_tft_main_V2.5/esp32_tft_main_V2.5.ino`

## Zugangsdaten und Laufzeitdateien

Dateien namens `secrets.h` aus dem Archiv wurden ausgelassen, da sie echte WLAN-/Home-Assistant-Werte enthalten. Als Vorlage liegt `secrets_example.h` in den jeweiligen Versionen. Kopiere diese lokal zu `secrets.h` und trage dort deine Werte ein. `secrets.h` wird durch die Repository-Regeln ignoriert.

Verschachtelte Backup-Kopien, IDE-Metadaten und Highscore-/Laufzeitdaten wurden nicht als weitere Versionen übernommen. Die Übersicht enthält 13 eindeutige vollständige Hauptsketch-Stände aus dem ZIP sowie V2.9 und V3.0.
