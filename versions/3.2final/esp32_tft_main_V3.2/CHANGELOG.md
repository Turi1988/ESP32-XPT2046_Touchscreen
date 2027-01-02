# Changelog

Alle wesentlichen Änderungen an diesem Projekt werden in dieser Datei dokumentiert.

Format pro Eintrag:

~~~text
## YYYY-MM-DD  (Version / Hinweis optional)

- Kurze Beschreibung der Änderung oder des neuen Features
~~~

Die Version muss nicht bei jedem Eintrag erhöht werden. Das Datum ist die maßgebliche Sortierung.
Einträge weiter in der Vergangenheit sind aus GitHub-Commits, Dateinamen (V1.1 → V1.4 → V1.5) und dem aktuellen Code rekonstruiert.

---
## 2027-01-01  (V3.2 – Final)

- Kachel-BMPs werden zeilenweise gelesen. Dadurch entfaellt der bisherige grosse temporaere Heap-Puffer. Fehlgeschlagene Ladevorgaenge werden im seriellen Monitor gemeldet.
- Statusleisten nutzen die inneren Bildbereiche der vorhandenen BMPs auf der gesamten Flaeche von 320 x 22 Pixeln ohne ausgesparte Ecken oder eingemalten Rahmen.
- Turino reserviert Sprite-Puffer einzeln, gibt sie beim Verlassen frei und versucht fehlgeschlagene Ladevorgaenge erneut. Der allgemeine Grafikcache wird beim Spielstart geleert.

- Turino zeichnet Zaeune passend zu den direkten Nachbarn. Neue BMPs fuer waagerechte und senkrechte Strecken, vier Ecken, Enden, T-Stuecke und Kreuzungen liegen unter `sd/texturen/turino/textures/`.

- UTF-8-BOM aus der Turino-Quelldatei entfernt, damit Arduino die Sketch-Dateien zusammenführen kann. 4-MB-Partitionstabelle mit zwei OTA-Slots ergänzt.

- Statusleisten-BMP bleibt sichtbar und wird je Thema im RAM zwischengespeichert. Fehlgeschlagene Ladevorgaenge werden mit Abstand wiederholt.
- Wetterrahmen wird auch ohne Vorhersagedaten angezeigt. Bei fehlgeschlagenem Abruf bleiben vorhandene Vorhersagen erhalten. Fehlende Daten werden bei bestehender WLAN-Verbindung erneut angefragt.
- Beschriftungen in allen Menue-Kacheln nach oben versetzt. Die zugehoerigen Symbole wurden fuer mehr Abstand ebenfalls versetzt.
- Menuesymbole verwenden den Grafikcache. SD-Dateien werden vor der TFT-Ausgabe freigegeben.

- Metallische Gitterrahmen-BMP für die 3-Tage-Wettervorschau ergänzt. Wiederverwendbarer 24-Bit-BMP-Lader mit exaktem Magenta-Farbschlüssel.

- Kacheltexte erhalten einheitlichen Innenabstand und Schriftgrad. Turino verwendet eine explizite RGB565-Byte-Reihenfolge.

- Acht nahtlose Turino-Bodentexturen übernommen. Neun Wiesenvarianten für Hof, Wald und Stadt mit gemeinsamen Kanten und Übergängen ergänzt.

- 107 neue Turino-BMPs aus dem gelieferten Archiv übernommen. Der Lader bevorzugt 24-Bit-BMPs und verwendet bei fehlenden oder ungültigen Dateien weiterhin RAW.

- Einstellungen neu sortiert. Highscore nutzt ein neues Pokal-Symbol (40 × 40, 24-Bit-BMP).

- Die Lampe leuchtet mit maximalem Weiß am RGBW-Streifen weiter, bis die Schaltfläche „Licht ausschalten“ gedrückt wird. Das Verlassen der Ansicht schaltet sie nicht ab.

