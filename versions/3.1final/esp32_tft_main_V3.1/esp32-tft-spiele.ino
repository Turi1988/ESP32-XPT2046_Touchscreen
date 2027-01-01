// ============================================================================
//  SPIELE-UEBERSICHTSSEITE (view_index == 3)
//  Eigene Datei: esp32-tft-spiele.ino
//  Zwei Seiten (1/2 und 2/2). Antippen der Seitenzahl in der Kopfleiste wechselt.
//  Seite 1: Snake, Pipe Mania, Tycoon, Sudoku, Memory, 4 Gewinnt, Air Hockey, Tetris
//  Seite 2: Breakout, Tic Tac Toe, Turino + Platzhalter
// ============================================================================

#define FARBE_KACHEL_SPIEL tft.color565(48, 58, 72)
#define FARBE_SPIEL_SNAKE        FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_PIPE_MANIA   FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_TYCOON       FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_SUDOKU       FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_MEMORY       FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_VIER_GEWINNT FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_AIR_HOCKEY   FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_TETRIS       FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_BREAKOUT     FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_TICTACTOE    FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_TURINO       FARBE_KACHEL_SPIEL
#define FARBE_SPIEL_PLATZ        tft.color565(40, 48, 58)

struct SpielKachel {
  int x, y, breite, hoehe;
  uint16_t farbe;
  const char* name;
  int spiel_id;
};

SpielKachel spiele_kacheln[8];
int spiel_seite = 0;   // 0 = Seite 1/2, 1 = Seite 2/2

// Bereich der Seitenzahl in der Header-Leiste (mittig)
int spiel_seite_x = 0, spiel_seite_y = 0, spiel_seite_w = 56, spiel_seite_h = 18;

void spieleseite_layout_aufbauen() {
  int tile_w = 68;
  int tile_h = 78;
  int gap_x = 8;
  int gap_y = 8;
  int start_x = (SCREEN_W - (tile_w * 4 + gap_x * 3)) / 2;
  // Platz fuer Seitenanzeige unter dem Header (nicht in der Statusleiste)
  int start_y = HEADER_HOEHE + 22;

  if (spiel_seite == 0) {
    // Seite 1/2 – bestehende Spiele
    spiele_kacheln[0] = { start_x, start_y, tile_w, tile_h,
      FARBE_SPIEL_SNAKE, "Snake", SPIEL_SNAKE };
    spiele_kacheln[1] = { start_x + (tile_w + gap_x), start_y, tile_w, tile_h,
      FARBE_SPIEL_PIPE_MANIA, "Pipe Mania", SPIEL_PIPE_MANIA };
    spiele_kacheln[2] = { start_x + (tile_w + gap_x) * 2, start_y, tile_w, tile_h,
      FARBE_SPIEL_TYCOON, "Tycoon", SPIEL_TYCOON };
    spiele_kacheln[3] = { start_x + (tile_w + gap_x) * 3, start_y, tile_w, tile_h,
      FARBE_SPIEL_SUDOKU, "Sudoku", SPIEL_SUDOKU };

    int y2 = start_y + tile_h + gap_y;
    spiele_kacheln[4] = { start_x, y2, tile_w, tile_h,
      FARBE_SPIEL_MEMORY, "Memory", SPIEL_MEMORY };
    spiele_kacheln[5] = { start_x + (tile_w + gap_x), y2, tile_w, tile_h,
      FARBE_SPIEL_VIER_GEWINNT, "4 Gewinnt", SPIEL_VIER_GEWINNT };
    spiele_kacheln[6] = { start_x + (tile_w + gap_x) * 2, y2, tile_w, tile_h,
      FARBE_SPIEL_AIR_HOCKEY, "Air Hockey", SPIEL_AIR_HOCKEY };
    spiele_kacheln[7] = { start_x + (tile_w + gap_x) * 3, y2, tile_w, tile_h,
      FARBE_SPIEL_TETRIS, "Tetris", SPIEL_TETRIS };
  } else {
    // Seite 2/2 – Breakout, TicTacToe, Turino
    spiele_kacheln[0] = { start_x, start_y, tile_w, tile_h,
      FARBE_SPIEL_BREAKOUT, "Breakout", SPIEL_BREAKOUT };
    spiele_kacheln[1] = { start_x + (tile_w + gap_x), start_y, tile_w, tile_h,
      FARBE_SPIEL_TICTACTOE, "TicTacToe", SPIEL_TICTACTOE };
    spiele_kacheln[2] = { start_x + (tile_w + gap_x) * 2, start_y, tile_w, tile_h,
      FARBE_SPIEL_TURINO, "Turino", SPIEL_TURINO };
    spiele_kacheln[3] = { start_x + (tile_w + gap_x) * 3, start_y, tile_w, tile_h,
      FARBE_SPIEL_PLATZ, "---", SPIEL_KEINS };

    int y2 = start_y + tile_h + gap_y;
    spiele_kacheln[4] = { start_x, y2, tile_w, tile_h,
      FARBE_SPIEL_PLATZ, "---", SPIEL_KEINS };
    spiele_kacheln[5] = { start_x + (tile_w + gap_x), y2, tile_w, tile_h,
      FARBE_SPIEL_PLATZ, "---", SPIEL_KEINS };
    spiele_kacheln[6] = { start_x + (tile_w + gap_x) * 2, y2, tile_w, tile_h,
      FARBE_SPIEL_PLATZ, "---", SPIEL_KEINS };
    spiele_kacheln[7] = { start_x + (tile_w + gap_x) * 3, y2, tile_w, tile_h,
      FARBE_SPIEL_PLATZ, "---", SPIEL_KEINS };
  }

  // Seitenanzeige unter dem Header, zentriert – beruehrt keine Status-Icons
  spiel_seite_w = 72;
  spiel_seite_h = 18;
  spiel_seite_x = (SCREEN_W - spiel_seite_w) / 2;
  spiel_seite_y = HEADER_HOEHE + 2;
}

