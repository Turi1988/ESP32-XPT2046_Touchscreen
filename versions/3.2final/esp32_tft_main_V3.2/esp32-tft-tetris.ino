// ============================================================================
//  SPIEL: TETRIS (spiel_aktiv == SPIEL_TETRIS)
//  Eigene Datei: esp32-tft-tetris.ino
//
//  Klassisches Tetris:
//  - 10x18 Spielfeld (passend zu 240px Hoehe)
//  - 7 Tetrominoes (I, O, T, S, Z, J, L)
//  - Highscore auf SD-Karte
//  - Gravity + Reihen loeschen
//  Touch: links=links, rechts=rechts, mitte=drehen, unten=Soft-Drop
// ============================================================================

// Layout fuer 320x240 (Rotation 1):
// Header 22px + Feld 18*11=198 + kleiner Rand = passt in 240px
// Spielfeld mittig, Info-Spalte rechts daneben
#define TETRIS_BREITE        10
#define TETRIS_HOEHE         18
#define TETRIS_ZELLENGR      11

#define TETRIS_FELD_W        (TETRIS_BREITE * TETRIS_ZELLENGR)
#define TETRIS_INFO_W        90
// Feld + Abstand + Info-Spalte, dann horizontal zentrieren
#define TETRIS_FELD_X        ((SCREEN_W - (TETRIS_FELD_W + 10 + TETRIS_INFO_W)) / 2)
#define TETRIS_FELD_Y        (HEADER_HOEHE + 2)

#define TETRIS_PREVIEW_X     (TETRIS_FELD_X + TETRIS_FELD_W + 10)
#define TETRIS_PREVIEW_Y     (HEADER_HOEHE + 48)

#define TETRIS_PHASE_MENU    0
#define TETRIS_PHASE_SPIEL   1
#define TETRIS_PHASE_ENDE    2
#define TETRIS_PHASE_HS      3
#define TETRIS_PHASE_PAUSE   4

#define TETRIS_GRAVITY_START 700
#define TETRIS_GRAVITY_MIN   80

// Startgeschwindigkeit: 0=Langsam 1=Normal 2=Schnell
static int tetris_start_speed = 1;
static const unsigned long TETRIS_SPEED_MS[3] = { 1000, 700, 400 };

// Pause-Button in der Info-Spalte, unter Score/Level/Lines
#define TETRIS_PAUSE_W   44
#define TETRIS_PAUSE_H   22
#define TETRIS_PAUSE_X   (TETRIS_PREVIEW_X + 4)
#define TETRIS_PAUSE_Y   (TETRIS_PREVIEW_Y + 100)

static const char* TETRIS_HS_DATEI = "/highscores/tetris_hs.txt";
#define TETRIS_MAX_SCORES    8

// Farben
#define FARBE_TETRIS_BG      tft.color565(10, 15, 25)
#define FARBE_TETRIS_BRETT   tft.color565(20, 25, 40)
#define FARBE_TETRIS_GRID    tft.color565(35, 40, 55)
#define FARBE_TETRIS_I       tft.color565(0, 220, 220)
#define FARBE_TETRIS_O       tft.color565(220, 220, 0)
#define FARBE_TETRIS_T       tft.color565(160, 0, 220)
#define FARBE_TETRIS_S       tft.color565(0, 220, 0)
#define FARBE_TETRIS_Z       tft.color565(220, 0, 0)
#define FARBE_TETRIS_J       tft.color565(0, 60, 220)
#define FARBE_TETRIS_L       tft.color565(220, 140, 0)
#define FARBE_TETRIS_TEXT    tft.color565(200, 200, 210)
#define FARBE_TETRIS_AKTIV   tft.color565(255, 255, 255)