- Statusleisten werden vollflächig bis an die Bildschirmränder gezeichnet.
- Die Kacheltransparenz erkennt auch magentafarbene Randmischungen. Kachelnamen werden innerhalb der Kachel ausgerichtet und bei Bedarf zweizeilig dargestellt.
- Die Hauptmenü-Kacheln zeigen Temperaturen und Einstellungen ausgeschrieben.

- Arbeitskopie von V3.1 mit vollständigem Sketch und SD-Daten angelegt.

---

## 2027-01-01  (V3.1 – BMP-Symbole und Spielgrafiken)

- WLAN mit vier Stufen, Bluetooth, SD, Akku mit fünf Stufen, OTA und Home erhalten eigene 24-Bit-BMPs in /texturen/ui/symbole/.
- Thermostat verwendet Fensterbilder für offen, geschlossen und unbekannt sowie zwei Zustände für das Thermostat-Symbol in der Seitenleiste. Paint nutzt eigene Symbole für Löschen und Speichern.
- Die 13 deutschen Wetter-BMPs aus /texturen/icons/wetter/ werden in der Wetteransicht, im Standby und für Sonne, Regen und Gewitter in Tycoon genutzt.
- Würfel, Tic-Tac-Toe, Vier gewinnt, Snake, Tetris, Rohr Mania, Memory, Sudoku, Air Hockey und Breakout verwenden BMPs aus /texturen/spiele/. Zahlen, Auswahlrahmen und Spielzustände bleiben dynamisch.
- Theme-Hintergründe unter dark.bmp, silber.bmp, blau.bmp, neon_gruen.bmp und neon_violett_cyan.bmp ergänzt. Die bisherigen langen Namen bleiben als Rückfall erhalten.
- Einstellungen verwenden die Menüicons themes.bmp und boot.bmp.
- Gemeinsamen BMP-Lader mit Skalierung, Magenta-Transparenz und begrenztem RAM-Cache ergänzt. Bei fehlenden oder nicht ladbaren Symbolen bleibt die gezeichnete Ersatzdarstellung verfügbar.
- Grafikgeneratoren und Dateiliste dokumentiert. Die Generatoren benötigen keine zusätzlichen Python-Pakete.

---

## 2027-01-01  (V3.1 – SD-Ordner und Wetter)

- Grafikzugriffe auf /texturen/ui, /texturen/icons, /texturen/boot und /texturen/turino umgestellt.
- Wetteransichten verwenden den ausgewählten Theme-Hintergrund. Hintergrunddateien werden eindeutig dem Theme zugeordnet.
- Dunkle Hintergrundvariante für Dark ergänzt.
- Tetris-Highscore nach /highscores/tetris_hs.txt verschoben.
- Bootlogos aus dem neuen Ordner einschließlich PNG bei verfügbarer PNGdec-Bibliothek auswählbar.

---

## 2026-12-31  (V3.1 – Taschenlampe und Tic-Tac-Toe)
- Taschenlampe steuert zusätzlich den SK6812-RGBW-Streifen: Weißkanal auf voller Helligkeit; Helligkeit wird beim Verlassen wiederhergestellt
- Tic-Tac-Toe zeigt eine laufende Siegesserie, startet nach einem Computersieg automatisch die nächste Runde und bietet nach Niederlage Neustart, Spieleauswahl oder Hauptmenü
- Tic-Tac-Toe-Ansichten verwenden den aktuellen Theme-Hintergrund; Highscore speichert die beste Siegesserie

---
## 2026-12-31  (Turino Port)
- Turino auf 60×80 Kacheln erweitert und um elf Pflanzen, vier Tierarten, Jahreszeiten, Wetter, sieben Höhlenebenen, Stadt, Wald, Angeln, Erzabbau, Handwerk und Dekoration ergänzt
- Drei Spielstände, lokale Kartenspeicher, Stall- und Silostufen, NPC-Freundschaften, Geschenke, Partnerschaft, Lieferaufträge und Aufgaben eingebunden
- Texturgenerator erzeugt 107 32×32-RGB565-Sprites unter `sd/turino/textures/`; die Firmware zeichnet bei fehlenden optionalen Dateien Ersatzgrafik
- Alten Speicherstand `/turino/save.txt` als Slot 1 weiter lesbar gemacht
- Stallmenü um Tieralter, Zufriedenheit, Namen, Bürsten, Produktabholung und individuellen Verkauf erweitert; Bürstenstufen und Tierdaten werden mitgespeichert

