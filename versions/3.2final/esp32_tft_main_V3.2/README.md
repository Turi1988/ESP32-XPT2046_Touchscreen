# ESP32 TFT – Turios Panel (V3.2)

Kompakte Touch-Oberfläche auf **ESP32** mit **2,8″ TFT (240×320, ILI9341)** und resistivem **XPT2046-Touch**.

Hauptdatei: `esp32_tft_main_V3.2.ino`  
Weitere Funktionen liegen in zusätzlichen `.ino`-Dateien im gleichen Ordner (Arduino-Mehrdatei-Sketch).

## Änderungen in V3.2

- Statusleiste füllt 320 × 22 Pixel. Kachel-BMPs werden zeilenweise geladen, Menüsymbole zwischengespeichert und Kacheltexte nach innen versetzt.
- Wettervorschau zeichnet den Gitterrahmen auch ohne Daten und wiederholt fehlende Abrufe.
- Turino bevorzugt 24-Bit-BMPs, nutzt gebietsabhängige Wiesen und Bodenkanten sowie automatisch verbundene Zäune. Sprite-Puffer werden beim Verlassen freigegeben.
- Einstellungen sind neu sortiert. Highscore hat ein eigenes Symbol. Die Lampe bleibt bis zur Schaltfläche „Licht ausschalten“ hell.
- Das 4-MB-Partitionslayout bietet zwei OTA-Slots.

## Turino-Zäune

Turino wählt die Zauntextur anhand der benachbarten Zaunfelder im Norden, Osten, Süden und Westen. Die 32 × 32 Pixel großen 24-Bit-BMPs liegen unter `/texturen/turino/textures/`. Reines Magenta (255, 0, 255) ist transparent. Vier getrennte Eckbilder erhalten die aufrechte Darstellung der Pfosten bei allen Richtungen. Auch Enden, T-Stücke und Kreuzungen werden automatisch gewählt.

Die Texturen lassen sich mit `python tools/zaeune_erstellen.py` aus `zaun.bmp` neu erzeugen. Die lokale Vorschau liegt unter `../zaun_vorschau.png`.

## Build und Partitionen

Für einen ESP32 mit 4 MB Flash in der Arduino IDE unter **Werkzeuge → Partition Scheme** „Minimal SPIFFS (1.9MB APP with OTA)“ wählen. Die beiliegende `partitions.csv` definiert zwei OTA-Slots mit jeweils 1.875 MiB. Das Standardlayout mit 1,25 MiB pro App ist für diesen Sketch zu klein.

Bei einem Gerät mit bisher anderem Partitionslayout muss das neue Layout einmal per USB geflasht werden. Ein normales Firmware-OTA ändert die Partitionstabelle nicht. Vorher vorhandene Geräteeinstellungen und Spielstände sichern.

Bei fehlender Wettervorschau wird alle 30 Sekunden erneut angefragt, sobald WLAN verbunden ist. Der serielle Monitor mit 115200 Baud zeigt HTTP- und JSON-Fehler der Vorschau. Die Wetterrahmen-Datei liegt unter `/texturen/ui/rahmen/wetter_3tage_320x218.bmp`.

## UI-Themes

Die Statusleiste füllt die oberen 320 × 22 Pixel vollständig aus. Aus den vorhandenen BMPs wird der innere Bereich ohne Rahmen auf diese Fläche abgebildet und zwischengespeichert. Kacheln behalten ihre transparente Außenfläche und umbrechen lange Beschriftungen innerhalb der Kachel.

Kachel-BMPs werden zeilenweise gelesen. Turino gibt seine Sprite-Puffer beim Verlassen des Spiels frei. Bei Ladefehlern zeigt der serielle Monitor mit 115200 Baud den betroffenen Pfad oder Spritenamen.

Unter **Einstellungen → Themes** gibt es Schiebeschalter für **Themes**, **Statusleiste**, **Kacheln** und **Hintergrund**. Der Hauptschalter stellt beim Einschalten automatisch alle drei Ebenen an. Statusleiste, Kacheln und Hintergrund lassen sich danach einzeln wieder abschalten. Die Einstellung und die Wahl zwischen `dark`, `silber`, `blau`, `neon_gruen` und `neon_violett_cyan` werden in `/config.txt` gespeichert.