// Formen: 4 Bloecke relativ zum Pivot (x,y), 4 Rotationen
// Format: [art][rotation][block][0=x/1=y]
static const int8_t tetris_formen[7][4][4][2] = {
  // I
  {{{0,1},{1,1},{2,1},{3,1}}, {{2,0},{2,1},{2,2},{2,3}},
   {{0,2},{1,2},{2,2},{3,2}}, {{1,0},{1,1},{1,2},{1,3}}},
  // O
  {{{1,0},{2,0},{1,1},{2,1}}, {{1,0},{2,0},{1,1},{2,1}},
   {{1,0},{2,0},{1,1},{2,1}}, {{1,0},{2,0},{1,1},{2,1}}},
  // T
  {{{1,0},{0,1},{1,1},{2,1}}, {{1,0},{1,1},{2,1},{1,2}},
   {{0,1},{1,1},{2,1},{1,2}}, {{1,0},{0,1},{1,1},{1,2}}},
  // S
  {{{1,0},{2,0},{0,1},{1,1}}, {{1,0},{1,1},{2,1},{2,2}},
   {{1,1},{2,1},{0,2},{1,2}}, {{0,0},{0,1},{1,1},{1,2}}},
  // Z
  {{{0,0},{1,0},{1,1},{2,1}}, {{2,0},{1,1},{2,1},{1,2}},
   {{0,1},{1,1},{1,2},{2,2}}, {{1,0},{0,1},{1,1},{0,2}}},
  // J
  {{{0,0},{0,1},{1,1},{2,1}}, {{1,0},{2,0},{1,1},{1,2}},
   {{0,1},{1,1},{2,1},{2,2}}, {{1,0},{1,1},{0,2},{1,2}}},
  // L
  {{{2,0},{0,1},{1,1},{2,1}}, {{1,0},{1,1},{1,2},{2,2}},
   {{0,1},{1,1},{2,1},{0,2}}, {{0,0},{1,0},{1,1},{1,2}}}
};

static const uint16_t tetris_farben_art[7] = {
  FARBE_TETRIS_I, FARBE_TETRIS_O, FARBE_TETRIS_T,
  FARBE_TETRIS_S, FARBE_TETRIS_Z, FARBE_TETRIS_J, FARBE_TETRIS_L
};

// Spielfeld: 0=leer, 1-7=Art
// (Struct TetrisStein / TetrisHS liegen im Hauptfile wegen Arduino-Prototypen)
int tetris_feld[TETRIS_BREITE][TETRIS_HOEHE];
uint16_t tetris_zellfarbe[TETRIS_BREITE][TETRIS_HOEHE];

TetrisStein tetris_akt;
TetrisStein tetris_next;

int tetris_score = 0;
int tetris_level = 1;
int tetris_lines = 0;
int tetris_phase = TETRIS_PHASE_MENU;

unsigned long tetris_last_grav = 0;
unsigned long tetris_grav_ms = TETRIS_GRAVITY_START;
unsigned long tetris_last_touch = 0;

TetrisHS tetris_hs[TETRIS_MAX_SCORES];
int tetris_hs_n = 0;

// ----------------------------------------------------------------------------
//  Highscore
// ----------------------------------------------------------------------------
void tetris_hs_laden() {
  tetris_hs_n = 0;
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  File f = SD.open(TETRIS_HS_DATEI, FILE_READ);
  if (!f) { sd_bus_freigeben(); return; }
  while (f.available() && tetris_hs_n < TETRIS_MAX_SCORES) {
    String z = f.readStringUntil('\n');
    z.trim();
    if (z.length() == 0) continue;
    int k = z.indexOf(',');
    if (k > 0) {
      tetris_hs[tetris_hs_n].punkte = z.substring(0, k).toInt();
      String d = z.substring(k + 1);
      d.toCharArray(tetris_hs[tetris_hs_n].datum, sizeof(tetris_hs[0].datum));
      tetris_hs_n++;
    }
  }
  f.close();
  sd_bus_freigeben();
}

