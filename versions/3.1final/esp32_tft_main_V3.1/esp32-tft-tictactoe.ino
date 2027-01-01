// ============================================================================
//  SPIEL: TIC TAC TOE (spiel_aktiv == SPIEL_TICTACTOE)
//  Eigene Datei: esp32-tft-tictactoe.ino
//
//  Menue: Singleplayer (vs. Computer) / Multiplayer (2 Spieler am Geraet)
//  Highscore: Siege gegen den Computer (SD: /highscores/tictactoe.txt)
// ============================================================================

#define TTT_PHASE_MENU   0
#define TTT_PHASE_SPIEL  1
#define TTT_PHASE_ENDE   2
#define TTT_PHASE_HS     3
#define TTT_PHASE_LOSS   4

#define TTT_MODUS_SP     0
#define TTT_MODUS_MP     1

#define TTT_LEER         0
#define TTT_X            1
#define TTT_O            2

#define TTT_MAX_SCORES   8
#define TTT_CELL         52
#define TTT_GAP           6

#define FARBE_TTT_BG     tft.color565(12, 18, 32)
#define FARBE_TTT_BOARD  tft.color565(30, 40, 60)
#define FARBE_TTT_LINE   tft.color565(90, 110, 140)
#define FARBE_TTT_X      tft.color565(80, 200, 255)
#define FARBE_TTT_O      tft.color565(255, 140, 80)
#define FARBE_TTT_TEXT   tft.color565(210, 220, 235)
#define FARBE_TTT_AKTIV  tft.color565(255, 255, 255)
#define FARBE_TTT_BTN_SP tft.color565(40, 120, 150)
#define FARBE_TTT_BTN_MP tft.color565(140, 80, 50)
#define FARBE_TTT_BTN_HS tft.color565(70, 80, 100)
#define FARBE_TTT_WIN    tft.color565(60, 200, 100)

static const char* TTT_HS_DATEI = "/highscores/tictactoe.txt";

int ttt_phase = TTT_PHASE_MENU;
int ttt_modus = TTT_MODUS_SP;
int ttt_feld[9];
int ttt_am_zug = TTT_X;       // X beginnt immer
int ttt_gewinner = 0;         // 0=unentschieden/offen, 1=X, 2=O
int ttt_siege_sp = 0;         // Siege gegen KI in dieser Session
bool ttt_ki_denkt = false;
unsigned long ttt_ki_zeit = 0;
unsigned long ttt_ende_zeit = 0;

struct TttHS {
  int punkte;
  char datum[18];
};
TttHS ttt_hs[TTT_MAX_SCORES];
int ttt_hs_n = 0;

// Layout Brett
static int ttt_board_x() {
  return (SCREEN_W - (3 * TTT_CELL + 2 * TTT_GAP)) / 2;
}
static int ttt_board_y() {
  return HEADER_HOEHE + 36;
}

// ----------------------------------------------------------------------------
//  Highscore (Siege gegen Computer)
// ----------------------------------------------------------------------------
void tictactoe_hs_laden() {
  ttt_hs_n = 0;
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  File f = SD.open(TTT_HS_DATEI, FILE_READ);
  if (!f) { sd_bus_freigeben(); return; }
  while (f.available() && ttt_hs_n < TTT_MAX_SCORES) {
    String z = f.readStringUntil('\n');
    z.trim();
    if (z.length() == 0) continue;
    int k = z.indexOf(',');
    if (k > 0) {
      ttt_hs[ttt_hs_n].punkte = z.substring(0, k).toInt();
      String d = z.substring(k + 1);
      d.toCharArray(ttt_hs[ttt_hs_n].datum, sizeof(ttt_hs[0].datum));
      ttt_hs_n++;
    }
  }
  f.close();
  sd_bus_freigeben();
}

void tictactoe_hs_speichern() {
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  if (!SD.exists("/highscores")) SD.mkdir("/highscores");
  SD.remove(TTT_HS_DATEI);
  File f = SD.open(TTT_HS_DATEI, FILE_WRITE);
  if (!f) { sd_bus_freigeben(); return; }
  for (int i = 0; i < ttt_hs_n; i++) {
    f.print(ttt_hs[i].punkte);
    f.print(',');
    f.println(ttt_hs[i].datum);
  }
  f.close();
  sd_bus_freigeben();
}

