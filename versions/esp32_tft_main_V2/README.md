# ESP32-XPT2046_Touchscreen

ESP32-Projekt für ein **2,8″ TFT-Display (240×320, ILI9341)** mit resistivem **XPT2046-Touchcontroller**.

Das Gerät läuft als kompakte Touch-Oberfläche mit:

- Bootscreen (Logo von SD)
- Hauptmenü mit 6 Kacheln
- Standby-Ansicht (Uhr / Wetter / 3-Tage-Vorschau / Temperaturen)
- Spiele (Snake, Pipe Mania, Tycoon, Sudoku, Memory, 4 Gewinnt, Air Hockey, Tetris)
- Programme (Paint, Rechner, Stoppuhr, Timer, Dateien, Würfel, Lampe, Info, Netzwerk-Scanner)
- Home-Assistant-Anbindung (Temperaturen, Wetter, Schalter)
- SD-Karten-Zugriff (lokal + über das Netzwerk)
- ArduinoOTA + Web-OTA
- Highscores auf der SD-Karte

Hauptdatei: `esp32_tft_main_V1.5.ino`  
Weitere Funktionalität ist auf mehrere `.ino`-Dateien aufgeteilt (Arduino-IDE-Mehrdatei-Sketch).

---

## Hardware

| Komponente              | Typ / Wert                          |
|-------------------------|-------------------------------------|
| MCU                     | ESP32 (z. B. ESP32-WROOM-32)        |
| Display                 | 2,8″ ILI9341, 240×320, SPI          |
| Touch                   | XPT2046 (resistiv), gemeinsamer SPI |
| Speicher                | SD-Kartenslot am Display-Modul      |
| Orientierung            | Querformat (320×240)                |

### Pin-Belegung (gemeinsamer SPI-Bus)

Display, Touch und SD teilen sich **SCK / MOSI / MISO**. Jede hat ein eigenes Chip-Select.

| Signal          | ESP32-GPIO | Bemerkung                              |
|-----------------|------------|----------------------------------------|
| **Display SCK** | GPIO 18    | gemeinsam mit Touch & SD               |
| **Display MOSI**| GPIO 23    | gemeinsam mit Touch & SD               |
| **Display MISO**| GPIO 19    | gemeinsam mit Touch & SD               |
| **Display CS**  | (TFT_eSPI) | in `User_Setup.h` der TFT_eSPI-Lib     |
| **Display DC**  | (TFT_eSPI) | in `User_Setup.h`                      |
| **Display RST** | (TFT_eSPI) | in `User_Setup.h` (oder -1)            |
| **Touch CS**    | GPIO 27    | `TOUCH_CS_PIN`                         |
| **Touch IRQ**   | –          | derzeit nicht verwendet                |
| **SD CS**       | GPIO 14    | `SD_CS_PIN`                            |

> Die genauen Display-Pins (CS, DC, RST) werden in der **TFT_eSPI**-Bibliothek unter `User_Setup.h` (oder `User_Setup_Select.h`) eingestellt und stehen nicht im Sketch selbst.

---

## Programmstruktur / Menübaum

```
Boot
 └─ Bootscreen (ca. 3 s, Logo /turios_logo_2c.png von SD)
      │
      └─ Hauptmenü (view_index = 0)
           │
           ├─ 1  Temperaturen     → view 1  (Home-Assistant Sensoren)
           ├─ 2  Wetter           → view 2  (aktuell + 3-Tage-Vorschau)
           ├─ 3  Spiele           → view 3
           │     ├─ Snake
           │     ├─ Pipe Mania
           │     ├─ Tycoon
           │     ├─ Sudoku
           │     ├─ Memory
           │     ├─ 4 Gewinnt
           │     ├─ Air Hockey
           │     └─ Tetris          (Highscore: /tetris_hs.txt)
           │
           ├─ 4  Schalter         → view 4  (HA-Schalter)
           ├─ 5  SD-Karte         → view 5  (Dateiliste / Test)
           │
           └─ 6  Programme        → view 6
                 │
                 ├─ Seite 1/2
                 │     ├─ Paint          (BMP-Speicherung nach /paint/)
                 │     ├─ Rechner
                 │     ├─ Stoppuhr
                 │     ├─ Timer
                 │     ├─ Dateien
                 │     ├─ Würfel
                 │     ├─ Lampe
                 │     └─ Info
                 │
                 └─ Seite 2/2
                       └─ Netzwerk       (WLAN-Scan 2.4/5 GHz + Verschlüsselung,
                                          Bluetooth-Hinweis, LAN-Info)
                                         + Platzhalter-Kacheln

Standby (nach 10 min ohne Touch)
 └─ wechselt automatisch zwischen:
      Uhr → Wetter → 3-Tage-Vorschau → Temperaturen
```

**Navigation**
- Zurück aus Unterseiten: in der Regel über die Kopfleiste oder dedizierte Zurück-Bereiche.
- Programme-Seitenwechsel: Antippen der Anzeige **1/2** bzw. **2/2** in der Mitte der Kopfleiste.