void spiele_seite_anzeigen() {
  // "1/2" bzw. "2/2" unter der Statusleiste – antippen wechselt die Seite
  tft.fillRoundRect(spiel_seite_x, spiel_seite_y, spiel_seite_w, spiel_seite_h, 4,
                    tft.color565(55, 60, 70));
  tft.drawRoundRect(spiel_seite_x, spiel_seite_y, spiel_seite_w, spiel_seite_h, 4, FARBE_RAHMEN);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(55, 60, 70));
  char buf[10];
  snprintf(buf, sizeof(buf), "< %d/2 >", spiel_seite + 1);
  tft.drawString(buf, spiel_seite_x + spiel_seite_w / 2, spiel_seite_y + spiel_seite_h / 2, 1);
}

// Spiel-Symbole (App-Icon-Stil, kompakt für 68×78-Kacheln)
static void spiel_symbol_zeichnen(int spiel_id, int cx, int cy, uint16_t col) {
  switch (spiel_id) {
    case SPIEL_SNAKE: {
      // Schlange als S-Kurve aus Kreisen
      tft.fillCircle(cx - 8, cy - 6, 4, col);
      tft.fillCircle(cx - 2, cy - 2, 4, col);
      tft.fillCircle(cx + 4, cy + 2, 4, col);
      tft.fillCircle(cx + 8, cy + 7, 4, col);
      break;
    }
    case SPIEL_PIPE_MANIA: {
      // Rohrstücke
      tft.fillRoundRect(cx - 12, cy - 3, 10, 6, 2, col);
      tft.fillRoundRect(cx - 3, cy - 3, 6, 12, 2, col);
      tft.fillRoundRect(cx + 2, cy + 3, 10, 6, 2, col);
      break;
    }
    case SPIEL_TYCOON: {
      // Münze / $
      tft.fillCircle(cx, cy, 10, col);
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(tft.color565(30, 30, 40), col);
      tft.drawString("$", cx, cy, 2);
      break;
    }
    case SPIEL_SUDOKU: {
      // 3×3 Gitter
      tft.drawRect(cx - 10, cy - 10, 20, 20, col);
      tft.drawFastVLine(cx - 3, cy - 10, 20, col);
      tft.drawFastVLine(cx + 4, cy - 10, 20, col);
      tft.drawFastHLine(cx - 10, cy - 3, 20, col);
      tft.drawFastHLine(cx - 10, cy + 4, 20, col);
      tft.fillRect(cx - 9, cy - 9, 5, 5, col);
      break;
    }
    case SPIEL_MEMORY: {
      // zwei Karten
      tft.fillRoundRect(cx - 12, cy - 8, 12, 16, 2, col);
      tft.fillRoundRect(cx + 1, cy - 10, 12, 16, 2, col);
      tft.drawRoundRect(cx + 1, cy - 10, 12, 16, 2, tft.color565(30, 30, 40));
      break;
    }
    case SPIEL_VIER_GEWINNT: {
      // 2×2 Chips
      tft.fillCircle(cx - 6, cy - 5, 5, col);
      tft.fillCircle(cx + 6, cy - 5, 5, col);
      tft.fillCircle(cx - 6, cy + 6, 5, col);
      tft.fillCircle(cx + 6, cy + 6, 5, tft.color565(30, 30, 40));
      tft.drawCircle(cx + 6, cy + 6, 5, col);
      break;
    }
    case SPIEL_AIR_HOCKEY: {
      // Puck + Schläger
      tft.fillCircle(cx, cy + 2, 6, col);
      tft.fillRoundRect(cx - 12, cy + 8, 24, 4, 2, col);
      break;
    }
    case SPIEL_TETRIS: {
      // T-Tetromino
      tft.fillRect(cx - 9, cy - 3, 18, 6, col);
      tft.fillRect(cx - 3, cy + 3, 6, 6, col);
      break;
    }
    case SPIEL_BREAKOUT: {
      // Balken + Ball + Stein
      tft.fillRoundRect(cx - 12, cy + 8, 24, 4, 2, col);
      tft.fillCircle(cx + 4, cy + 2, 3, col);
      tft.fillRect(cx - 10, cy - 10, 8, 4, col);
      tft.fillRect(cx, cy - 10, 8, 4, col);
      break;
    }
    case SPIEL_TICTACTOE: {
      // X und O
      tft.drawLine(cx - 10, cy - 8, cx - 2, cy, col);
      tft.drawLine(cx - 2, cy - 8, cx - 10, cy, col);
      tft.drawCircle(cx + 6, cy + 4, 6, col);
      break;
    }
    case SPIEL_TURINO: {
      // Feld + Haus + Sonne
      tft.fillRect(cx - 11, cy + 2, 22, 8, tft.color565(70, 140, 60));
      tft.fillRect(cx - 8, cy - 2, 10, 8, tft.color565(180, 90, 60));
      tft.fillTriangle(cx - 10, cy - 2, cx - 3, cy - 10, cx + 4, cy - 2, tft.color565(160, 50, 45));
      tft.fillCircle(cx + 8, cy - 8, 3, tft.color565(240, 200, 70));
      break;
    }
    default:
      break;
  }
}