Die SD-Karte benötigt diese Dateien:

```text
/texturen/ui/startleiste/startleiste_01_dark.bmp
/texturen/ui/startleiste/startleiste_02_silber.bmp
/texturen/ui/startleiste/startleiste_03_blau.bmp
/texturen/ui/startleiste/startleiste_04_neon_gruen.bmp
/texturen/ui/startleiste/startleiste_05_neon_violett_cyan.bmp
/texturen/ui/kachel/<theme>_78x58.bmp
/texturen/ui/kachel/<theme>_68x78.bmp
/texturen/ui/kachel/<theme>_72x38.bmp
```

Die BMPs sind unkomprimierte 24-Bit-Dateien. Fehlt ein Bild, zeichnet TuriOS für dieses Element die bisherige Oberfläche. Hauptmenü, Spiele, Programme und Einstellungen verwenden nun einheitliche **68×78-Pixel-Kacheln**. Die Einstellungsseite ist dafür in zwei Seiten aufgeteilt.

Hintergrundbilder liegen unter /texturen/ui/hintergrundbilder/. Die Firmware sucht zuerst dark.bmp, silber.bmp, blau.bmp, neon_gruen.bmp oder neon_violett_cyan.bmp passend zum Theme. Die bisherigen langen Dateinamen werden als Rückfall unterstützt. Die Bilder sind unkomprimierte 24-Bit-BMPs mit 320 × 218 Pixeln. Der Hintergrund erscheint auf dem Hauptmenü, in der Wetteransicht, in Einstellungen, in der SD-Kartenansicht sowie in Programme → Info und Programme → Würfel. Fehlt das passende Bild, wird die einfarbige Hintergrundfarbe verwendet.

---

## Grafikdateien auf der SD-Karte

Alle Pfade beziehen sich auf die SD-Wurzel. Die Dateien unter sd/texturen/ können zusammen mit dem übrigen Inhalt von sd/ auf die FAT32-Karte kopiert werden.

| Bereich | Ordner | Größe der BMPs |
|---|---|---|
| Statusleiste und Home | /texturen/ui/symbole/ | WLAN 18 × 18, Bluetooth und SD 12 × 16, Akku 16 × 12, OTA und Home 16 × 16 |
| Wetter | /texturen/icons/wetter/ | 84 × 64, 13 deutsche Dateinamen |
| Thermostat | /texturen/programme/thermostat/ | Fenster 26 × 20, Seitenleiste 16 × 16 |
| Paint | /texturen/programme/paint/ | 16 × 16 |
| Würfel | /texturen/spiele/wuerfel/ | 72 × 72 |
| Tic-Tac-Toe | /texturen/spiele/tictactoe/ | 52 × 52 |
| Vier gewinnt | /texturen/spiele/viergewinnt/ | 30 × 30 |
| Snake | /texturen/spiele/snake/ | 10 × 10 |
| Tetris | /texturen/spiele/tetris/ | 11 × 11 |
| Rohr Mania | /texturen/spiele/rohr/ | 34 × 34 |
| Memory | /texturen/spiele/memory/ | 48 × 44 |
| Sudoku | /texturen/spiele/sudoku/ | 22 × 22 |
| Air Hockey | /texturen/spiele/airhockey/ | 27 × 27 und 15 × 15 |
| Breakout | /texturen/spiele/breakout/ | 28 × 10, 48 × 8 und 7 × 7 |

