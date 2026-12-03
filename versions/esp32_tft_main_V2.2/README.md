# ESP32 TFT – Turios Panel (V2.2)

Kompakte Touch-Oberfläche auf **ESP32** mit **2,8″ TFT (240×320, ILI9341)** und resistivem **XPT2046-Touch**.

Hauptdatei: `esp32_tft_main_V2.2.ino`  
Weitere Funktionen liegen in zusätzlichen `.ino`-Dateien im gleichen Ordner (Arduino-Mehrdatei-Sketch).

---

## Funktionen (Überblick)

| Bereich | Inhalt |
|--------|--------|
| **Boot** | Text- oder PNG-Logo von SD (`/turios_logo_2c.png`), an/aus in Einstellungen |
| **Hauptmenü** | 6 moderne Kacheln: Temperaturen, Wetter, Spiele, Schalter, Einstellungen, Programme |
| **Standby** | Automatisch nach Timeout: Uhr → Wetter → 3-Tage → Temperaturen |
| **Spiele** | Snake, Rohr, Tycoon, Sudoku, Memory, 4 Gewinnt, Air Hockey, Tetris, Breakout, Tic Tac Toe |
| **Programme** | Paint, Rechner, Stoppuhr, Timer, Dateien, Würfel, Lampe, Info, Netzwerk-Scanner, SD |
| **Home Assistant** | Temperaturen, Wetter, Schalter (über WLAN) |
| **LED-Streifen** | 6× SK6812 RGBW an GPIO25 – Status / Ambient / Animation |
| **Feedback** | Vibrationsmotor + Buzzer |
| **Akku** | ADC an GPIO35, %-Anzeige in der Statusleiste |
| **OTA** | ArduinoOTA (IDE-Netzwerk-Port) + Web-OTA unter `/update` |
| **SD** | Config, Highscores, Paint-BMPs, Temp-Offsets, optional Boot-Logo |

---

## Hardware

| Komponente | Typ / Wert |
|------------|------------|
| MCU | ESP32 (z. B. WROOM-32) |
| Display | 2,8″ ILI9341, 240×320, SPI, Querformat 320×240 |
| Touch | XPT2046 (resistiv), gemeinsamer SPI |
| SD | Micro-SD-Slot am Display-Modul |
| LED | SK6812 / WS2814 RGBW, 6 LEDs, GPIO25 |
| Akku-Messung | GPIO35 (ADC1), ideal über Spannungsteiler 2:1 |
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
| Akku ADC | 35 | nur Eingang; **Spannungsteiler empfohlen** |

> **Akku ohne Spannungsregler/Teiler:**  
> Ein Li-Ion (bis ~4,2 V) **direkt** an GPIO35 kann den ESP32 beschädigen (ADC max. ca. 3,3 V).  
> Bitte einen **Widerstandsteiler 2:1** (z. B. 100 kΩ / 100 kΩ) verwenden und `AKKU_MV_LEER` / `AKKU_MV_VOLL` in `esp32-tft-pins.ino` anpassen.  
> Kurzzeitig messen geht oft „zufällig“, dauerhaft ohne Teiler ist riskant.

### LED-Strip-Reihenfolge

- **LED 0** = erste LED am **Signal-/Spannungseingang** des Strips (Data-In).
- Status-Mapping:  
  `0=WLAN`, `1=BT`, `2=SD`, `3=Akku`, `4=OTA`, `5=Allgemein`
- Die Statusleisten-Icons folgen derselben Reihenfolge (ohne LED 5).

---

## Software / Bibliotheken

- **TFT_eSPI** (User_Setup für ILI9341 anpassen)
- **XPT2046_Touchscreen** (Paul Stoffregen)
- **Adafruit NeoPixel** (LED-Streifen)
- ESP32-Core: WiFi, FS, SD, WebServer, Update, ESPmDNS, ArduinoOTA
- Optional: **PNGdec** nur wenn `USE_BOOT_PNG 1`

### Feature-Schalter

| Define | Datei | Standard | Bedeutung |
|--------|-------|----------|-----------|
| `USE_BOOT_PNG` | `esp32-tft-boot.ino` | 0 | 1 = Logo von SD (mehr Flash) |
| `USE_ARDUINO_OTA` | `esp32-tft-netzwerk.ino` | **1** (ab V2.2) | IDE-Netzwerk-Port |

---

## Dateien auf der SD-Karte

| Pfad | Inhalt |
|------|--------|
| `/config.txt` | Rotation, Standby, Boot, LED-*, Feedback-* |
| `/temp_offset.txt` | 6 Zeilen Kalibrier-Offsets (°C) |
| `/turios_logo_2c.png` | optionales Boot-Logo |
| `/paint/` | gespeicherte Paint-BMPs |
| `/highscores/` | Highscores der Spiele |
| `/tetris_hs.txt` | Tetris (Legacy-Pfad möglich) |

---

## Menübaum (kurz)

```
Boot → Hauptmenü
  ├─ Temperaturen (HA-Sensoren + Offsets)
  ├─ Wetter (aktuell + 3 Tage)
  ├─ Spiele (2 Seiten)
  ├─ Schalter (HA)
  ├─ Einstellungen
  │    Display | Touch | Temp | Standby | Boot | LED | Feedback | Info …
  └─ Programme (2 Seiten: Tools, SD, Netzwerk, …)

Standby (Timeout einstellbar): Uhr ↔ Wetter ↔ Vorschau ↔ Temp
```

**Navigation:** Home-Icon rechts in der Statusleiste.

---

## Einstellungen (wichtig)

- **LED → Steuerung:** Aktiv, Ambient, Status-LEDs, **Leiste** (Statusleiste in Ambient-Farbe), Helligkeit, Test
- **LED → Ambient:** 16 Farben, Animation **Fest / Atem / Lauf** (Auswahl schaltet Ambient an)
- **Touch:** 4-Punkt-Kalibrierung; Abbrechen in der Mitte
- **Temp.:** Offsets ±15,0 °C, Speicherung auf SD
- **Display:** Rotation 0° / 180°
- **Boot:** Bootscreen an/aus

---

## OTA / Netzwerk

Nach WLAN-Verbindung:

- **ArduinoOTA:** in der IDE als Netzwerk-Port `esp32-tft` (Passwort standardmäßig `1234`)
- **Web-OTA:** `http://esp32-tft.local/update` oder `http://<ip>/update`
- **mDNS:** Hostname `esp32-tft.local`

Wenn der ESP im Netzwerk nicht erscheint: WLAN-Zugangsdaten in `secrets.h` prüfen, IDE/PC im gleichen Subnetz, Firewall; `USE_ARDUINO_OTA` muss 1 sein.

---

## Geheimnisse

`secrets.h` (nicht committen) aus `secrets_example.h` kopieren:

- `WLAN_SSID`, `WLAN_PASSWORT`
- Home-Assistant URL / Token (falls genutzt)

---

## Version

Aktuell: **V2.2** – siehe `CHANGELOG.md` für die Historie.