void tetris_hs_speichern() {
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  if (!SD.exists("/highscores")) SD.mkdir("/highscores");
  File f = SD.open(TETRIS_HS_DATEI, FILE_WRITE);
  if (!f) { sd_bus_freigeben(); return; }
  for (int i = 0; i < tetris_hs_n; i++) {
    f.print(tetris_hs[i].punkte);
    f.print(',');
    f.println(tetris_hs[i].datum);
  }
  f.close();
  sd_bus_freigeben();
}

void tetris_hs_eintragen(int punkte) {
  int platz = tetris_hs_n;
  for (int i = 0; i < tetris_hs_n; i++) {
    if (punkte > tetris_hs[i].punkte) { platz = i; break; }
  }
  if (platz >= TETRIS_MAX_SCORES) return;
  if (tetris_hs_n < TETRIS_MAX_SCORES) tetris_hs_n++;
  for (int i = tetris_hs_n - 1; i > platz; i--) tetris_hs[i] = tetris_hs[i - 1];
  tetris_hs[platz].punkte = punkte;
  time_t jetzt = time(nullptr);
  struct tm *lt = localtime(&jetzt);
  strftime(tetris_hs[platz].datum, sizeof(tetris_hs[0].datum), "%d.%m.%Y %H:%M", lt);
  tetris_hs_speichern();
}

// ----------------------------------------------------------------------------
//  Spielfeld-Logik
// ----------------------------------------------------------------------------
void tetris_feld_leeren() {
  for (int x = 0; x < TETRIS_BREITE; x++)
    for (int y = 0; y < TETRIS_HOEHE; y++) {
      tetris_feld[x][y] = 0;
      tetris_zellfarbe[x][y] = 0;
    }
}

bool tetris_kollision(const TetrisStein &s, int ox = 0, int oy = 0, int orot = -1) {
  int r = (orot < 0) ? s.rot : orot;
  for (int i = 0; i < 4; i++) {
    int bx = s.x + tetris_formen[s.art][r][i][0] + ox;
    int by = s.y + tetris_formen[s.art][r][i][1] + oy;
    if (bx < 0 || bx >= TETRIS_BREITE || by >= TETRIS_HOEHE) return true;
    if (by >= 0 && tetris_feld[bx][by] != 0) return true;
  }
  return false;
}

void tetris_ablegen(const TetrisStein &s) {
  for (int i = 0; i < 4; i++) {
    int bx = s.x + tetris_formen[s.art][s.rot][i][0];
    int by = s.y + tetris_formen[s.art][s.rot][i][1];
    if (bx >= 0 && bx < TETRIS_BREITE && by >= 0 && by < TETRIS_HOEHE) {
      tetris_feld[bx][by] = s.art + 1;
      tetris_zellfarbe[bx][by] = tetris_farben_art[s.art];
    }
  }
}

int tetris_reihen_loeschen() {
  int geloescht = 0;
  for (int y = TETRIS_HOEHE - 1; y >= 0; y--) {
    bool voll = true;
    for (int x = 0; x < TETRIS_BREITE; x++) {
      if (tetris_feld[x][y] == 0) { voll = false; break; }
    }
    if (voll) {
      geloescht++;
      for (int yy = y; yy > 0; yy--)
        for (int x = 0; x < TETRIS_BREITE; x++) {
          tetris_feld[x][yy] = tetris_feld[x][yy - 1];
          tetris_zellfarbe[x][yy] = tetris_zellfarbe[x][yy - 1];
        }
      for (int x = 0; x < TETRIS_BREITE; x++) {
        tetris_feld[x][0] = 0;
        tetris_zellfarbe[x][0] = 0;
      }
      y++;
    }
  }
  if (geloescht > 0) {
    static const int pkt[] = {0, 40, 100, 300, 1200};
    tetris_lines += geloescht;
    tetris_score += pkt[geloescht] * tetris_level;
    int alt_level = tetris_level;
    tetris_level = 1 + tetris_lines / 10;
    unsigned long base = TETRIS_SPEED_MS[tetris_start_speed];
    tetris_grav_ms = (base > (tetris_level - 1) * 35) ? base - (tetris_level - 1) * 35 : TETRIS_GRAVITY_MIN;
    if (tetris_grav_ms < TETRIS_GRAVITY_MIN) tetris_grav_ms = TETRIS_GRAVITY_MIN;
    // LED: Tetris / Mehrfachreihen
    if (geloescht >= 4) led_fx_win();
    else if (geloescht >= 2) led_fx_success();
    else led_fx_flash(40, 180, 80, 250);
    if (tetris_level > alt_level) led_fx_levelup();
  }
  return geloescht;
}

