# TuriOS 3.1 – Grafikdateien

Alle unten aufgeführten Dateien liegen unter `sd/texturen/`. BMPs sind unkomprimiert und 24 Bit tief. Magenta (#FF00FF) ist transparent. Die Firmware lädt die Dateien bei Bedarf und nutzt bei fehlenden Dateien die gezeichneten Ersatzsymbole.

## Symbole und Spielgrafiken

| Ordner | Größe (Pixel) | Dateien |
|---|---|---|
| `icons/wetter/` | 84 × 64 | `bewoelkt.bmp`, `gewitter.bmp`, `gewitterregen.bmp`, `hagel.bmp`, `klare_nacht.bmp`, `nebel.bmp`, `regen.bmp`, `schnee.bmp`, `schneeregen.bmp`, `sonnig.bmp`, `starkregen.bmp`, `teilbewoelkt.bmp`, `wind.bmp` |
| `programme/paint/` | 16 × 16 | `loeschen.bmp`, `speichern.bmp` |
| `programme/thermostat/` | 16 × 16 | `thermostat_status_ausgewaehlt.bmp`, `thermostat_status_normal.bmp` |
| `programme/thermostat/` | 26 × 20 | `fenster_geschlossen.bmp`, `fenster_offen.bmp`, `fenster_unbekannt.bmp` |
| `spiele/airhockey/` | 15 × 15 | `puck.bmp` |
| `spiele/airhockey/` | 27 × 27 | `paddel_blau.bmp`, `paddel_rot.bmp` |
| `spiele/breakout/` | 7 × 7 | `ball.bmp` |
| `spiele/breakout/` | 28 × 10 | `stein_1.bmp`, `stein_2.bmp`, `stein_3.bmp`, `stein_4.bmp`, `stein_5.bmp` |
| `spiele/breakout/` | 48 × 8 | `paddel.bmp` |
| `spiele/memory/` | 48 × 44 | `gefunden.bmp`, `offen.bmp`, `verdeckt.bmp` |
| `spiele/rohr/` | 34 × 34 | `trocken_1.bmp`, `trocken_10.bmp`, `trocken_11.bmp`, `trocken_12.bmp`, `trocken_13.bmp`, `trocken_14.bmp`, `trocken_15.bmp`, `trocken_2.bmp`, `trocken_3.bmp`, `trocken_4.bmp`, `trocken_5.bmp`, `trocken_6.bmp`, `trocken_7.bmp`, `trocken_8.bmp`, `trocken_9.bmp`, `wasser_1.bmp`, `wasser_10.bmp`, `wasser_11.bmp`, `wasser_12.bmp`, `wasser_13.bmp`, `wasser_14.bmp`, `wasser_15.bmp`, `wasser_2.bmp`, `wasser_3.bmp`, `wasser_4.bmp`, `wasser_5.bmp`, `wasser_6.bmp`, `wasser_7.bmp`, `wasser_8.bmp`, `wasser_9.bmp` |
| `spiele/snake/` | 10 × 10 | `futter.bmp`, `koerper.bmp`, `kopf_links.bmp`, `kopf_oben.bmp`, `kopf_rechts.bmp`, `kopf_unten.bmp` |
| `spiele/sudoku/` | 22 × 22 | `gitter.bmp` |
| `spiele/tetris/` | 11 × 11 | `stein_1.bmp`, `stein_2.bmp`, `stein_3.bmp`, `stein_4.bmp`, `stein_5.bmp`, `stein_6.bmp`, `stein_7.bmp` |
| `spiele/tictactoe/` | 52 × 52 | `kreis.bmp`, `kreuz.bmp` |
| `spiele/viergewinnt/` | 30 × 30 | `gelb.bmp`, `leer.bmp`, `rot.bmp` |
| `spiele/wuerfel/` | 72 × 72 | `auge_1.bmp`, `auge_2.bmp`, `auge_3.bmp`, `auge_4.bmp`, `auge_5.bmp`, `auge_6.bmp` |
| `ui/symbole/` | 12 × 16 | `bluetooth_an.bmp`, `bluetooth_aus.bmp`, `sd_status_bereit.bmp`, `sd_status_fehler.bmp` |
| `ui/symbole/` | 16 × 12 | `akku_0.bmp`, `akku_1.bmp`, `akku_2.bmp`, `akku_3.bmp`, `akku_4.bmp` |
| `ui/symbole/` | 16 × 16 | `home.bmp`, `ota_status_bereit.bmp`, `ota_status_inaktiv.bmp` |
| `ui/symbole/` | 18 × 18 | `wlan_getrennt.bmp`, `wlan_mittel.bmp`, `wlan_schwach.bmp`, `wlan_stark.bmp` |

## Themes

Die Hintergrunddateien `ui/hintergrundbilder/dark.bmp`, `silber.bmp`, `blau.bmp`, `neon_gruen.bmp` und `neon_violett_cyan.bmp` haben 320 × 218 Pixel. Die Firmware unterstützt auch die bisherigen längeren Dateinamen.

Unter `ui/kachel/` liegen je Theme die Größen 68 × 78, 72 × 38 und 78 × 58. Unter `ui/startleiste/` liegen die fünf Startleisten mit 320 × 22 Pixeln. Die Menüicons `icons/themes.bmp` und `icons/boot.bmp` sind 40 × 40 Pixel groß.

## Darstellung

Die Wetterbilder sind 84 × 64 Pixel groß und werden für Detailansicht, Vorschau, Standby und Tycoon skaliert. Spielzahlen, Rahmen, Auswahlzustände und bewegliche Positionen bleiben dynamisch. Turino verwendet weiterhin seine 32 × 32 großen RGB565-Rohdateien unter `texturen/turino/textures/`.

Der BMP-Lader hält höchstens 64 KiB und 32 Einträge im RAM. Bei fehlendem Speicher wird die gezeichnete Darstellung verwendet. Nach Austausch von BMPs auf der SD ist ein Neustart nötig.

Die Dateien lassen sich mit `tools/make_wetter_icons.py` und `tools/make_ui_grafiken.py` im Sketch-Ordner erneut erzeugen.