void tictactoe_hs_eintragen(int punkte) {
  if (punkte <= 0) return;
  int platz = ttt_hs_n;
  for (int i = 0; i < ttt_hs_n; i++) {
    if (punkte > ttt_hs[i].punkte) { platz = i; break; }
  }
  if (platz >= TTT_MAX_SCORES) return;
  if (ttt_hs_n < TTT_MAX_SCORES) ttt_hs_n++;
  for (int i = ttt_hs_n - 1; i > platz; i--) ttt_hs[i] = ttt_hs[i - 1];
  ttt_hs[platz].punkte = punkte;
  time_t jetzt = time(nullptr);
  struct tm *lt = localtime(&jetzt);
  if (lt) strftime(ttt_hs[platz].datum, sizeof(ttt_hs[0].datum), "%d.%m.%Y %H:%M", lt);
  else snprintf(ttt_hs[platz].datum, sizeof(ttt_hs[0].datum), "-");
  tictactoe_hs_speichern();
}

// ----------------------------------------------------------------------------
//  Spiellogik
// ----------------------------------------------------------------------------
static int ttt_pruefe_gewinner() {
  static const int lines[8][3] = {
    {0,1,2},{3,4,5},{6,7,8},
    {0,3,6},{1,4,7},{2,5,8},
    {0,4,8},{2,4,6}
  };
  for (int i = 0; i < 8; i++) {
    int a = lines[i][0], b = lines[i][1], c = lines[i][2];
    if (ttt_feld[a] != TTT_LEER &&
        ttt_feld[a] == ttt_feld[b] &&
        ttt_feld[b] == ttt_feld[c]) {
      return ttt_feld[a];
    }
  }
  return 0;
}

static bool ttt_brett_voll() {
  for (int i = 0; i < 9; i++) if (ttt_feld[i] == TTT_LEER) return false;
  return true;
}

// Einfache KI: gewinnen > blocken > Mitte > Ecke > sonst
static int ttt_ki_zug() {
  // Kann O gewinnen?
  for (int i = 0; i < 9; i++) {
    if (ttt_feld[i] != TTT_LEER) continue;
    ttt_feld[i] = TTT_O;
    int w = ttt_pruefe_gewinner();
    ttt_feld[i] = TTT_LEER;
    if (w == TTT_O) return i;
  }
  // X blocken
  for (int i = 0; i < 9; i++) {
    if (ttt_feld[i] != TTT_LEER) continue;
    ttt_feld[i] = TTT_X;
    int w = ttt_pruefe_gewinner();
    ttt_feld[i] = TTT_LEER;
    if (w == TTT_X) return i;
  }
  // Mitte
  if (ttt_feld[4] == TTT_LEER) return 4;
  // Ecken
  static const int ecken[] = {0, 2, 6, 8};
  for (int k = 0; k < 4; k++) {
    int i = ecken[random(0, 4)];
    if (ttt_feld[i] == TTT_LEER) return i;
  }
  for (int k = 0; k < 4; k++) {
    if (ttt_feld[ecken[k]] == TTT_LEER) return ecken[k];
  }
  // Rest
  for (int i = 0; i < 9; i++) if (ttt_feld[i] == TTT_LEER) return i;
  return -1;
}

// ----------------------------------------------------------------------------
//  Zeichnen
// ----------------------------------------------------------------------------
void tictactoe_zelle_zeichnen(int idx) {
  int c = idx % 3;
  int r = idx / 3;
  int x = ttt_board_x() + c * (TTT_CELL + TTT_GAP);
  int y = ttt_board_y() + r * (TTT_CELL + TTT_GAP);

  tft.fillRoundRect(x, y, TTT_CELL, TTT_CELL, 6, FARBE_TTT_BOARD);
  tft.drawRoundRect(x, y, TTT_CELL, TTT_CELL, 6, FARBE_TTT_LINE);

  int cx = x + TTT_CELL / 2;
  int cy = y + TTT_CELL / 2;
  if (ttt_feld[idx] == TTT_X && grafik_zeichnen("/texturen/spiele/tictactoe/kreuz.bmp", cx, cy, TTT_CELL, TTT_CELL)) return;
  if (ttt_feld[idx] == TTT_O && grafik_zeichnen("/texturen/spiele/tictactoe/kreis.bmp", cx, cy, TTT_CELL, TTT_CELL)) return;
  if (ttt_feld[idx] == TTT_X) {
    // X
    tft.drawLine(cx - 14, cy - 14, cx + 14, cy + 14, FARBE_TTT_X);
    tft.drawLine(cx - 13, cy - 14, cx + 15, cy + 14, FARBE_TTT_X);
    tft.drawLine(cx + 14, cy - 14, cx - 14, cy + 14, FARBE_TTT_X);
    tft.drawLine(cx + 15, cy - 14, cx - 13, cy + 14, FARBE_TTT_X);
  } else if (ttt_feld[idx] == TTT_O) {
    tft.drawCircle(cx, cy, 15, FARBE_TTT_O);
    tft.drawCircle(cx, cy, 14, FARBE_TTT_O);
  }
}