---
## 2026-12-31  (V3.0 – Bugfixes und Web-Upload)
- Kachelnamen im Haupt-, Spiele-, Programme- und Einstellungsmenü weiter in die Kachelinnenseite versetzt; lange Hauptmenü-Namen gekürzt
- Themes mit Hauptschalter sowie getrennten Schaltern für Statusleiste, Kacheln und Hintergrund; Auswahl wird auf SD gespeichert
- 24-Bit-BMP-Hintergründe mit 320×218 Pixeln aus `/ui/hintergrundbilder/` für Hauptmenü, Einstellungen, SD, Info und Würfel
- Einheitliche 68×78-Pixel-Menükacheln; Einstellungen auf zwei Seiten mit 4×2-Raster erweitert
- WLED-Eingabetastatur registriert alle Buchstaben einschließlich Y, Z und Leerzeichen sowie BS, OK und Abbruch
- WLED-Steuerseite ordnet Farb- und Effektfelder neu an, damit Senden nicht mehr überlappt; der HTTP-Status wird nach jeder Übertragung angezeigt
- Beim Öffnen von Spiele, Einstellungen und Programme wird die Zielseite nicht erneut durch den Auswahl-Blinktimer neu gezeichnet
- OTA-Seite erklärt das benötigte Firmwareformat `.bin`
- SD-Dateibrowser kann Dateien in den aktuell geöffneten Ordner hochladen und gleichnamige Dateien sicher ersetzen

---
## 2026-12-31  (V2.8 – Icons)
-neue Icons erstellt und auf sd geladen
---

## 2026-12-31  (V2.9 – UI-Themes)
- Themes-Auswahl in Einstellungen mit dark, silber, blau, neon_gruen und neon_violett_cyan
- Themen-BMPs für Startleiste und Menü-Kacheln direkt von der SD-Karte geladen
- Auswahl in `/config.txt` gespeichert und nach Auswahl sofort angewendet
- Fehlende BMPs fallen auf die bisherige gezeichnete Oberfläche zurück
- Magenta-Matte und verbundene Antialias-Randpixel werden transparent gezeichnet

---

## 2026-12-29  (V2.7 – Turino)

### Version
- Kopie von V2.6, Ordner `esp32_tft_main_V2.7`, Hauptdatei `esp32_tft_main_V2.7.ino`
- `FIRMWARE_VERSION` ist **V2.7** (Info-Seite und Web-UI)
- V2.6 bleibt unverändert

### Spiel Turino
- Neue Datei `esp32-tft-farm.ino`, `SPIEL_TURINO` (10)
- Kachel **Turino** auf Spiele-Seite 2 (neben Breakout und Tic Tac Toe)
- Home-Button unverändert: Statusleiste rechts, speichert und geht ins Hauptmenü
- Draufsicht-Hof 22×16 Kacheln, Kamera folgt der Figur, sichtbar 10×5 Kacheln à 32×32
- Pflügen, Säen, Gießen (Brunnen + Kanne, Reichweite = Stufe 1–3), Ernten, Tag/Nacht, Energie
- Kuh (Milch) und Schaf (Wolle), Stall, Versandkiste, Laden, Hausausbau in 3 Stufen
- Tasche mit Name, Anzahl und Beschreibung; Werkzeug + Stufe in der Spielleiste
- Speicherstand `/turino/save.txt`
- Sprites optional als RGB565-Rohformat unter `/sprites/turino/*.raw` (Magenta transparent), sonst Ersatzgrafik
- Vorlage und Icon: `artifacts/SD-Karte/sprites/turino/` und `icons/turino.bmp`
- Untere Steuerleiste auf die 240-Pixel-Displayhöhe angepasst
- Spielstand wird über eine temporäre Datei ersetzt, statt an alte Daten angehängt zu werden
- Sprite-Generator legt seine SD-Karten-Ausgabe im dokumentierten `artifacts/SD-Karte/`-Ordner ab

