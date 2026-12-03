// ============================================================================
//  PROGRAMME-UEBERSICHT (view_index == 6)
//  Eigene Datei: esp32-tft-programme.ino
//  Zwei Seiten (1/2 und 2/2). Antippen der Seitenzahl in der Kopfleiste wechselt.
//  Seite 1: Paint, Rechner, Stoppuhr, Timer, Dateien, Wuerfel, Lampe, Info
//  Seite 2: Netzwerk (WLAN/BT Scan), weitere Platzhalter
// ============================================================================

#define FARBE_PROG_PAINT      tft.color565(48, 58, 72)
#define FARBE_PROG_RECHNER      tft.color565(48, 58, 72)
#define FARBE_PROG_STOPPUHR      tft.color565(48, 58, 72)
#define FARBE_PROG_TIMER      tft.color565(48, 58, 72)
#define FARBE_PROG_DATEIEN      tft.color565(48, 58, 72)
#define FARBE_PROG_WUERFEL      tft.color565(48, 58, 72)
#define FARBE_PROG_LAMPE      tft.color565(48, 58, 72)
#define FARBE_PROG_INFO      tft.color565(48, 58, 72)
#define FARBE_PROG_NETZWERK      tft.color565(48, 58, 72)
#define FARBE_PROG_SD      tft.color565(48, 58, 72)
#define FARBE_PROG_WLED      tft.color565(48, 58, 72)
#define FARBE_PROG_PLATZ     tft.color565(40, 48, 58)

struct ProgKachel {
  int x, y, breite, hoehe;
  uint16_t farbe;
  const char* name;
  int prog_id;
};

ProgKachel programme_kacheln[8];
int prog_seite = 0;   // 0 = Seite 1/2, 1 = Seite 2/2

// Bereich der Seitenzahl in der Header-Leiste (mittig)
int prog_seite_x = 0, prog_seite_y = 0, prog_seite_w = 48, prog_seite_h = 18;

void programme_layout_aufbauen() {
  int tile_w = 68;
  int tile_h = 78;
  int gap_x = 8;
  int gap_y = 8;
  int start_x = (SCREEN_W - (tile_w * 4 + gap_x * 3)) / 2;
  // Platz fuer Seitenanzeige unter dem Header (nicht in der Statusleiste)
  int start_y = HEADER_HOEHE + 22;

  if (prog_seite == 0) {
    programme_kacheln[0] = { start_x, start_y, tile_w, tile_h,
      FARBE_PROG_PAINT, "Paint", PROG_PAINT };
    programme_kacheln[1] = { start_x + (tile_w + gap_x), start_y, tile_w, tile_h,
      FARBE_PROG_RECHNER, "Rechner", PROG_RECHNER };
    programme_kacheln[2] = { start_x + (tile_w + gap_x) * 2, start_y, tile_w, tile_h,
      FARBE_PROG_STOPPUHR, "Stoppuhr", PROG_STOPPUHR };
    programme_kacheln[3] = { start_x + (tile_w + gap_x) * 3, start_y, tile_w, tile_h,
      FARBE_PROG_TIMER, "Timer", PROG_TIMER };

    int y2 = start_y + tile_h + gap_y;
    programme_kacheln[4] = { start_x, y2, tile_w, tile_h,
      FARBE_PROG_DATEIEN, "Dateien", PROG_DATEIEN };
    programme_kacheln[5] = { start_x + (tile_w + gap_x), y2, tile_w, tile_h,
      FARBE_PROG_WUERFEL, "Wuerfel", PROG_WUERFEL };
    programme_kacheln[6] = { start_x + (tile_w + gap_x) * 2, y2, tile_w, tile_h,
      FARBE_PROG_LAMPE, "Lampe", PROG_LAMPE };
    programme_kacheln[7] = { start_x + (tile_w + gap_x) * 3, y2, tile_w, tile_h,
      FARBE_PROG_INFO, "Info", PROG_INFO };
  } else {
    // Seite 2/2 (SD-Karte liegt unter Einstellungen)
    programme_kacheln[0] = { start_x, start_y, tile_w, tile_h,
      FARBE_PROG_NETZWERK, "Netzwerk", PROG_NETZWERK };
    programme_kacheln[1] = { start_x + (tile_w + gap_x), start_y, tile_w, tile_h,
      FARBE_PROG_WLED, "WLED", PROG_WLED };
    programme_kacheln[2] = { start_x + (tile_w + gap_x) * 2, start_y, tile_w, tile_h,
      FARBE_PROG_PLATZ, "---", PROG_KEINS };
    programme_kacheln[3] = { start_x + (tile_w + gap_x) * 3, start_y, tile_w, tile_h,
      FARBE_PROG_PLATZ, "---", PROG_KEINS };

    int y2 = start_y + tile_h + gap_y;
    programme_kacheln[4] = { start_x, y2, tile_w, tile_h,
      FARBE_PROG_PLATZ, "---", PROG_KEINS };
    programme_kacheln[5] = { start_x + (tile_w + gap_x), y2, tile_w, tile_h,
      FARBE_PROG_PLATZ, "---", PROG_KEINS };
    programme_kacheln[6] = { start_x + (tile_w + gap_x) * 2, y2, tile_w, tile_h,
      FARBE_PROG_PLATZ, "---", PROG_KEINS };
    programme_kacheln[7] = { start_x + (tile_w + gap_x) * 3, y2, tile_w, tile_h,
      FARBE_PROG_PLATZ, "---", PROG_KEINS };
  }

  // Seitenanzeige unter dem Header, zentriert – beruehrt keine Status-Icons
  prog_seite_w = 72;
  prog_seite_h = 18;
  prog_seite_x = (SCREEN_W - prog_seite_w) / 2;
  prog_seite_y = HEADER_HOEHE + 2;
}