void tictactoe_brett_zeichnen() {
  for (int i = 0; i < 9; i++) tictactoe_zelle_zeichnen(i);
}

void tictactoe_status_zeichnen() {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, 30, FARBE_TTT_BG);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TTT_TEXT, FARBE_TTT_BG);
  if (ttt_phase == TTT_PHASE_SPIEL) {
    if (ttt_ki_denkt) {
      tft.drawString("Computer denkt ...", SCREEN_W / 2, HEADER_HOEHE + 16, 1);
    } else if (ttt_modus == TTT_MODUS_SP) {
      if (ttt_am_zug == TTT_X) {
        char line[40]; snprintf(line, sizeof(line), "Du (X) | Serie: %d", ttt_siege_sp);
        tft.drawString(line, SCREEN_W / 2, HEADER_HOEHE + 16, 1);
      }
      else
        tft.drawString("Computer (O)", SCREEN_W / 2, HEADER_HOEHE + 16, 1);
    } else {
      char buf[28];
      snprintf(buf, sizeof(buf), "Spieler %s ist dran", ttt_am_zug == TTT_X ? "X" : "O");
      tft.drawString(buf, SCREEN_W / 2, HEADER_HOEHE + 16, 1);
    }
  }
}

void tictactoe_menu_zeichnen() {
  ui_inhalt_hintergrund_zeichnen();
  header_zeichnen();

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TTT_AKTIV, FARBE_TTT_BG);
  tft.drawString("TIC TAC TOE", SCREEN_W / 2, HEADER_HOEHE + 22, 2);

  int bw = 200, bh = 40;
  int bx = (SCREEN_W - bw) / 2;
  int y1 = HEADER_HOEHE + 60;
  int y2 = y1 + bh + 14;
  int y3 = y2 + bh + 14;

  tft.fillRoundRect(bx, y1, bw, bh, 8, FARBE_TTT_BTN_SP);
  tft.drawRoundRect(bx, y1, bw, bh, 8, FARBE_RAHMEN);
  tft.setTextColor(FARBE_TTT_AKTIV, FARBE_TTT_BTN_SP);
  tft.drawString("Singleplayer", bx + bw / 2, y1 + bh / 2, 2);

  tft.fillRoundRect(bx, y2, bw, bh, 8, FARBE_TTT_BTN_MP);
  tft.drawRoundRect(bx, y2, bw, bh, 8, FARBE_RAHMEN);
  tft.setTextColor(FARBE_TTT_AKTIV, FARBE_TTT_BTN_MP);
  tft.drawString("Multiplayer", bx + bw / 2, y2 + bh / 2, 2);

  tft.fillRoundRect(bx, y3, bw, bh, 8, FARBE_TTT_BTN_HS);
  tft.drawRoundRect(bx, y3, bw, bh, 8, FARBE_RAHMEN);
  tft.setTextColor(FARBE_TTT_TEXT, FARBE_TTT_BTN_HS);
  tft.drawString("Highscores", bx + bw / 2, y3 + bh / 2, 1);
}

void tictactoe_hs_zeichnen() {
  ui_inhalt_hintergrund_zeichnen();
  header_zeichnen();
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TTT_AKTIV, FARBE_TTT_BG);
  tft.drawString("HIGHSCORES (Siege vs KI)", SCREEN_W / 2, HEADER_HOEHE + 12, 1);
  tft.setTextDatum(TL_DATUM);
  int y = HEADER_HOEHE + 36;
  if (ttt_hs_n == 0) {
    tft.setTextColor(FARBE_TTT_TEXT, FARBE_TTT_BG);
    tft.drawString("Keine Eintraege", 16, y, 1);
  } else {
    for (int i = 0; i < ttt_hs_n; i++) {
      char line[40];
      snprintf(line, sizeof(line), "%d.  %5d   %s", i + 1, ttt_hs[i].punkte, ttt_hs[i].datum);
      tft.setTextColor(FARBE_TTT_TEXT, FARBE_TTT_BG);
      tft.drawString(line, 16, y, 1);
      y += 16;
    }
  }
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Tippen = Zurueck", SCREEN_W / 2, SCREEN_H - 16, 1);
}