---

## 2026-12-27  (V2.6 – Thermostat Fix)

- Ist-Temperatur: robustes HA-JSON-Parsing (Roh-Scan + DynamicJsonDocument), Serial-Debug
- Shortcuts laut Screenshot 2: **Eco / Komfort / Boost** + **Aus / Heizen** (farbig nach Status)
- Preset via `climate.set_preset_mode`

---



## 2026-12-27  (V2.6 – Thermostat Wohnzimmer/Schlafzimmer)

### Thermostat (neu)
- Neue Hauptmenü-Kachel **Thermostat** (unten Mitte, 3. Reihe)
- Ansicht `view_index == 8`, Datei `esp32-tft-thermostat.ino`
- Linke Seitenleiste (~20 %): Umschaltung **Wohnzimmer** / **Schlafzimmer** (Wohnzimmer Standard)
- Kreis-Thermostat (offener Bogen) wie HA/Fritz-UI: Status, Ist-Temperatur groß, Soll darunter
- Feinjustage der Solltemperatur per Touch auf dem Bogen (0,5-°C-Schritte, 5–30 °C)
- Schnellaktionen **Aus** / **Heizen** (Symbole Power/Flamme, farbig je nach Status)
- Fenster-Erkennung: Icon + Text (offen/zu); Attribute `window_open` bzw. Binary-Sensor
- Home Assistant Entities:
  - `climate.wohnzimmer_fritzheizungwohnzimmer`
  - `climate.schlafzimmer_fritzheizungschlafzimmer`
  - optional `binary_sensor.heizung_wohnzimmer_window_open` / `_schlafzimmer_`
- API: `climate/set_temperature`, `climate/set_hvac_mode`, State-Polling ca. 8 s
- Statusleiste + Home-Button wie im restlichen TuriOS

### Version
- Firmware **V2.6**, Hauptdatei `esp32_tft_main_V2.6.ino`
- Ordner `esp32_tft_main_V2.6` (V2.5 unverändert)

---


## 2026-10-18  (V2.3 – Config-Persistenz, LED-Test/Verläufe, WLED)

### Allgemein
- **Alle Einstellungen** werden auf der SD gespeichert und nach dem Start wiederhergestellt:
  - `/config.txt`: Rotation, Standby, Boot, Touch-Kalibrierung (`txmin/txmax/tymin/tymax`), LED-*, Feedback-*
  - `/temp_offset.txt`: Temperatur-Offsets
  - `/wled_devices.txt`: gespeicherte WLED-Boards (Name|IP|Ambient-Sync)
- Touch-Kalibrierung wird nach Abschluss automatisch in die Config geschrieben

### Einstellungen → LED
- **Einzel-LED-Test**: Buttons **WLAN / BT / SD / Akku / OTA / Allg** – leuchten die jeweilige LED kurz in Funktionsfarbe
- Weiterhin **Test-Sequenz** (Lauf durch alle LEDs)
- **Ambient-Farbverläufe**: drei neue Buttons unter Ambient
  - **Regenbg.** (Regenbogen über den Strip)
  - **Sonne** (Sonnenuntergang Orange→Rot→Violett)
  - **Ozean** (Cyan→Blau→Türkis)
  - Nochmal tippen schaltet den Verlauf aus; Farbwahl/Animation deaktiviert den Verlauf

### Programme → WLED (neu)
- Neue Kachel **WLED** auf Programme-Seite 2
- Geräteliste mit Name + IP, **Del**, Checkbox **Ambient-Sync**
- Hinzufügen: IP-Tastatur → Name-Tastatur, Speicherung auf SD
- Steuer-UI pro Board: An/Aus, Helligkeit, 10 Farben, 8 Effekte (Solid/Blink/Breathe/Rainbow/Fire/Meteor/Plasma/Candle)
- JSON-API `http://IP/json/state` und Info über `/json/info`
- **Ambient-Sync**: ausgewählte Boards folgen Farbe/Helligkeit des lokalen Ambient-Lichts (bei LED-Einstellungsänderung)