void tetris_neuer_stein() {
  tetris_akt = tetris_next;
  tetris_akt.x = 3;
  tetris_akt.y = 0;
  tetris_akt.rot = 0;
  tetris_next.art = random(0, 7);
  tetris_next.x = 0;
  tetris_next.y = 0;
  tetris_next.rot = 0;
  if (tetris_kollision(tetris_akt)) {
    tetris_phase = TETRIS_PHASE_ENDE;
    tetris_hs_eintragen(tetris_score);
    led_fx_fail();
  }
}

// ----------------------------------------------------------------------------
//  Zeichnen
// ----------------------------------------------------------------------------
void tetris_zelle(int x, int y, uint16_t farbe, bool leer) {
  int px = TETRIS_FELD_X + x * TETRIS_ZELLENGR;
  int py = TETRIS_FELD_Y + y * TETRIS_ZELLENGR;
  if (leer) {
    tft.fillRect(px + 1, py + 1, TETRIS_ZELLENGR - 2, TETRIS_ZELLENGR - 2, FARBE_TETRIS_BRETT);
  } else {
    bool grafik = false;
    for (int art = 0; art < 7; ++art) {
      if (farbe != tetris_farben_art[art]) continue;
      char pfad[72];
      snprintf(pfad, sizeof(pfad), "/texturen/spiele/tetris/stein_%d.bmp", art + 1);
      grafik = grafik_zeichnen(pfad, px + TETRIS_ZELLENGR/2, py + TETRIS_ZELLENGR/2,
                               TETRIS_ZELLENGR - 2, TETRIS_ZELLENGR - 2);
      break;
    }
    if (!grafik) tft.fillRect(px + 1, py + 1, TETRIS_ZELLENGR - 2, TETRIS_ZELLENGR - 2, farbe);
  }
  tft.drawRect(px, py, TETRIS_ZELLENGR, TETRIS_ZELLENGR, FARBE_TETRIS_GRID);
}

void tetris_feld_zeichnen() {
  tft.fillRoundRect(TETRIS_FELD_X - 2, TETRIS_FELD_Y - 2,
                    TETRIS_BREITE * TETRIS_ZELLENGR + 4,
                    TETRIS_HOEHE * TETRIS_ZELLENGR + 4, 3, FARBE_TETRIS_BRETT);
  for (int y = 0; y < TETRIS_HOEHE; y++)
    for (int x = 0; x < TETRIS_BREITE; x++) {
      if (tetris_feld[x][y] == 0)
        tetris_zelle(x, y, 0, true);
      else
        tetris_zelle(x, y, tetris_zellfarbe[x][y], false);
    }
}

void tetris_stein_zeichnen(const TetrisStein &s, bool ghost = false) {
  uint16_t f = ghost ? tft.color565(60, 60, 70) : tetris_farben_art[s.art];
  for (int i = 0; i < 4; i++) {
    int bx = s.x + tetris_formen[s.art][s.rot][i][0];
    int by = s.y + tetris_formen[s.art][s.rot][i][1];
    if (bx >= 0 && bx < TETRIS_BREITE && by >= 0 && by < TETRIS_HOEHE)
      tetris_zelle(bx, by, f, false);
  }
}