Die BMPs sind unkomprimiert und 24 Bit tief. Magenta (#FF00FF) dient bei Symbolen als transparenter Farbschlüssel. Die Firmware skaliert die Wetterbilder für Detailansicht, Vorschau, Standby und Tycoon. Zahlen, Auswahlrahmen und Spielzustände werden weiterhin dynamisch gezeichnet. Turino lädt 24-Bit-BMPs unter /texturen/turino/textures/ und verwendet RAW als Rückfall.

Der gemeinsame BMP-Lader hält höchstens 64 KiB und 32 Einträge im RAM. Bei fehlenden oder nicht ladbaren Symbolen wird die gezeichnete Ersatzdarstellung verwendet. Nach dem Austausch einer bereits geladenen Datei ist ein Neustart nötig.

Die Generatoren tools/make_wetter_icons.py und tools/make_ui_grafiken.py erzeugen die neuen Dateien ohne zusätzliche Python-Pakete. Die vollständige Liste der Dateinamen steht in GRAFIKEN_OHNE_BMP.md im Versionsordner 3.2.

## Funktionen (Überblick)

| Bereich | Inhalt |
|--------|--------|
| **Boot** | BMP- und optional PNG-Logos von SD (`/texturen/boot/*.bmp und *.png`), Fest oder rotierend; LED-Boot-Animation |
| **Hauptmenü** | 6 App-Icon-Kacheln: Temperaturen, Wetter, Spiele, Schalter, Einstellungen, Programme |
| **Standby** | Automatisch nach Timeout: Uhr → Wetter → 3-Tage → Temperaturen |
| **Spiele** | Snake, Rohr, Tycoon, Sudoku, Memory, 4 Gewinnt, Air Hockey, Tetris, Breakout, Tic Tac Toe, **Turino** |
| **Programme** | Paint, Rechner, Stoppuhr, Timer, Dateien, Würfel, Lampe, Info, Netzwerk-Scanner, **WLED** |
| **Home Assistant** | Temperaturen, Wetter, Schalter, **Thermostat** (Fritz!DECT 302) |
| **Thermostat** | Wohnzimmer/Schlafzimmer, Kreis-UI, Aus/Heizen, Fensterstatus via HA |
| **LED-Streifen** | 6× SK6812 RGBW an GPIO25 – Status / Ambient / Verläufe / Animation / Event-Effekte |
| **WLED** | Liste, Steuer-UI, Ambient-Sync über JSON-API |
| **Feedback** | Vibrationsmotor + Buzzer |
| **Akku** | ADC an GPIO35, %-Anzeige in der Statusleiste |
| **OTA** | Web-OTA unter `/update`, An/Aus unter **Einstellungen → OTA** (Config `ota_web`); ArduinoOTA nur mit `USE_ARDUINO_OTA 1` |
| **SD** | Config, Highscores, Paint-BMPs, Temp-Offsets, Boot-Logos, WLED-Liste, Dateibrowser |

---



## OTA (Firmware-Update)

| Art | Wie | Bemerkung |
|-----|-----|-----------|
| **Web-OTA** | Browser → `http://<IP>/update` oder `esp32-tft.local/update` | Standard, immer im Binary |
| **Schalter** | Gerät: **Einstellungen → OTA → Web-OTA An/Aus** | gespeichert in `/config.txt` (`ota_web`) |
| **Arduino-IDE** | Netzwerk-Port | nur wenn `USE_ARDUINO_OTA 1` kompiliert (mehr Flash) |

Wenn OTA „weg“ scheint: WLAN prüfen, Einstellungen → OTA → **An**, ggf. **Dienste neu starten**. Partition **Minimal SPIFFS (1.9MB APP with OTA)** verwenden.

## Web-Oberfläche (Browser)

Erreichbar unter `http://<IP>/` oder `http://esp32-tft.local/`

| Pfad | Inhalt |
|------|--------|
| `/` | Übersicht: System, Links, aktuelle Einstellungen |
| `/settings` | Einstellungen ändern (Standby, Rotation, Boot, LED) → SD |
| `/sd` | SD-Dateibrowser (Ordner, Download) |
| `/sd/download?path=` | Einzeldatei herunterladen |
| Upload im SD-Dateibrowser | Datei in den angezeigten Ordner laden; gleicher Dateiname ersetzt die vorhandene Datei |
| `/update` | Web-OTA (`.bin` flashen) |

Für Web-OTA eine kompilierte ESP32-Firmwaredatei mit der Endung `.bin` auswählen, zum Beispiel `esp32_tft_main_V3.2.ino.bin`. `.ino`-Dateien und ZIP-Archive sind keine Firmware-Uploads.

## Hardware

| Komponente | Typ / Wert |
|------------|------------|
| MCU | ESP32 (z. B. WROOM-32) |
| Display | 2,8″ ILI9341, 240×320, SPI, Querformat 320×240 |
| Touch | XPT2046 (resistiv), gemeinsamer SPI |
| SD | Micro-SD-Slot am Display-Modul |
| LED | SK6812 / WS2814 RGBW, 6 LEDs, GPIO25 |
| Akku-Messung | GPIO35 (ADC1), **Spannungsteiler 2:1 empfohlen** |
| Vibration | GPIO26 (PWM) |
| Buzzer | GPIO32 (PWM) |

### Pin-Belegung (zentrale Datei: `esp32-tft-pins.ino`)

Display, Touch und SD teilen **SCK / MOSI / MISO**. Jede hat ein eigenes CS.

| Signal | GPIO | Bemerkung |
|--------|------|-----------|
| SPI SCK | 18 | Display + Touch + SD |
| SPI MOSI | 23 | Display + Touch + SD |
| SPI MISO | 19 | Display + Touch + SD |
| Display CS / DC / RST | (TFT_eSPI) | in `User_Setup.h` der TFT_eSPI-Lib |
| Touch CS | 27 | |
| SD CS | 14 | |
| LED Data | 25 | SK6812, Index 0 = erste LED am Data-In |
| Vibration | 26 | |
| Buzzer | 32 | |
| Akku ADC | 35 | nur Eingang; Spannungsteiler empfohlen |

> **Akku ohne Spannungsregler/Teiler:**  
> Ein Li-Ion (bis ~4,2 V) **direkt** an GPIO35 kann den ESP32 beschädigen (ADC max. ca. 3,3 V).  
> Bitte einen **Widerstandsteiler 2:1** (z. B. 100 kΩ + 100 kΩ) verwenden und `AKKU_MV_LEER` / `AKKU_MV_VOLL` in `esp32-tft-pins.ino` anpassen.

### LED-Strip-Reihenfolge

- **LED 0** = erste LED am **Signal-/Spannungseingang** des Strips (Data-In).
- Status-Mapping:  
  `0=WLAN`, `1=BT`, `2=SD`, `3=Akku`, `4=OTA`, `5=Allgemein`
- Die Statusleisten-Icons folgen derselben Reihenfolge (ohne LED 5).
- Event-Effekte und Einzeltests nutzen diese Zuordnung.

---

## Software / Bibliotheken

- **TFT_eSPI** (User_Setup für ILI9341 anpassen)
- **XPT2046_Touchscreen** (Paul Stoffregen)
- **Adafruit NeoPixel** (LED-Streifen)
- ESP32-Core: WiFi, FS, SD, WebServer, Update, ESPmDNS, HTTPClient
- Optional: **ArduinoOTA** nur wenn `USE_ARDUINO_OTA 1`
- Optional: **PNGdec** für PNG-Bootlogos; die Bibliothek wird beim Kompilieren automatisch erkannt.

### Feature-Schalter

| Define | Datei | Standard | Bedeutung |
|--------|-------|----------|-----------|
| `USE_BOOT_PNG` | `esp32-tft-boot.ino` | Automatisch | 1 aktiviert PNGdec, 0 deaktiviert PNG; benötigt PNGdec |
| `USE_ARDUINO_OTA` | `esp32-tft-netzwerk.ino` | **0** | 1 = IDE-Netzwerk-Port (mehr Flash) |

Web-OTA unter `http://esp32-tft.local/update` (Passwort siehe Code) ist **unabhängig** von ArduinoOTA aktiv.

### Flash / Partition (wichtig)

Der Sketch braucht ca. **1,4 MB**. Die Default-Partition hat nur **1,25 MB** → „Sketch ist zu groß“.

**In der Arduino-IDE bitte setzen:**

1. **Werkzeuge → Partition Scheme → `Minimal SPIFFS (1.9MB APP with OTA)`**  
   (oder `Huge APP (3MB No OTA)`)
2. Optional zusätzlich Flash sparen:
   - **Werkzeuge → Bluetooth → Disabled**
   - **Werkzeuge → Core Debug Level → None**
3. Im Code bereits sparsam: `USE_BOOT_PNG 0`, `USE_ARDUINO_OTA 0`

---

## Einstellungen & Persistenz (SD)

Alle relevanten Einstellungen werden auf der SD gespeichert und beim Start geladen.

| Pfad | Inhalt |
|------|--------|
| `/config.txt` | Rotation, Standby, Boot, Boot-Mode/Index, **Touch-Kalib** (`txmin`…`tymax`), LED-*, Feedback-* |
| `/temp_offset.txt` | 6 Zeilen Kalibrier-Offsets (°C) |
| `/wled_devices.txt` | WLED-Liste: `Name\|IP\|Sync` (Sync = Ambient-Mitnahme) |
| `/texturen/boot/*.bmp und *.png` | Bootlogos (max. 12, 16-/24-Bit unkomprimiert, max. ~320×240) |
| `/paint/` | gespeicherte Paint-BMPs |
| `/highscores/` | Highscores der Spiele |

### LED-Einstellungen (Tabs)

**Steuerung**

- Aktiv An/Aus, Ambient An/Aus, Status An/Aus, Statusleiste in Ambient-Farbe
- Helligkeit ±
- **Einzeltest**: WLAN, BT, SD, Akku, OTA, Allg
- Test-Sequenz

**Ambient**

- 16 vordefinierte Farben
- Animation: Fest / Atem / Lauf
- **Farbverläufe**: Regenbogen, Sonne, Ozean (nochmal tippen = aus)

---

## Programme → WLED

1. Kachel **WLED** (Programme Seite 2)
2. Gerät hinzufügen: IP eingeben → Namen vergeben → wird in `/wled_devices.txt` gespeichert
3. Liste: Name, IP, **Del**, Checkbox **Ambient-Sync**
4. Eintrag öffnen → Steuer-UI:
   - An / Aus, Helligkeit
   - Farben (Solid)
   - Effekte: Solid, Blink, Breathe, Rainbow, Fire, Meteor, Plasma, Candle
   - Info-Zeile aus `/json/info` (Name + Version), wenn erreichbar

### Ambient-Sync

Boards mit gesetzter Sync-Checkbox übernehmen Farbe und Helligkeit des lokalen Ambient-Modus, sobald die LED-Einstellungen geändert werden (`wled_ambient_sync()` → `POST /json/state`).

### Wie weit lässt sich WLED anbinden?

Über die **öffentliche JSON-API** von WLED (kein Passwort nötig, sofern in WLED keines gesetzt ist):

| Funktion | Unterstützung hier |
|----------|--------------------|
| An/Aus, Helligkeit, Segmentfarbe | ja |
| Effekt-ID (`fx`) | ja (Auswahl populärer IDs) |
| Info (Name, Version) | ja |
| Presets / Playlists | möglich (API), in V2.4 nicht UI-seitig |
| Live-Sync / UDP-Notifier | nicht implementiert (könnte ergänzt werden) |
| Segment-Anzahl / Matrix | nur Segment 0 |

Damit steuert dieses Panel WLED wie eine einfache Fernbedienung + Ambient-Spiegel – nicht als voller Ersatz der WLED-Web-UI.

---

## Menübaum

```
Boot (Logo + LED-Animation) → Hauptmenü
  ├─ Temperaturen (HA-Sensoren + Offsets)
  ├─ Wetter (aktuell + 3 Tage)
  ├─ Spiele (2 Seiten, App-Icons)
  ├─ Schalter (HA)
  ├─ Einstellungen
  │    Standby | Uhrzeit | Touch | HS | Display | Temp.
  │    Boot | LED (Steuerung + Ambient/Verläufe) | Feedback | SD-Karte
  └─ Programme
       Seite 1: Paint, Rechner, Stoppuhr, Timer, Dateien, Würfel, Lampe, Info
       Seite 2: Netzwerk, WLED, …

Standby (Timeout einstellbar): Uhr ↔ Wetter ↔ Vorschau ↔ Temp
```

**Navigation:** Home-Icon rechts in der Statusleiste.

---

## Statusleiste

Icons von links nach rechts (wie LED 0→4):

`WLAN · BT · SD · Akku(%) · OTA` + Home rechts

- Bei aktivem Ambient optional in Ambient-Farbe getönt (Einstellungen → LED → **Leiste**)

---

## LED-Event-Effekte (Beispiele)

| Ereignis | Effekt |
|----------|--------|
| Tetris 4 Linien / Memory-Paar / Erfolg | äußere LEDs grün |
| Spiel verloren | alle LEDs rot pulsierend |
| Spiel gewonnen | grüne Feier |
| Würfel | zufällige LEDs |
| Paint (Stiftfarbe) | Strip in Mal-Farbe |
| Boot | Auffüllen → Chase → Glow → Fade |

---

## Wichtige Dateien im Sketch

| Datei | Rolle |
|-------|--------|
| `esp32_tft_main_V3.2.ino` | Hauptlogik, Menü, Config, Statusleiste |
| `esp32-tft-farm.ino` | **Turino** (Hof-Simulation) |
| `esp32-tft-pins.ino` | **alle Pin-Defines** (hier ändern) |
| `esp32-tft-boot.ino` | Bootscreen, Logo-Scan, BMP-Loader |
| `esp32-tft-led.ino` | LED Status/Ambient/Verläufe/FX/Boot-Animation |
| `esp32-tft-wled.ino` | **WLED-Liste, Steuerung, Ambient-Sync** |
| `esp32-tft-einstellungen.ino` | alle Einstellungsseiten |
| `esp32-tft-netzwerk.ino` | WiFi, mDNS, Web-OTA, optional ArduinoOTA |
| `esp32-tft-spiele.ino` / `esp32-tft-programme.ino` | Übersichtsmenüs mit Icons |
| `esp32-tft-feedback.ino` | Vibration + Buzzer |
| `CHANGELOG.md` | Versionshistorie |

---

## Changelog

Siehe **[CHANGELOG.md](CHANGELOG.md)** – aktuelle Einträge ab **2026-10-18 (V2.4)**.


## Thermostat (V2.6)

Steuerung der Fritz!DECT 302 Heizkörperthermostate über Home Assistant.

| Raum | Climate-Entity | Fenster (optional) |
|------|----------------|--------------------|
| Wohnzimmer | `climate.wohnzimmer_fritzheizungwohnzimmer` | `binary_sensor.heizung_wohnzimmer_window_open` |
| Schlafzimmer | `climate.schlafzimmer_fritzheizungschlafzimmer` | `binary_sensor.heizung_schlafzimmer_window_open` |

- Kreisbogen: Solltemperatur per Touch feinjustieren
- Buttons **Aus** / **Heizen** (`climate.set_hvac_mode`)
- Fenster offen/zu in der UI
- HA-URL und Token in `secrets.h` (wie bei Schalter)

---

## Turino

TuriOS-Version des Pygame-Projekts aus `turino-seed-farm-main`. Das Spiel ist über **Spiele → Seite 2 → Turino** erreichbar. Der Home-Button speichert und kehrt ins Hauptmenü zurück.

Steuerung: Pfeiltasten unten oder Tippen auf die Karte bewegen eine Kachel. **OK** benutzt das aktive Werkzeug oder interagiert mit einem Gebäude. **Tasche** wählt Saatgut und Hofdekoration. Die Tasche enthält außerdem **Karte**, **Aufgaben** und **Neues Spiel**. In der Weltkarte liegen drei SD-Spielstände unter „Slot - / Slot +“.

Enthaltene Spielsysteme: 60×80 Hof, elf Saaten, Jahreszeiten, Regen/Schnee, Tageswechsel, Energie und Werkzeugstufen; Brunnen, Sprinkler, Obstbäume, Dünger und Dekoration; Kühe, Schafe, Hühner und Ziegen mit Alter, Zufriedenheit, täglichem Bürsten, Tierpflege und Verkauf, dazu Silo und Stallausbau; Küche, Webstuhl, sieben Rezepte, Laden, Verkauf und drei Lieferaufträge; Stadt, Wald, Angeln, Erzabbau und sieben Höhlenebenen; Freundschaft, Geschenke, Partnerschaft, Aufgaben und Erfolge. Spielstände werden automatisch, beim Schlafen und beim Verlassen gespeichert. Alte `/turino/save.txt`-Spielstände werden als Slot 1 gelesen.

Die Eingabe und Anzeige sind für den 320×240-Touchscreen angepasst. Pygame-spezifische Partikel, Hintergrundmusik, freie Namenseingabe und NPC-Tagesrouten sind nicht 1:1 übernommen; kurze Hardware- und LED-Rückmeldungen bleiben aktiv.

Texturen: Der vollständige Satz liegt unter [`../sd/texturen/turino/textures`](../sd/texturen/turino/textures). Spieltexturen sind optionale 32×32-RGB565-Rohdateien mit 4-Byte-Header (Breite/Höhe, Little Endian), danach 2048 Byte Pixeldaten (RGB565 Little Endian); Magenta `0xF81F` ist transparent. Fehlt eine Datei, zeichnet die Firmware Ersatzgrafik. Der Generator `tools/make_turino_sprites.py` erstellt alle 107 Spieltexturen an diesem Pfad. Die genaue Texturliste und mögliche optionale Dateien stehen in [`../sd/turino/TEXTUREN_FEHLEN.md`](../sd/turino/TEXTUREN_FEHLEN.md).



## SD-Pfade in 3.2

Grafiken liegen unter /texturen/ui, /texturen/icons, /texturen/boot und /texturen/turino/textures. Turino prüft zusätzlich /texturen/turino/sprites/turino für ältere Sprites. Tetris speichert unter /highscores/tetris_hs.txt. Spielstände bleiben unter /turino. Boot-PNGs werden bei installierter Bibliothek PNGdec angeboten, andernfalls stehen die BMPs zur Verfügung.

## Lampe

Beim Öffnen leuchten die Lampenfläche und der RGBW-Weißkanal mit voller Helligkeit. Der LED-Streifen bleibt auch nach dem Verlassen eingeschaltet. Über „Licht ausschalten“ in der Lampenansicht werden die LEDs ausgeschaltet. Dabei wird der LED-Hauptschalter deaktiviert.

## Reihenfolge der Einstellungen

Zeilenweise werden SD-Karte, OTA, Themes, Uhrzeit, Display, Temp., Boot, LED, Highscore, Touch, Standby und Feedback angezeigt. Das Pokal-Symbol liegt unter /texturen/icons/highscore.bmp (40 × 40 Pixel, 24-Bit-BMP).

## Turino-Grafiken

Die 107 Spielgrafiken liegen als unkomprimierte 32 × 32 Pixel große 24-Bit-BMPs unter /texturen/turino/textures/. Magenta RGB 255, 0, 255 ist transparent. Der Lader bevorzugt BMP und fällt auf die vorhandenen RAW-Dateien zurück. Die lokale Übersicht liegt in turino_uebersicht.png.

## Turino-Boden

Unter /texturen/turino/textures/ liegen die 32 × 32 Pixel großen Boden-BMPs. Die Wiesenvarianten g_gras_hof_0 bis 2, g_gras_wald_0 bis 2 und g_gras_stadt_0 bis 2 werden je Gebiet stabil verteilt. Die gemeinsamen Außenkanten passen zusammen. Übergänge zu Erde, Wegen und Wasser werden auf der Wiesenseite gemischt. Fehlen Varianten, wird g_gras verwendet.

## Darstellungskorrekturen

Die Statusleiste füllt 320 × 22 Pixel ohne Rahmen. Kacheltexte haben einheitlichen Innenabstand und Schriftgrad. Turino verwendet eine explizite RGB565-Byte-Reihenfolge.

## UI-Rahmen

Rahmen liegen unter /texturen/ui/rahmen/. Die 3-Tage-Wettervorschau verwendet wetter_3tage_320x218.bmp (320 × 218 Pixel, unkomprimiertes 24-Bit-BMP). Ausschließlich RGB 255, 0, 255 (#FF00FF) ist transparent. Der Rahmen wird über dem Hintergrund und unter den Wetterdaten gezeichnet. Fehlt die Datei, bleibt die Vorschau ohne Rahmen nutzbar.