void tictactoe_ende_zeichnen() {
  tictactoe_brett_zeichnen();
  tictactoe_status_zeichnen();

  int bx = SCREEN_W / 2 - 90;
  int by = SCREEN_H - 52;
  tft.fillRoundRect(bx, by, 180, 36, 6, FARBE_TTT_BOARD);
  tft.drawRoundRect(bx, by, 180, 36, 6, FARBE_TTT_AKTIV);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TTT_AKTIV, FARBE_TTT_BOARD);

  if (ttt_gewinner == 0) {
    tft.drawString("Unentschieden!", SCREEN_W / 2, by + 18, 1);
  } else if (ttt_modus == TTT_MODUS_SP) {
    if (ttt_gewinner == TTT_X) {
      tft.setTextColor(FARBE_TTT_WIN, FARBE_TTT_BOARD);
      tft.drawString("Du gewinnst!", SCREEN_W / 2, by + 18, 1);
    } else {
      tft.drawString("Computer gewinnt", SCREEN_W / 2, by + 18, 1);
    }
  } else {
    char buf[24];
    snprintf(buf, sizeof(buf), "Spieler %s gewinnt!", ttt_gewinner == TTT_X ? "X" : "O");
    tft.setTextColor(FARBE_TTT_WIN, FARBE_TTT_BOARD);
    tft.drawString(buf, SCREEN_W / 2, by + 18, 1);
  }
}

void tictactoe_verlust_menu_zeichnen() {
  ui_inhalt_hintergrund_zeichnen();
  header_zeichnen();
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TTT_AKTIV, FARBE_TTT_BG);
  char line[48];
  snprintf(line, sizeof(line), "Serie beendet: %d Siege", ttt_siege_sp);
  tft.drawString(line, SCREEN_W / 2, HEADER_HOEHE + 24, 1);
  const char* labels[3] = { "Neue Runde starten", "Zur Spieleauswahl", "Zum Hauptmenue" };
  for (int i = 0; i < 3; i++) {
    int y = HEADER_HOEHE + 48 + i * 48;
    tft.fillRoundRect(28, y, 264, 38, 7, FARBE_TTT_BOARD);
    tft.drawRoundRect(28, y, 264, 38, 7, FARBE_RAHMEN);
    tft.setTextColor(FARBE_TTT_AKTIV, FARBE_TTT_BOARD);
    tft.drawString(labels[i], SCREEN_W / 2, y + 19, 1);
  }
}

void tictactoe_neues_spiel() {
  for (int i = 0; i < 9; i++) ttt_feld[i] = TTT_LEER;
  ttt_am_zug = TTT_X;
  ttt_gewinner = 0;
  ttt_ki_denkt = false;
  ttt_phase = TTT_PHASE_SPIEL;

  ui_inhalt_hintergrund_zeichnen();
  header_zeichnen();
  tictactoe_status_zeichnen();
  tictactoe_brett_zeichnen();
}

// ----------------------------------------------------------------------------
//  Steuerung
// ----------------------------------------------------------------------------
void tictactoe_spiel_starten() {
  ttt_phase = TTT_PHASE_MENU;
  ttt_siege_sp = 0;
  tictactoe_hs_laden();
  tictactoe_menu_zeichnen();
}

void tictactoe_spiel_verlassen() {
  // Session-Siege ggf. eintragen, wenn > 0
  if (ttt_siege_sp > 0) {
    tictactoe_hs_eintragen(ttt_siege_sp);
    ttt_siege_sp = 0;
  }
}

void tictactoe_zug_setzen(int idx) {
  if (idx < 0 || idx > 8) return;
  if (ttt_feld[idx] != TTT_LEER) return;
  if (ttt_phase != TTT_PHASE_SPIEL) return;

  ttt_feld[idx] = ttt_am_zug;
  tictactoe_zelle_zeichnen(idx);

  int w = ttt_pruefe_gewinner();
  if (w != 0) {
    ttt_gewinner = w;
    ttt_phase = TTT_PHASE_ENDE;
    ttt_ende_zeit = millis() + 1600;
    if (ttt_modus == TTT_MODUS_SP && w == TTT_X) {
      ttt_siege_sp++;
    }
    tictactoe_ende_zeichnen();
    if (ttt_modus == TTT_MODUS_SP) {
      if (w == TTT_X) led_fx_win();
      else led_fx_fail();
    } else {
      led_fx_win();
    }
    return;
  }
  if (ttt_brett_voll()) {
    ttt_gewinner = 0;
    ttt_phase = TTT_PHASE_ENDE;
    ttt_ende_zeit = millis() + 1600;
    tictactoe_ende_zeichnen();
    led_fx_flash(180, 180, 40, 500);
    return;
  }

  ttt_am_zug = (ttt_am_zug == TTT_X) ? TTT_O : TTT_X;
  tictactoe_status_zeichnen();

  if (ttt_modus == TTT_MODUS_SP && ttt_am_zug == TTT_O) {
    ttt_ki_denkt = true;
    ttt_ki_zeit = millis() + 350;  // kurze Denkpause
    tictactoe_status_zeichnen();
  }
}