void programme_seite_anzeigen() {
  // "1/2" bzw. "2/2" unter der Statusleiste – antippen wechselt die Seite
  tft.fillRoundRect(prog_seite_x, prog_seite_y, prog_seite_w, prog_seite_h, 4,
                    tft.color565(55, 60, 70));
  tft.drawRoundRect(prog_seite_x, prog_seite_y, prog_seite_w, prog_seite_h, 4, FARBE_RAHMEN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(55, 60, 70));
  char buf[10];
  snprintf(buf, sizeof(buf), "< %d/2 >", prog_seite + 1);
  tft.drawString(buf, prog_seite_x + prog_seite_w / 2, prog_seite_y + prog_seite_h / 2, 1);
}

// Programm-Symbole (App-Icon-Stil)
static void prog_symbol_zeichnen(int prog_id, int cx, int cy, uint16_t col) {
  switch (prog_id) {
    case PROG_PAINT: {
      // Pinsel
      tft.fillRoundRect(cx - 2, cy - 10, 4, 14, 1, col);
      tft.fillTriangle(cx - 6, cy + 6, cx + 6, cy + 6, cx, cy + 12, col);
      tft.fillCircle(cx + 6, cy - 8, 4, col);
      break;
    }
    case PROG_RECHNER: {
      // Taschenrechner
      tft.fillRoundRect(cx - 10, cy - 12, 20, 24, 3, col);
      tft.fillRect(cx - 7, cy - 9, 14, 5, tft.color565(30, 30, 40));
      for (int r = 0; r < 2; r++)
        for (int c = 0; c < 3; c++)
          tft.fillRect(cx - 7 + c * 5, cy - 1 + r * 5, 4, 4, tft.color565(30, 30, 40));
      break;
    }
    case PROG_STOPPUHR: {
      tft.drawCircle(cx, cy + 1, 10, col);
      tft.fillCircle(cx, cy + 1, 10, col);
      tft.fillCircle(cx, cy + 1, 7, tft.color565(30, 30, 40));
      tft.drawLine(cx, cy + 1, cx, cy - 4, col);
      tft.drawLine(cx, cy + 1, cx + 5, cy + 4, col);
      tft.fillRect(cx - 3, cy - 13, 6, 3, col);
      break;
    }
    case PROG_TIMER: {
      // Sanduhr
      tft.fillTriangle(cx - 8, cy - 10, cx + 8, cy - 10, cx, cy, col);
      tft.fillTriangle(cx - 8, cy + 10, cx + 8, cy + 10, cx, cy, col);
      break;
    }
    case PROG_DATEIEN: {
      // Ordner
      tft.fillRoundRect(cx - 12, cy - 4, 24, 14, 2, col);
      tft.fillRoundRect(cx - 12, cy - 9, 10, 6, 2, col);
      break;
    }
    case PROG_WUERFEL: {
      tft.fillRoundRect(cx - 11, cy - 11, 22, 22, 4, col);
      tft.fillCircle(cx - 5, cy - 5, 2, tft.color565(30, 30, 40));
      tft.fillCircle(cx + 5, cy - 5, 2, tft.color565(30, 30, 40));
      tft.fillCircle(cx, cy, 2, tft.color565(30, 30, 40));
      tft.fillCircle(cx - 5, cy + 5, 2, tft.color565(30, 30, 40));
      tft.fillCircle(cx + 5, cy + 5, 2, tft.color565(30, 30, 40));
      break;
    }
    case PROG_LAMPE: {
      // Glühbirne
      tft.fillCircle(cx, cy - 2, 9, col);
      tft.fillRect(cx - 4, cy + 6, 8, 4, col);
      tft.drawFastHLine(cx - 3, cy + 11, 6, col);
      break;
    }
    case PROG_INFO: {
      tft.fillCircle(cx, cy, 11, col);
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(tft.color565(30, 30, 40), col);
      tft.drawString("i", cx, cy, 2);
      break;
    }
    case PROG_NETZWERK: {
      // WLAN: Punkt + zwei Bögen oben
      tft.fillCircle(cx, cy + 7, 2, col);
      tft.drawCircle(cx, cy + 7, 7, col);
      tft.drawCircle(cx, cy + 7, 11, col);
      // untere Hälfte der Kreise abdecken → Bogen-Optik
      tft.fillRect(cx - 12, cy + 8, 24, 12, tft.color565(40, 110, 160));
      break;
    }
    case PROG_WLED: {
      // LED-Streifen Symbol
      for (int i = 0; i < 5; i++) {
        tft.fillRoundRect(cx - 12 + i * 5, cy - 6, 4, 12, 1, col);
      }
      tft.fillCircle(cx, cy + 10, 3, col);
      break;
    }
    case PROG_SD: {
      tft.fillRoundRect(cx - 8, cy - 11, 16, 22, 2, col);
      tft.fillRect(cx - 5, cy - 14, 10, 4, col);
      tft.drawFastHLine(cx - 5, cy - 6, 10, tft.color565(30, 30, 40));
      tft.drawFastHLine(cx - 5, cy - 2, 10, tft.color565(30, 30, 40));
      break;
    }
    default:
      break;
  }
}

