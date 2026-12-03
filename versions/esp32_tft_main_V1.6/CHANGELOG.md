# Changelog

Alle wesentlichen Änderungen an diesem Projekt werden in dieser Datei dokumentiert.

Format pro Eintrag:

```
## YYYY-MM-DD  (Version / Hinweis optional)

- Kurze Beschreibung der Änderung oder des neuen Features
- ...
```

Die Version muss nicht bei jedem Eintrag erhöht werden. Das Datum ist die maßgebliche Sortierung.
Einträge weiter in der Vergangenheit sind aus GitHub-Commits, Dateinamen (V1.1 → V1.4 → V1.5) und dem aktuellen Code rekonstruiert.

---

## 2026-10-05

- Statusleiste: Icons WLAN / Bluetooth / SD / Akku / OTA in der Kopfzeile (Geometrie, 1-s-Update)
- Alter Platzhalter-Button "-" in der Kopfleiste entfernt, nur noch Home "H"

- README komplett neu aufgesetzt: klare Projektbeschreibung, Pin-Übersicht, logischer Menübaum, Dateistruktur und strukturierte Ideen-Liste
- Neue Datei `CHANGELOG.md` eingeführt (dieser Verlauf)
- Menüstruktur dokumentiert (Boot → Hauptmenü → 6 Zweige inkl. Spiele & Programme mit 2 Seiten)
- Pin-Belegung (gemeinsamer SPI-Bus für Display / Touch / SD) übersichtlich festgehalten
- Bestehende Ideen und Verbesserungsvorschläge aus der alten README geordnet und als Checkbox-Liste übernommen
- **SD-Karte** aus dem Hauptmenü entfernt → Programme Seite 2 (neben Netzwerk)
- Neue Hauptmenü-Kachel **Einstellungen** (`view_index == 7`, Datei `esp32-tft-einstellungen.ino`)
- Einstellungen-Unterseiten: Standby, Uhrzeit, Touch, Highscores + Neustart-Button
- Standby-Timeout als Variable `standby_minuten` (0 = aus, wählbar 5/10/15/30 min)
- Uhrzeit/Datum manuell setzbar (+/−) sowie NTP-Aktualisierung
- Touch-4-Punkt-Kalibrierung (Rohwerte TOUCH_ROH_* jetzt Variable)
- Highscores: bekannte HS-Dateien auf SD löschen (mit Bestätigung)
- System-Neustart per Button (`ESP.restart()`)

---

## 2026-10-04  (V1.5)

- Tetris integriert (`esp32-tft-tetris.ino`), Kachel 8 im Spiele-Menü
- Highscore für Tetris auf SD: `/tetris_hs.txt`
- Programme auf zwei Seiten umgestellt (1/2 und 2/2), Seitenzahl in der Kopfleiste tappable
- Neue Programmkachel **Netzwerk** (Seite 2): WLAN-Scan (2,4/5 GHz + Verschlüsselung), Bluetooth-Hinweis, LAN-Info
- Paint: Disketten-Button speichert BMP nach `/paint/` auf der SD-Karte
- Bootscreen: Logo `/turios_logo_2c.png` von SD (PNGdec), ca. 3 s
- Hauptdatei auf `esp32_tft_main_V1.5.ino` angehoben
- Ältere Hauptdatei `esp32_tft_main_V1.1.ino` aus dem Repo entfernt

---

## 2026-10-04  (V1.4)

- Hauptdatei `esp32_tft_main_V1.4.ino` hochgeladen
- Netzwerk-Dienste fertiggestellt (`esp32-tft-netzwerk.ino`):
  - ArduinoOTA (Update aus der Arduino-IDE über Netzwerk-Port)
  - Web-OTA (`http://esp32-tft.local/update`)
  - SD-Zugriff über Browser (`http://esp32-tft.local/sd` – Dateiliste + Download)
  - Statusseite mit IP, SSID, Heap
- `secrets.h` + `secrets_example.h` eingeführt (WLAN, Home-Assistant-Token usw.)
- Highscore-Ordner (`highscores/`) mit Vorlagen für Snake, Pipe Mania, Memory, Sudoku (easy/mittel/schwer) angelegt
- Schalter-Entity auf Smart-Plug umgestellt
- README um erledigte Punkte (OTA, SD-Netzwerk, secrets) und weitere Ideen ergänzt

---

## 2026-10-04  (V1.1 – Erster großer Upload)

- Erster umfangreicher Code-Stand als Mehrdatei-Sketch hochgeladen
- Hauptdatei `esp32_tft_main_V1.1.ino`
- Grundgerüst: Kopfleiste, Hauptmenü (6 Kacheln), Touch, Standby
- Home-Assistant-Anbindung:
  - Temperaturen (`esp32-tft-temp.ino`)
  - Wetter + 3-Tage-Vorschau (`esp32-tft-wetter.ino`)
  - Schalter (`esp32-tft-schalter.ino`)
- Spiele-Übersicht + Spiele:
  - Snake, Pipe Mania (Rohr), Tycoon, Sudoku, Memory, 4 Gewinnt, Air Hockey
- Programme-Übersicht:
  - Paint, Rechner, Stoppuhr, Timer, Dateien, Würfel, Lampe, Info
- SD-Karten-Test und Dateien-Browser
- Tools-Sammlung (Stoppuhr, Timer, Würfel, Lampe, Info)

---

## 2026-10-03

- Repository angelegt
- Initial-Commit mit Platzhalter-README  
  („ESP32 Projekt zum verbinden eines 2.8 tft 240x320 ili9341 XPT2046_Touchscreen.“)