void tictactoe_tick_ausfuehren() {
  if (ttt_phase == TTT_PHASE_ENDE && millis() >= ttt_ende_zeit) {
    if (ttt_modus == TTT_MODUS_SP && ttt_gewinner == TTT_X) tictactoe_neues_spiel();
    else if (ttt_modus == TTT_MODUS_SP) {
      if (ttt_siege_sp > 0) { tictactoe_hs_eintragen(ttt_siege_sp); ttt_siege_sp = 0; }
      ttt_phase = TTT_PHASE_LOSS;
      tictactoe_verlust_menu_zeichnen();
    } else ttt_ende_zeit = 0xFFFFFFFFUL;
    return;
  }
  if (ttt_phase != TTT_PHASE_SPIEL) return;
  if (!ttt_ki_denkt) return;
  if (millis() < ttt_ki_zeit) return;

  ttt_ki_denkt = false;
  int zug = ttt_ki_zug();
  if (zug >= 0) tictactoe_zug_setzen(zug);
}

void tictactoe_touch_behandeln() {
  if (ttt_phase == TTT_PHASE_MENU) {
    int bw = 200, bh = 40;
    int bx = (SCREEN_W - bw) / 2;
    int y1 = HEADER_HOEHE + 60;
    int y2 = y1 + bh + 14;
    int y3 = y2 + bh + 14;

    if (touch_x >= bx && touch_x <= bx + bw && touch_y >= y1 && touch_y <= y1 + bh) {
      ttt_modus = TTT_MODUS_SP;
      tictactoe_neues_spiel();
      return;
    }
    if (touch_x >= bx && touch_x <= bx + bw && touch_y >= y2 && touch_y <= y2 + bh) {
      ttt_modus = TTT_MODUS_MP;
      tictactoe_neues_spiel();
      return;
    }
    if (touch_x >= bx && touch_x <= bx + bw && touch_y >= y3 && touch_y <= y3 + bh) {
      ttt_phase = TTT_PHASE_HS;
      tictactoe_hs_zeichnen();
      return;
    }
    return;
  }

  if (ttt_phase == TTT_PHASE_HS) {
    ttt_phase = TTT_PHASE_MENU;
    tictactoe_menu_zeichnen();
    return;
  }

  if (ttt_phase == TTT_PHASE_LOSS) {
    int y0 = HEADER_HOEHE + 48;
    if (touch_y >= y0 && touch_y < y0 + 38) {
      ttt_modus = TTT_MODUS_SP; tictactoe_neues_spiel(); return;
    }
    if (touch_y >= y0 + 48 && touch_y < y0 + 86) {
      ttt_phase = TTT_PHASE_MENU; tictactoe_menu_zeichnen(); return;
    }
    if (touch_y >= y0 + 96 && touch_y < y0 + 134) {
      spiel_aktiv = SPIEL_KEINS; view_index = 0; bildschirm_komplett_neu_zeichnen(); return;
    }
    return;
  }

  if (ttt_phase == TTT_PHASE_ENDE) {
    if (ttt_modus == TTT_MODUS_MP) { ttt_phase = TTT_PHASE_MENU; tictactoe_menu_zeichnen(); }
    return;
  }

  if (ttt_phase != TTT_PHASE_SPIEL) return;
  if (ttt_ki_denkt) return;
  // Im SP nur wenn Spieler (X) dran ist
  if (ttt_modus == TTT_MODUS_SP && ttt_am_zug != TTT_X) return;

  int bx = ttt_board_x();
  int by = ttt_board_y();
  for (int i = 0; i < 9; i++) {
    int c = i % 3;
    int r = i / 3;
    int x = bx + c * (TTT_CELL + TTT_GAP);
    int y = by + r * (TTT_CELL + TTT_GAP);
    if (touch_x >= x && touch_x <= x + TTT_CELL &&
        touch_y >= y && touch_y <= y + TTT_CELL) {
      tictactoe_zug_setzen(i);
      return;
    }
  }
}
