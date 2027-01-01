# Turino: Texturen und fehlende Dateien

## Spieltexturen

Es fehlen **keine benötigten Spieltexturen**. Der Generator hat 107 Dateien mit allen elf Pflanzenstufen, Bodenarten, Spielfigur, Tieren, Gebäuden, Dekorationen, NPCs, Waldpilzen und Obstbäumen erstellt. Die Firmware zeichnet außerdem eine Ersatzgrafik, falls eine optionale `.raw`-Datei fehlt.

Die Dateien liegen direkt in diesem Ordner:

```text
/turino/textures/*.raw
```

Format jeder Spieltextur: 32×32 Pixel, 4 Byte Header mit Breite und Höhe als Little-Endian-`uint16`, gefolgt von 2048 Byte Pixeldaten als Little-Endian-RGB565. Gesamtgröße: 2052 Byte. Magenta `0xF81F` wird transparent angezeigt.

## Optionale Vorschaugrafik

`turino_sprites.png` wurde nicht erzeugt, weil Pillow in der Python-Umgebung fehlt. Das ist nur ein Kontaktbogen für die Desktop-Vorschau und wird vom TFT-Spiel nicht geladen.

- Wenn du den Kontaktbogen möchtest: Pillow installieren und `python tools/make_turino_sprites.py` im Projektordner `esp32_tft_main_V3.0` ausführen.
- Zielpfad: `/turino/textures/turino_sprites.png`
- Format: PNG; nur Vorschau, für die Firmware nicht erforderlich.

Das vorhandene `turino_logo.png` ist optional und wird derzeit nicht vom Spiel geladen.
