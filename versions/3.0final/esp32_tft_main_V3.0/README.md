# ESP32 TFT – Turios Panel (V3.0)

Kompakte Touch-Oberfläche auf **ESP32** mit **2,8″ TFT (240×320, ILI9341)** und resistivem **XPT2046-Touch**.

Hauptdatei: `esp32_tft_main_V3.0.ino`  
Weitere Funktionen liegen in zusätzlichen `.ino`-Dateien im gleichen Ordner (Arduino-Mehrdatei-Sketch).

## UI-Themes

Unter **Einstellungen → Themes** gibt es Schiebeschalter für **Themes**, **Statusleiste**, **Kacheln** und **Hintergrund**. Der Hauptschalter stellt beim Einschalten automatisch alle drei Ebenen an. Statusleiste, Kacheln und Hintergrund lassen sich danach einzeln wieder abschalten. Die Einstellung und die Wahl zwischen `dark`, `silber`, `blau`, `neon_gruen` und `neon_violett_cyan` werden in `/config.txt` gespeichert.

Die SD-Karte benötigt diese Dateien:

```text
/ui/startleiste/startleiste_01_dark.bmp
/ui/startleiste/startleiste_02_silber.bmp
/ui/startleiste/startleiste_03_blau.bmp
/ui/startleiste/startleiste_04_neon_gruen.bmp
/ui/startleiste/startleiste_05_neon_violett_cyan.bmp
/ui/kachel/<theme>_78x58.bmp
/ui/kachel/<theme>_68x78.bmp
/ui/kachel/<theme>_72x38.bmp
```

Die BMPs sind unkomprimierte 24-Bit-Dateien. Fehlt ein Bild, zeichnet TuriOS für dieses Element die bisherige Oberfläche. Hauptmenü, Spiele, Programme und Einstellungen verwenden nun einheitliche **68×78-Pixel-Kacheln**. Die Einstellungsseite ist dafür in zwei Seiten aufgeteilt.

Hintergrundbilder kommen nach `/ui/hintergrundbilder/`. TuriOS bevorzugt eine Datei mit dem Namen des gewählten Themes (zum Beispiel `dark.bmp`); falls sie fehlt, lädt es die erste BMP-Datei im Ordner. Jedes Bild muss unkomprimiert, 24-Bit und genau **320×218 Pixel** groß sein. Der Hintergrund wird auf dem Hauptmenü, in Einstellungen, in der SD-Kartenansicht sowie in **Programme → Info** und **Programme → Würfel** gezeigt. Die Spiele- und Programmübersichten erhalten keinen Hintergrund.

---

## Funktionen (Überblick)

| Bereich | Inhalt |
|--------|--------|
| **Boot** | BMP-Logos von SD (`/boot/*.bmp`), Fest oder rotierend; LED-Boot-Animation |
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

Für Web-OTA eine kompilierte ESP32-Firmwaredatei mit der Endung `.bin` auswählen, zum Beispiel `esp32_tft_main_V3.0.ino.bin`. `.ino`-Dateien und ZIP-Archive sind keine Firmware-Uploads.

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
- Optional: **PNGdec** nur wenn `USE_BOOT_PNG 1`

### Feature-Schalter

| Define | Datei | Standard | Bedeutung |
|--------|-------|----------|-----------|
| `USE_BOOT_PNG` | `esp32-tft-boot.ino` | **0** | 1 = PNG-Logo (mehr Flash, PNGdec) |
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
| `/boot/*.bmp` | Bootlogos (max. 12, 16-/24-Bit unkomprimiert, max. ~320×240) |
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
| `esp32_tft_main_V3.0.ino` | Hauptlogik, Menü, Config, Statusleiste |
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

Texturen: Der vollständige Satz liegt unter [`../sd/turino/textures`](../sd/turino/textures). Spieltexturen sind optionale 32×32-RGB565-Rohdateien mit 4-Byte-Header (Breite/Höhe, Little Endian), danach 2048 Byte Pixeldaten (RGB565 Little Endian); Magenta `0xF81F` ist transparent. Fehlt eine Datei, zeichnet die Firmware Ersatzgrafik. Der Generator `tools/make_turino_sprites.py` erstellt alle 107 Spieltexturen an diesem Pfad. Die genaue Texturliste und mögliche optionale Dateien stehen in [`../sd/turino/TEXTUREN_FEHLEN.md`](../sd/turino/TEXTUREN_FEHLEN.md).