### Version
- Firmware **V2.3**, Hauptdatei `esp32_tft_main_V2.3.ino`

---


## 2026-10-18  (V2.4 – Web-UI, SD-Browser, LED-Layout)

### Web-Oberfläche
- Startseite `/` mit Struktur: Systeminfos (IP, SSID, RSSI, Heap, Uptime, SD, Akku), aktuelle Einstellungen, Navigation
- **`/settings`**: Standby, Rotation, Boot, LED (Aktiv/Ambient/Status/Leiste/Helligkeit/RGB/Animation/Verlauf) – speichert auf SD
- **`/sd`**: Dateibrowser (Ordner navigieren, Download) – behebt bisheriges **404**
- **`/sd/download?path=`**: Datei-Download
- `/update` OTA unverändert, optisch an UI angepasst

### LED-Einstellungen (Display 320×240)
- Layout **neu komprimiert**, damit nichts aus dem Bild rutscht
- Steuerung: 4 kompakte Zeilen + Helligkeit/Sequenz + Einzel-LED-Test in einer Zeile
- Ambient: Farben, Animation und Verläufe vollständig sichtbar unterhalb des Headers
- Ursache der Abschneidung: zu große Zeilenabstände nach zusätzlichen Buttons (nutzbare Höhe nur ~218 px)

### Version
- Firmware **V2.4**, Hauptdatei `esp32_tft_main_V2.4.ino`

---


## 2026-10-18  (V2.4 – OTA-Schalter, robustes Web-OTA)

### OTA
- **Ursache „OTA kaputt“ in V2.3:** `USE_ARDUINO_OTA` ist **Compile-Flag** (Standard 0 wegen Flash). Arduino-IDE-Netzwerkport fehlt dann bewusst – **kein Laufzeit-Bug**, aber leicht zu verwechseln mit Web-OTA.
- **Web-OTA** (`/update`) ist im Binary und bleibt der empfohlene Weg.
- Neu: **Einstellungen → OTA**
  - **Web-OTA An/Aus** (gespeichert als `ota_web` in `/config.txt`)
  - Anzeige IP/`esp32-tft.local/update`, Statuszeile
  - **Dienste neu starten** (falls WLAN erst spaeter da war)
- Web-UI `/settings` ebenfalls mit Web-OTA-Schalter
- Upload wird abgelehnt, wenn Web-OTA aus ist
- Statusleisten-OTA-Icon nur aktiv bei WLAN **und** Web-OTA an
- **Nachzug:** Webserver startet automatisch nach, wenn WLAN nach dem Boot noch nicht stand (`netz_server_gestartet`)
- Arduino-IDE-OTA weiterhin nur mit `USE_ARDUINO_OTA 1` (Flash-Kosten) – **nicht** per Schalter nachladbar

---


## 2026-10-19  (V2.5 – Design 1 Soft Dark, Icons, Header, SD-Boot)

### Design
- Soft Dark: einheitliche Schiefer-Kacheln, farbige Icons, Verlauf-Hintergrund
- Alle Menüs (Haupt, Spiele, Programme, Einstellungen) gleicher Stil
- Icons von SD `/icons/*.bmp` (Magenta transparent), Fallback Zeichnung

### Header
- Rechtsbündig vor Home: WLAN · BT · SD | Akku+% | OTA | Home

### SD-Boot
- `sd_mount_nur` ohne Schreibtest beim Boot; längere Pause, mehr Retries
- Vorlage: `artifacts/SD-Karte/` auf die Karte kopieren

---

## 2026-10-18  (V2.2 – LED-Effekte, UI, Boot-Logos, Flash)

### LED
- **Event-System** (`led_fx_*`): kurze Effekte überschreiben Status/Ambient
  - Success (äußere 2 LEDs grün), Fail (rot pulsierend), Win, Level-up, Flash, Dice, Paint-Farbe