void tetris_stein_loeschen(const TetrisStein &s) {
  for (int i = 0; i < 4; i++) {
    int bx = s.x + tetris_formen[s.art][s.rot][i][0];
    int by = s.y + tetris_formen[s.art][s.rot][i][1];
    if (bx >= 0 && bx < TETRIS_BREITE && by >= 0 && by < TETRIS_HOEHE)
      tetris_zelle(bx, by, 0, true);
  }
}

void tetris_pause_button_zeichnen() {
  uint16_t f = (tetris_phase == TETRIS_PHASE_PAUSE)
                 ? tft.color565(140, 100, 40)
                 : tft.color565(50, 70, 100);
  tft.fillRoundRect(TETRIS_PAUSE_X, TETRIS_PAUSE_Y, TETRIS_PAUSE_W, TETRIS_PAUSE_H, 4, f);
  tft.drawRoundRect(TETRIS_PAUSE_X, TETRIS_PAUSE_Y, TETRIS_PAUSE_W, TETRIS_PAUSE_H, 4, FARBE_TETRIS_AKTIV);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TETRIS_AKTIV, f);
  tft.drawString(tetris_phase == TETRIS_PHASE_PAUSE ? ">>" : "||",
                 TETRIS_PAUSE_X + TETRIS_PAUSE_W / 2,
                 TETRIS_PAUSE_Y + TETRIS_PAUSE_H / 2, 1);
}

void tetris_info_zeichnen() {
  int ix = TETRIS_PREVIEW_X;
  int iy = TETRIS_PREVIEW_Y;
  const int zelle = 10;   // Preview-Zellen etwas kleiner

  // Titel oben in der Info-Spalte (nicht ueber dem Pause-Button)
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(FARBE_TETRIS_AKTIV, FARBE_TETRIS_BG);
  tft.drawString("TETRIS", ix, HEADER_HOEHE + 4, 1);

  tft.setTextColor(FARBE_TETRIS_TEXT, FARBE_TETRIS_BG);
  tft.drawString("Naechster", ix, iy - 22, 1);
  tft.drawString("Stein", ix, iy - 12, 1);

  // Box leeren und echten NEXT-Stein zeichnen
  tft.fillRoundRect(ix - 2, iy - 2, 54, 48, 3, FARBE_TETRIS_BRETT);
  int minx = 3, maxx = 0, miny = 3, maxy = 0;
  for (int i = 0; i < 4; i++) {
    int bx = tetris_formen[tetris_next.art][0][i][0];
    int by = tetris_formen[tetris_next.art][0][i][1];
    if (bx < minx) minx = bx;
    if (bx > maxx) maxx = bx;
    if (by < miny) miny = by;
    if (by > maxy) maxy = by;
  }
  int form_w = (maxx - minx + 1) * zelle;
  int form_h = (maxy - miny + 1) * zelle;
  int ox = ix + (50 - form_w) / 2;
  int oy = iy + (44 - form_h) / 2;
  for (int i = 0; i < 4; i++) {
    int bx = tetris_formen[tetris_next.art][0][i][0] - minx;
    int by = tetris_formen[tetris_next.art][0][i][1] - miny;
    int px = ox + bx * zelle;
    int py = oy + by * zelle;
    char pfad[72];
    snprintf(pfad, sizeof(pfad), "/texturen/spiele/tetris/stein_%d.bmp", tetris_next.art + 1);
    if (!grafik_zeichnen(pfad, px + zelle/2, py + zelle/2, zelle - 2, zelle - 2))
      tft.fillRect(px + 1, py + 1, zelle - 2, zelle - 2, tetris_farben_art[tetris_next.art]);
    tft.drawRect(px, py, zelle, zelle, FARBE_TETRIS_GRID);
  }

  char buf[24];
  int y = iy + 52;
  tft.setTextColor(FARBE_TETRIS_TEXT, FARBE_TETRIS_BG);
  // Hintergrund streifen, damit alte Ziffern nicht stehen bleiben
  tft.fillRect(ix, y, TETRIS_INFO_W - 4, 40, FARBE_TETRIS_BG);
  snprintf(buf, sizeof(buf), "Score %d", tetris_score);
  tft.drawString(buf, ix, y, 1);
  y += 13;
  snprintf(buf, sizeof(buf), "Level %d", tetris_level);
  tft.drawString(buf, ix, y, 1);
  y += 13;
  snprintf(buf, sizeof(buf), "Lines %d", tetris_lines);
  tft.drawString(buf, ix, y, 1);

  tetris_pause_button_zeichnen();
}

