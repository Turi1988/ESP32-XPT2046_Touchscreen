ESP32 TFT – Inhalt fuer die Micro-SD-Karte
==========================================

Inhalt dieses Ordners auf eine FAT32-Micro-SD kopieren:

  /icons/      Menue-Icons (40x40, 24-Bit BMP, Magenta = transparent)
  /boot/       optionale Bootlogos
  /ui/         reserviert
  /paint/
  /highscores/

Hauptmenue-Icons: temp wetter spiele schalter einst prog
Weitere Icons fuer Spiele, Programme, Einstellungen liegen bereit.

Fehlt eine Datei: Firmware nutzt einfaches Ersatz-Symbol.

Turino:
  /turino/textures/       107 optionale 32x32-RGB565-Sprites (.raw) und turino_logo.png
  /turino/save1.txt       Slot 1; save2.txt und save3.txt werden bei Bedarf angelegt
  /turino/slotN_mapM.bin  Kartenspeicher je Spielstand und Gebiet

Texturen aus diesem Verzeichnis zusammen mit dem restlichen SD-Inhalt kopieren.
Details zu Format und optional fehlender Vorschaugrafik: /turino/TEXTUREN_FEHLEN.md