void programme_zeichnen() {
  programme_layout_aufbauen();
  for (int i = 0; i < 8; i++) {
    ProgKachel &k = programme_kacheln[i];
    bool aktiv = (blink_kachel_index == i);
    bool leer = (k.prog_id == PROG_KEINS);
    menu_kachel_zeichnen(k.x, k.y, k.breite, k.hoehe, k.farbe, aktiv);

    int cx = k.x + k.breite / 2;
    int cy = k.y + k.hoehe / 2 - 10;
    if (!leer) {
      const char* iname = nullptr;
      switch (k.prog_id) {
        case PROG_PAINT: iname = "paint"; break;
        case PROG_RECHNER: iname = "rechner"; break;
        case PROG_STOPPUHR: iname = "stoppuhr"; break;
        case PROG_TIMER: iname = "timer"; break;
        case PROG_DATEIEN: iname = "dateien"; break;
        case PROG_WUERFEL: iname = "wuerfel"; break;
        case PROG_LAMPE: iname = "lampe"; break;
        case PROG_INFO: iname = "info"; break;
        case PROG_NETZWERK: iname = "netzwerk"; break;
        case PROG_WLED: iname = "wled"; break;
        case PROG_SD: iname = "sd"; break;
        default: break;
      }
      if (!iname || !icon_bmp_zeichnen(iname, cx, cy)) {
        prog_symbol_zeichnen(k.prog_id, cx, cy, FARBE_TEXT);
      }
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(FARBE_TEXT, k.farbe);
      tft.drawString(k.name, cx, k.y + k.hoehe - 12, 1);
    } else {
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(tft.color565(100, 105, 115), k.farbe);
      tft.drawString("---", cx, k.y + k.hoehe / 2, 1);
    }
  }
  programme_seite_anzeigen();
}

void programme_touch_behandeln() {
  // Seitenzahl antippen -> Seite wechseln
  if (touch_x >= prog_seite_x && touch_x <= prog_seite_x + prog_seite_w &&
      touch_y >= prog_seite_y && touch_y <= prog_seite_y + prog_seite_h) {
    prog_seite = 1 - prog_seite;
    blink_kachel_index = -1;
    bildschirm_komplett_neu_zeichnen();
    return;
  }

  for (int i = 0; i < 8; i++) {
    ProgKachel &k = programme_kacheln[i];
    if (touch_x >= k.x && touch_x <= k.x + k.breite &&
        touch_y >= k.y && touch_y <= k.y + k.hoehe) {
      blink_kachel_index = i;
      blink_start_zeit = millis();
      kachel_rahmen_zeichnen(k.x, k.y, k.breite, k.hoehe, FARBE_RAHMEN_AKTIV);
      if (k.prog_id != PROG_KEINS) {
        prog_aktiv = k.prog_id;
      }
      return;
    }
  }
}

void programm_aktiv_verlassen() {
  if (prog_aktiv == PROG_PAINT) {
    paint_verlassen();
  } else if (prog_aktiv == PROG_RECHNER) {
    rechner_verlassen();
  } else if (prog_aktiv == PROG_STOPPUHR) {
    stoppuhr_verlassen();
  } else if (prog_aktiv == PROG_TIMER) {
    timer_verlassen();
  } else if (prog_aktiv == PROG_DATEIEN) {
    dateien_verlassen();
  } else if (prog_aktiv == PROG_WUERFEL) {
    wuerfel_verlassen();
  } else if (prog_aktiv == PROG_LAMPE) {
    lampe_verlassen();
  } else if (prog_aktiv == PROG_INFO) {
    info_verlassen();
  } else if (prog_aktiv == PROG_NETZWERK) {
    netzwerk_verlassen();
  }
  prog_aktiv = PROG_KEINS;
}