void tetris_gameover_zeichnen() {
  int bx = SCREEN_W / 2 - 90;
  int by = SCREEN_H / 2 - 40;
  tft.fillRoundRect(bx, by, 180, 80, 8, FARBE_TETRIS_BRETT);
  tft.drawRoundRect(bx, by, 180, 80, 8, FARBE_TETRIS_AKTIV);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TETRIS_AKTIV, FARBE_TETRIS_BRETT);
  tft.drawString("GAME OVER", SCREEN_W / 2, by + 18, 2);
  char buf[20];
  snprintf(buf, sizeof(buf), "Score: %d", tetris_score);
  tft.drawString(buf, SCREEN_W / 2, by + 42, 1);
  tft.drawString("Tippen = Highscores", SCREEN_W / 2, by + 62, 1);
}

void tetris_hs_zeichnen() {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_TETRIS_BG);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TETRIS_AKTIV, FARBE_TETRIS_BG);
  tft.drawString("HIGH SCORES", SCREEN_W / 2, HEADER_HOEHE + 10, 2);
  tft.setTextDatum(TL_DATUM);
  int y = HEADER_HOEHE + 32;
  if (tetris_hs_n == 0) {
    tft.setTextColor(FARBE_TETRIS_TEXT, FARBE_TETRIS_BG);
    tft.drawString("Keine Eintraege", 16, y, 1);
  } else {
    for (int i = 0; i < tetris_hs_n; i++) {
      char line[40];
      snprintf(line, sizeof(line), "%d.  %5d   %s", i + 1, tetris_hs[i].punkte, tetris_hs[i].datum);
      tft.setTextColor(FARBE_TETRIS_TEXT, FARBE_TETRIS_BG);
      tft.drawString(line, 16, y, 1);
      y += 16;
    }
  }
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Tippen = Neues Spiel", SCREEN_W / 2, SCREEN_H - 16, 1);
}

// ----------------------------------------------------------------------------
//  Spielsteuerung
// ----------------------------------------------------------------------------
void tetris_menu_zeichnen() {
  tft.fillScreen(FARBE_TETRIS_BG);
  header_zeichnen();
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TETRIS_AKTIV, FARBE_TETRIS_BG);
  tft.drawString("TETRIS", SCREEN_W / 2, HEADER_HOEHE + 28, 4);

  // Geschwindigkeit
  tft.setTextColor(FARBE_TETRIS_TEXT, FARBE_TETRIS_BG);
  tft.drawString("Geschwindigkeit", SCREEN_W / 2, HEADER_HOEHE + 70, 1);
  static const char* sn[] = { "Langsam", "Normal", "Schnell" };
  int bw = 80, bh = 28, gap = 8;
  int x0 = (SCREEN_W - (3 * bw + 2 * gap)) / 2;
  int y = HEADER_HOEHE + 88;
  for (int i = 0; i < 3; i++) {
    uint16_t bg = (i == tetris_start_speed) ? tft.color565(60, 120, 80) : FARBE_TETRIS_BRETT;
    tft.fillRoundRect(x0 + i * (bw + gap), y, bw, bh, 6, bg);
    tft.setTextColor(FARBE_TETRIS_AKTIV, bg);
    tft.drawString(sn[i], x0 + i * (bw + gap) + bw / 2, y + bh / 2, 1);
  }

  // Start-Button
  int sx = SCREEN_W / 2 - 60, sy = HEADER_HOEHE + 140;
  tft.fillRoundRect(sx, sy, 120, 36, 8, tft.color565(50, 100, 160));
  tft.setTextColor(FARBE_TETRIS_AKTIV, tft.color565(50, 100, 160));
  tft.drawString("Start", SCREEN_W / 2, sy + 18, 2);

  tft.setTextColor(tft.color565(140, 150, 160), FARBE_TETRIS_BG);
  tft.drawString("Home = zurueck", SCREEN_W / 2, SCREEN_H - 14, 1);
}