- **Integrationen**: Tetris, Memory, Snake, Breakout, Tic Tac Toe, 4 Gewinnt, Würfel, Paint, Schalter
- **Bugfix Ambient-Animation**: Button-IDs 30–32 kollidierten mit Farb-IDs 20–35 → jetzt **40–42**
- **Boot-LED-Animation**: Auffüllen (Blau/Cyan) → Chase → warmes Aufleuchten → Fade

### Menü / UI
- **Gemeinsamer Kachel-Stil** `menu_kachel_zeichnen()` (Glanz, Rundung, Symbol + Label)
- **Hauptmenü, Spiele, Programme** mit eigenen Symbolen (App-Icon-Stil)
- **SD-Karte**: Kachel von Programme (Seite 2) nach **Einstellungen** verschoben; Home von SD zurück zu Einstellungen

### Boot / Logos
- Mehrere Bootlogos auf SD unter **`/boot/*.bmp`** (max. 12, 16-/24-Bit unkomprimiert)
- Legacy weiterhin: `/turios_logo.bmp` im Root
- **Einstellungen → Boot**: An/Aus, Modus **Fest** / **Rotierend**, Logo wählen (`<` / `>`)
- Config: `boot`, `boot_mode`, `boot_idx` in `/config.txt`
- PNG-Logo optional (`USE_BOOT_PNG 1` + PNGdec) – kostet Flash

### Flash-Optimierung
- `USE_BOOT_PNG` Standard **0** (BMP statt PNGdec)
- `USE_ARDUINO_OTA` Standard **0** (Web-OTA `/update` bleibt aktiv)
- PNGdec nicht mehr global in der Main-Datei eingebunden
- `#pragma GCC optimize ("Os")` in den größten Quelldateien
- **Sketch ~1,36 MB:** Default-Partition (1,25 MB) ist zu klein → Schema **„Minimal SPIFFS (1.9MB APP with OTA)“**
- Optional IDE: Bluetooth **Disabled**, Core Debug Level **None**

### Bugfixes
- Namenskonflikt `led_fx_start` (Variable vs. Funktion) → Variable heißt `led_fx_t0`
- Boot-SD-Zugriff über `tft.getSPIinstance()` (wie SD-Test)

## 2026-10-17  (V2.2)

- Firmware-Version: **V2.2** (`esp32_tft_main_V2.2.ino`)
- **Zentrale Pin-Datei** `esp32-tft-pins.ino`: alle GPIOs an einer Stelle (Touch, SD, LED, Feedback, Akku)
- **OTA / Netzwerk**
  - `USE_ARDUINO_OTA` war in V2.2 zunächst 1; ab 2026-10-18 Standard wieder **0** (Flash)
  - mDNS (`esp32-tft.local`) + HTTP- und Arduino-Service
  - Web-OTA unverändert unter `/update`
- **SD vor Bootscreen**
  - längere Power-On-Pause, zweiter Mount-Versuch wenn erster scheitert
  - Config und Bootlogo können so zuverlässiger von der SD geladen werden
- **Hauptmenü-Kacheln** modernisiert (größere Rundung, farbige Icons + Label, App-Icon-Stil)
- **Statusleiste**
  - Icon-Reihenfolge = LED-Strip Index 0→4: WLAN → BT → SD → Akku(+%) → OTA
  - LED 0 = erste LED am Data-In des Strips (Spannungs-/Signaleingang)
  - Layout optimiert (kein Überlappen / kein Überstehen)
  - Bei aktivem Ambient optional in Ambient-Farbe getönt
  - Neue Option unter Einstellungen → LED → **Leiste** An/Aus (`led_header` in `/config.txt`)
- **LED Animation**: Fest / Atem / Lauf wieder wählbar; Auswahl aktiviert Ambient automatisch; größere Buttons
- **Touch-Kalibrierung**: Abbrechen-Button in die Mitte verschoben (keine Überlappung mit Ecke)
- **Temp-Offsets**: robusteres Speichern/Laden (`/temp_offset.txt`, Remove+Rewrite, Dezimal-Komma)
- README komplett auf V2.2 aktualisiert

## 2026-10-17  (V2.1)