void spieleseite_zeichnen() {
  spieleseite_layout_aufbauen();
  for (int i = 0; i < 8; i++) {
    SpielKachel &k = spiele_kacheln[i];
    bool aktiv = (blink_kachel_index == i);
    bool leer = (k.spiel_id == SPIEL_KEINS);
    menu_kachel_zeichnen(k.x, k.y, k.breite, k.hoehe, k.farbe, aktiv);

    int cx = k.x + k.breite / 2;
    int cy = k.y + k.hoehe / 2 - 10;
    if (!leer) {
      const char* iname = nullptr;
      switch (k.spiel_id) {
        case SPIEL_SNAKE: iname = "snake"; break;
        case SPIEL_PIPE_MANIA: iname = "rohr"; break;
        case SPIEL_TYCOON: iname = "tycoon"; break;
        case SPIEL_SUDOKU: iname = "sudoku"; break;
        case SPIEL_MEMORY: iname = "memory"; break;
        case SPIEL_VIER_GEWINNT: iname = "viergewinnt"; break;
        case SPIEL_AIR_HOCKEY: iname = "airhockey"; break;
        case SPIEL_TETRIS: iname = "tetris"; break;
        case SPIEL_BREAKOUT: iname = "breakout"; break;
        case SPIEL_TICTACTOE: iname = "tictactoe"; break;
        case SPIEL_TURINO: iname = "turino"; break;
        default: break;
      }
      if (!iname || !icon_bmp_zeichnen(iname, cx, cy)) {
        spiel_symbol_zeichnen(k.spiel_id, cx, cy, FARBE_TEXT);
      }
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(FARBE_TEXT);
      tft.drawString(k.name, cx, k.y + k.hoehe - 18, 1);
    } else {
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(tft.color565(100, 105, 115));
      tft.drawString("---", cx, k.y + k.hoehe / 2, 1);
    }
  }
  spiele_seite_anzeigen();
}

void spieleseite_touch_behandeln() {
  // Seitenzahl antippen -> Seite wechseln (1 <-> 2)
  if (touch_x >= spiel_seite_x && touch_x <= spiel_seite_x + spiel_seite_w &&
      touch_y >= spiel_seite_y && touch_y <= spiel_seite_y + spiel_seite_h) {
    spiel_seite = 1 - spiel_seite;
    blink_kachel_index = -1;
    bildschirm_komplett_neu_zeichnen();
    return;
  }

  for (int i = 0; i < 8; i++) {
    SpielKachel &k = spiele_kacheln[i];
    if (touch_x >= k.x && touch_x <= k.x + k.breite &&
        touch_y >= k.y && touch_y <= k.y + k.hoehe) {
      blink_kachel_index = i;
      blink_start_zeit = millis();
      kachel_rahmen_zeichnen(k.x, k.y, k.breite, k.hoehe, FARBE_RAHMEN_AKTIV);
      if (k.spiel_id != SPIEL_KEINS) {
        spiel_aktiv = k.spiel_id;
      }
      return;
    }
  }
}