void tetris_spiel_neu() {
  tetris_feld_leeren();
  tetris_score = 0;
  tetris_level = 1;
  tetris_lines = 0;
  tetris_phase = TETRIS_PHASE_SPIEL;
  tetris_last_grav = millis();
  tetris_grav_ms = TETRIS_SPEED_MS[tetris_start_speed];
  tetris_next.art = random(0, 7);
  tetris_next.rot = 0;
  tetris_hs_laden();

  tft.fillScreen(FARBE_TETRIS_BG);
  header_zeichnen();

  tetris_feld_zeichnen();
  tetris_neuer_stein();
  tetris_info_zeichnen();
  if (tetris_phase == TETRIS_PHASE_SPIEL)
    tetris_stein_zeichnen(tetris_akt);
}

void tetris_spiel_starten() {
  tetris_phase = TETRIS_PHASE_MENU;
  tetris_hs_laden();
  tetris_menu_zeichnen();
}

void tetris_spiel_verlassen() {
  // nichts spezielles
}

void tetris_pause_umschalten() {
  if (tetris_phase == TETRIS_PHASE_SPIEL) {
    tetris_phase = TETRIS_PHASE_PAUSE;
    // Pause-Overlay
    int bx = SCREEN_W / 2 - 70;
    int by = SCREEN_H / 2 - 24;
    tft.fillRoundRect(bx, by, 140, 48, 8, FARBE_TETRIS_BRETT);
    tft.drawRoundRect(bx, by, 140, 48, 8, FARBE_TETRIS_AKTIV);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TETRIS_AKTIV, FARBE_TETRIS_BRETT);
    tft.drawString("PAUSE", SCREEN_W / 2, by + 16, 2);
    tft.drawString("|| zum Weiterspielen", SCREEN_W / 2, by + 34, 1);
    tetris_pause_button_zeichnen();
  } else if (tetris_phase == TETRIS_PHASE_PAUSE) {
    tetris_phase = TETRIS_PHASE_SPIEL;
    tetris_last_grav = millis();
    // Spielfeld neu zeichnen (Overlay weg)
    tetris_feld_zeichnen();
    tetris_stein_zeichnen(tetris_akt);
    tetris_info_zeichnen();
  }
}

void tetris_tick_ausfuehren() {
  if (tetris_phase != TETRIS_PHASE_SPIEL) return;
  unsigned long jetzt = millis();
  if (jetzt - tetris_last_grav < tetris_grav_ms) return;
  tetris_last_grav = jetzt;

  if (!tetris_kollision(tetris_akt, 0, 1)) {
    tetris_stein_loeschen(tetris_akt);
    tetris_akt.y++;
    tetris_stein_zeichnen(tetris_akt);
  } else {
    tetris_ablegen(tetris_akt);
    tetris_reihen_loeschen();
    tetris_feld_zeichnen();
    // WICHTIG: erst neuen Stein generieren, dann NEXT aktualisieren
    tetris_neuer_stein();
    tetris_info_zeichnen();
    if (tetris_phase == TETRIS_PHASE_ENDE) {
      tetris_gameover_zeichnen();
    } else {
      tetris_stein_zeichnen(tetris_akt);
    }
  }
}