- Firmware-Version: **V2.1**
- **Akku-Messung** über GPIO35 (ADC): Prozentanzeige in der Statusleiste neben Akku-Icon
  - Stufen-Icons: leer / 1/4 / 1/2 / 3/4 / voll
  - Kalibrierung: `AKKU_MV_LEER` / `AKKU_MV_VOLL` in der Hauptdatei anpassen (Spannungsteiler)
  - Messung alle 5 s, Mittelwert aus 8 Samples
- **Vibrationsmotor + Buzzer** (neue Datei `esp32-tft-feedback.ino`)
  - Pins nur oben in der Datei eintragen (`VIBE_PIN`, `BUZZER_PIN`, Standard 26 / 32)
  - Vibration: kurz / lang / 2× kurz; Intensität 0–100 %
  - Buzzer: kurz / lang / Warn-Ton; Lautstärke 0–100 %, Stumm-Schalter
  - Automatische Akku-Warnung bei ≤25 % (2× kurz vibrieren + Warnton, einmalig bis >30 %)
  - Einstellungen → neue Kachel **Feedback** (Tabs Vibration / Buzzer)
  - Einstellungen werden in `/config.txt` gespeichert
- **LED-Einstellungen**: zwei Registerkarten
  - **Steuerung**: Aktiv / Ambient / Status / Helligkeit / Test-Sequenz
  - **Ambient**: 16 Farben in 2 Reihen (bleiben im Display), Animation Fest / Atem / Lauflicht
  - Animation und Farben werden auf SD gespeichert (`led_anim`, …)
- **Paint**: Bestätigung „Bild gespeichert“ nur noch in der Werkzeugleiste – übermalt das Bild nicht mehr
- Temp-Offsets und LED-Config wurden bereits auf SD persistiert (unverändert bestätigt)

## 2026-10-17  (V2.0)

- Firmware-Version: **V2.0**
- **LED-Streifen** (SK6812/WS2814 RGBW, 6 LEDs, GPIO25 / D25, Color Order GRBW)
  - Neue Datei: `esp32-tft-led.ino`
  - LED-Adressen im Kopf kommentiert: 0=WLAN, 1=BT, 2=SD, 3=Akku, 4=OTA, 5=Allgemein
  - Einstellungen → neue Kachel **LED**
  - Menü: Aktiv An/Aus (Standard An), Ambient An/Aus + Farbpalette, Status-Modus An/Aus,
    Helligkeit ± (0–100 %), Test-Sequenz
  - Status-Modus spiegelt WLAN/BT/SD/Akku auf die LEDs (ca. 1×/s)
  - Einstellungen werden in `/config.txt` gespeichert (led_aktiv, led_ambient, led_bri, …)
  - Bibliothek: Adafruit NeoPixel (NEO_GRBW)

## 2026-10-17  (V1.9)

- Hauptdatei: `esp32_tft_main_V1.9.ino`
- **Standard-Rotation 180°** (`bildschirm_rotation = 3`) beim Start
- Programme → Info: **Versionsnummer** (FIRMWARE_VERSION "V1.9")
- Einstellungen: neue Kachel **Boot** – Bootscreen An/Aus (gespeichert auf SD `/config.txt`)
- Config auf SD: Rotation, Standby-Timeout und Boot-Flag (`/config.txt`)
- Temp-Kalibrierung: Offsets werden auf SD gespeichert/geladen (`/temp_offset.txt`)
- **Tetris**: Hauptmenü mit Start + **Startgeschwindigkeit** (Langsam/Normal/Schnell)
- **Breakout**: Hauptmenü mit Start + **Startgeschwindigkeit** (Langsam/Normal/Schnell)
- Flash-schonend: kein PNG/OTA-Zwang, kleine Menü-UIs

## 2026-10-17  (V1.8)