---

## Netzwerk-Dienste

Nach erfolgreicher WLAN-Verbindung stehen zur Verfügung:

| Dienst       | Adresse                              | Beschreibung                     |
|--------------|--------------------------------------|----------------------------------|
| Status       | `http://esp32-tft.local/` oder IP    | Übersicht + Links                |
| SD-Karte     | `http://esp32-tft.local/sd`          | Dateiliste + Download            |
| Web-OTA      | `http://esp32-tft.local/update`      | Firmware per Browser flashen     |
| ArduinoOTA   | Netzwerk-Port in der Arduino-IDE     | Direkt aus der IDE updaten       |

Zugangsdaten (WLAN, Home-Assistant-Token usw.) liegen in `secrets.h`  
(Vorlage: `secrets_example.h`).

---

## Dateistruktur (Sketch)

| Datei                        | Inhalt                                      |
|------------------------------|---------------------------------------------|
| `esp32_tft_main_V1.5.ino`    | Hauptprogramm, Menü, Touch, Standby         |
| `esp32-tft-boot.ino`         | Bootscreen + PNG von SD                     |
| `esp32-tft-temp.ino`         | Temperaturen (Home Assistant)               |
| `esp32-tft-wetter.ino`       | Wetter + 3-Tage-Vorschau                    |
| `esp32-tft-spiele.ino`       | Spiele-Übersicht                            |
| `esp32-tft-snake.ino`        | Snake                                       |
| `esp32-tft-rohr.ino`         | Pipe Mania                                  |
| `esp32-tft-tycoon.ino`       | Tycoon                                      |
| `esp32-tft-sudoku.ino`       | Sudoku                                      |
| `esp32-tft-memory.ino`       | Memory                                      |
| `esp32-tft-viergewinnt.ino`  | 4 Gewinnt                                   |
| `esp32-tft-airhockey.ino`    | Air Hockey                                  |
| `esp32-tft-tetris.ino`       | Tetris                                      |
| `esp32-tft-schalter.ino`     | Schalter (Home Assistant)                   |
| `esp32-tft-sd.ino`           | SD-Karte Test / Übersicht                   |
| `esp32-tft-programme.ino`    | Programme-Übersicht (2 Seiten)              |
| `esp32-tft-paint.ino`        | Paint                                       |
| `esp32-tft-rechner.ino`      | Rechner                                     |
| `esp32-tft-dateien.ino`      | Dateien-Browser                             |
| `esp32-tft-tools.ino`        | Stoppuhr, Timer, Würfel, Lampe, Info        |
| `esp32-tft-netzwerk.ino`     | Netzwerk-Scanner + OTA + Webserver          |
| `secrets.h` / `secrets_example.h` | Zugangsdaten                           |

---

## Ideen & geplante Verbesserungen

### Spiele
- [ ] Highscore-Datei für **jedes** Spiel auf der SD-Karte
- [ ] Einträge sortiert nach Punktzahl / Bestleistung
- [ ] Bei Spielende: Punktestand (Snake, Pipe Mania …) bzw. benötigte Zeit (Sudoku) + Datum speichern
- [ ] Sudoku: separate Highscore-Liste pro Schwierigkeitsgrad
- [ ] Tetris: Vorauswahl der Start-Fallgeschwindigkeit (+/−)
- [ ] Tetris: Spielfeld-Proportionen verbessern (aktuell etwas gequetscht)
- [ ] Weitere Spiele: Bricks, Tic-Tac-Toe, Turmverteidigung

### Programme
- [ ] Datei-Browser: Upload-Funktion
- [ ] Download-Dateinamen korrekt übernehmen (nicht immer `download.bin`)
- [ ] Uhrzeit / Datum manuell einstellen
- [ ] Eieruhr mit Auswahl von Eigröße und Gargrad
- [ ] Benachrichtigungs-Seite

### Statusleiste (Kopfzeile)
Symbole für:
- [ ] WLAN-Status
- [ ] Bluetooth-Status
- [ ] SD-Karten-Status
- [ ] Akkustand (falls vorhanden)
- [ ] OTA-Hinweis (bisherige Anzeige entfernen/ersetzen)

### Weitere Ideen
- [ ] Mini-Farmsimulator
- [ ] Turmverteidigungsspiel
- [ ] Tic-Tac-Toe

---

## Bibliotheken

- **TFT_eSPI** (Bodmer) – Display
- **XPT2046_Touchscreen** (Paul Stoffregen) – Touch
- **PNGdec** – Bootscreen-Logo
- **ArduinoJson** – Home-Assistant API
- ESP32-Board-Paket (WiFi, HTTPClient, ArduinoOTA, WebServer, ESPmDNS, Update, FS, SD)

---

## Changelog

Alle Änderungen und neuen Features werden in der Datei **[CHANGELOG.md](CHANGELOG.md)** festgehalten.