void tetris_touch_behandeln() {
  unsigned long jetzt = millis();
  if (jetzt - tetris_last_touch < 120) return;
  tetris_last_touch = jetzt;

  if (tetris_phase == TETRIS_PHASE_MENU) {
    // Geschwindigkeit-Buttons
    int bw = 80, bh = 28, gap = 8;
    int x0 = (SCREEN_W - (3 * bw + 2 * gap)) / 2;
    int y = HEADER_HOEHE + 88;
    for (int i = 0; i < 3; i++) {
      int bx = x0 + i * (bw + gap);
      if (touch_x >= bx && touch_x <= bx + bw && touch_y >= y && touch_y <= y + bh) {
        tetris_start_speed = i;
        tetris_menu_zeichnen();
        return;
      }
    }
    // Start
    int sx = SCREEN_W / 2 - 60, sy = HEADER_HOEHE + 140;
    if (touch_x >= sx && touch_x <= sx + 120 && touch_y >= sy && touch_y <= sy + 36) {
      tetris_spiel_neu();
    }
    return;
  }

  if (tetris_phase == TETRIS_PHASE_ENDE) {
    tetris_phase = TETRIS_PHASE_HS;
    tetris_hs_zeichnen();
    return;
  }
  if (tetris_phase == TETRIS_PHASE_HS) {
    tetris_phase = TETRIS_PHASE_MENU;
    tetris_menu_zeichnen();
    return;
  }

  // Pause-Button (auch im Pausen-Zustand zum Fortsetzen)
  if (touch_x >= TETRIS_PAUSE_X && touch_x <= TETRIS_PAUSE_X + TETRIS_PAUSE_W &&
      touch_y >= TETRIS_PAUSE_Y && touch_y <= TETRIS_PAUSE_Y + TETRIS_PAUSE_H) {
    tetris_pause_umschalten();
    return;
  }

  if (tetris_phase == TETRIS_PHASE_PAUSE) {
    // Tippen irgendwo sonst waehrend Pause = weiterspielen
    tetris_pause_umschalten();
    return;
  }
  if (tetris_phase != TETRIS_PHASE_SPIEL) return;

  int fw = TETRIS_BREITE * TETRIS_ZELLENGR;
  int fh = TETRIS_HOEHE * TETRIS_ZELLENGR;

  // Soft-Drop (unteres Drittel des Feldes)
  if (touch_y > TETRIS_FELD_Y + fh * 2 / 3 &&
      touch_x >= TETRIS_FELD_X && touch_x <= TETRIS_FELD_X + fw) {
    if (!tetris_kollision(tetris_akt, 0, 1)) {
      tetris_stein_loeschen(tetris_akt);
      tetris_akt.y++;
      tetris_stein_zeichnen(tetris_akt);
      tetris_last_grav = millis();
    }
    return;
  }

  // Links
  if (touch_x < TETRIS_FELD_X + fw / 3) {
    if (!tetris_kollision(tetris_akt, -1, 0)) {
      tetris_stein_loeschen(tetris_akt);
      tetris_akt.x--;
      tetris_stein_zeichnen(tetris_akt);
    }
    return;
  }
  // Rechts
  if (touch_x > TETRIS_FELD_X + fw * 2 / 3) {
    if (!tetris_kollision(tetris_akt, 1, 0)) {
      tetris_stein_loeschen(tetris_akt);
      tetris_akt.x++;
      tetris_stein_zeichnen(tetris_akt);
    }
    return;
  }
  // Mitte = drehen
  int neue_rot = (tetris_akt.rot + 1) % 4;
  if (!tetris_kollision(tetris_akt, 0, 0, neue_rot)) {
    tetris_stein_loeschen(tetris_akt);
    tetris_akt.rot = neue_rot;
    tetris_stein_zeichnen(tetris_akt);
  }
}