- Hauptdatei umbenannt: `esp32_tft_main_V1.8.ino`
- Seitenanzeige Spiele/Programme: **nicht mehr in der Statusleiste**, sondern darunter (`< 1/2 >`) – kein Überlappen/Flackern mit Status-Icons
- Kacheln etwas niedriger, damit die Seitenanzeige darunter Platz hat
- Temp-Kalibrierung: Offset-Limit von ±5,0 °C auf **±15,0 °C** erweitert
- Neues Spiel **Tic Tac Toe** (`esp32-tft-tictactoe.ino`, `SPIEL_TICTACTOE`) auf Spiele-Seite 2
  - Menü: Singleplayer (vs. Computer) / Multiplayer / Highscores
  - KI: gewinnen → blocken → Mitte → Ecke
  - Highscore: Siege gegen die KI (`/highscores/tictactoe.txt`)
  - Statusleiste/Home sichtbar

## 2026-10-17

- Home-Button: neues Haus-Icon im Stil der Statusleisten-Icons (statt klobigem „H“-Button)
- Home-Icon wird bei jedem Header-Update mitgezeichnet (1-s-Refresh), damit es in Spielen nicht verschwindet
- Snake / Tycoon: nach `fillScreen` wieder `header_zeichnen()` – Home-Button bleibt sichtbar
- Snake-Kopfzeile: Punkte/HS unter dem globalen Header statt Header zu überschreiben
- Tetris: Spielfeld horizontal zentriert (Feld + Info-Spalte)
- Tetris: Pause-Button unter Score/Level/Lines, nicht mehr über „NEXT“
- Tetris: „NEXT“ → „Naechster Stein“ (deutsch)
- Tetris: Score-Bereich wird vor dem Neuzeichnen geleert (keine Geisterziffern)
- Einstellungen: neue Kachel **Display** – Bildschirm + Touch 0° / 180° drehen
- Einstellungen-Übersicht: Layout 3+2 Kacheln (Standby, Uhrzeit, Touch, Highscores, Display)

- **Spiele-Menü**: zwei Seiten (1/2, 2/2) – Seitenzahl mittig in der Kopfleiste antippen wechselt
- Seite 1: Snake, Pipe Mania, Tycoon, Sudoku, Memory, 4 Gewinnt, Air Hockey, Tetris
- Seite 2: Breakout + 7 freie Platzhalter-Kacheln für weitere Spiele
- **Programme-Menü**: unverändert zwei Seiten mit Seitenzahl-Umschaltung (bereits vorhanden)
- Neues Spiel **Breakout** (`esp32-tft-breakout.ino`, `SPIEL_BREAKOUT`)
  - Schläger unten folgt dem Finger (kontinuierlicher Touch)
  - Ball, bunte Ziegel (normale + harte mit 2 Treffern), 5 Level
  - Leben, Score, Level-Bonus, Highscore auf SD (`/highscores/breakout.txt`)
  - Statusleiste/Home bleiben sichtbar
  - Einstellungen → Highscores löschen kennt Breakout-HS

- **Flash-Optimierung** (Sketch war >100 % Programmspeicher):
  - `USE_BOOT_PNG 0` (Standard): PNGdec-Logo deaktiviert, Text-Bootscreen – großer Flash-Gewinn
  - `USE_ARDUINO_OTA 0` (Standard): nur noch Web-OTA, kein ArduinoOTA-Bibliothekscode
  - Breakout kompakter, Level prozedural (keine großen Level-Arrays)
  - Serial-Debug-Ausgaben in Main/SD/WLAN stark reduziert
  - OTA-HTML-Seite gekürzt
  - Zum Reaktivieren: in `esp32-tft-boot.ino` bzw. `esp32-tft-netzwerk.ino` auf `1` setzen (braucht ggf. größeres Partition-Schema)


- Einstellungen: neue Kachel **Temp.** – Kalibrier-Offset pro Sensor (− / + in 0,1 °C)
  - Wohnzimmer, Schlafzimmer, Balkon, Serverschrank
  - Anzeige = Messwert + Offset (Bereich −5,0 … +5,0)

- Flash: Netzwerk-Webserver auf reines Web-OTA reduziert (kein SD-Browser, kein mDNS)
- Flash: restliche Serial-Debug-Ausgaben in Temp/Wetter/Schalter entfernt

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


