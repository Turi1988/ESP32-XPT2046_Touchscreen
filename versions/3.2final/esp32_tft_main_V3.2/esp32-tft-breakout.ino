// ============================================================================
//  SPIEL: BREAKOUT (SPIEL_BREAKOUT) – kompakt fuer Flash
// ============================================================================

#define BO_COLS 10
#define BO_ROWS 5
#define BO_BW   28
#define BO_BH   10
#define BO_GAP   2
#define BO_PW   48
#define BO_PH    8
#define BO_R     3
#define BO_LIVES 3
#define BO_LVLS  5
#define BO_HS_N  6

#define BO_READY  1
#define BO_PLAY   0
#define BO_LEVEL  2
#define BO_OVER   3
#define BO_HS     4
#define BO_MENU   5

// Startgeschwindigkeit 0=Langsam 1=Normal 2=Schnell
static int bo_start_speed = 1;
static const float BO_SPEED_MUL[3] = { 0.7f, 1.0f, 1.4f };

#define BO_BG   tft.color565(8, 12, 28)
#define BO_PAD  tft.color565(220, 220, 240)
#define BO_BALL tft.color565(255, 240, 120)
#define BO_TX   tft.color565(200, 210, 230)
#define BO_HI   tft.color565(255, 255, 255)
#define BO_INFO tft.color565(20, 28, 45)

static const char* BO_HS_FILE = "/highscores/breakout.txt";

static const uint16_t bo_col[BO_ROWS] = {
  tft.color565(220, 50, 60), tft.color565(230, 120, 40),
  tft.color565(230, 200, 40), tft.color565(50, 190, 80),
  tft.color565(40, 140, 220)
};

uint8_t bo_br[BO_ROWS][BO_COLS];
int bo_score, bo_lives, bo_level, bo_phase, bo_left;
float bo_bx, bo_by, bo_vx, bo_vy, bo_px;
unsigned long bo_tick;

struct BoHS { int p; char d[16]; };
BoHS bo_hs[BO_HS_N];
int bo_hs_n;

static int bo_fx() {
  return (SCREEN_W - (BO_COLS * (BO_BW + BO_GAP) - BO_GAP)) / 2;
}
static int bo_fy() { return HEADER_HOEHE + 18; }
static int bo_py() { return SCREEN_H - 18; }

void breakout_hs_laden() {
  bo_hs_n = 0;
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  File f = SD.open(BO_HS_FILE, FILE_READ);
  if (!f) { sd_bus_freigeben(); return; }
  while (f.available() && bo_hs_n < BO_HS_N) {
    String z = f.readStringUntil('\n'); z.trim();
    int k = z.indexOf(',');
    if (k > 0) {
      bo_hs[bo_hs_n].p = z.substring(0, k).toInt();
      z.substring(k + 1).toCharArray(bo_hs[bo_hs_n].d, 16);
      bo_hs_n++;
    }
  }
  f.close(); sd_bus_freigeben();
}

void breakout_hs_speichern() {
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  if (!SD.exists("/highscores")) SD.mkdir("/highscores");
  File f = SD.open(BO_HS_FILE, FILE_WRITE);
  if (!f) { sd_bus_freigeben(); return; }
  for (int i = 0; i < bo_hs_n; i++) {
    f.print(bo_hs[i].p); f.print(','); f.println(bo_hs[i].d);
  }
  f.close(); sd_bus_freigeben();
}

void breakout_hs_eintragen(int p) {
  int pl = bo_hs_n;
  for (int i = 0; i < bo_hs_n; i++) if (p > bo_hs[i].p) { pl = i; break; }
  if (pl >= BO_HS_N) return;
  if (bo_hs_n < BO_HS_N) bo_hs_n++;
  for (int i = bo_hs_n - 1; i > pl; i--) bo_hs[i] = bo_hs[i - 1];
  bo_hs[pl].p = p;
  time_t t = time(nullptr);
  struct tm *lt = localtime(&t);
  if (lt) strftime(bo_hs[pl].d, 16, "%d.%m.%y %H:%M", lt);
  else bo_hs[pl].d[0] = 0;
  breakout_hs_speichern();
}

void breakout_level_laden(int lv) {
  bo_left = 0;
  for (int r = 0; r < BO_ROWS; r++) {
    for (int c = 0; c < BO_COLS; c++) {
      uint8_t v = 0;
      switch (lv) {
        case 1: v = (r < 3) ? 1 : 0; break;
        case 2: v = ((r + c) & 1) ? 1 : 0; if (r == 4) v = 1; break;
        case 3: v = (c >= 2 && c <= 7 && r < 4) ? 1 : 0;
                if (r == 1 && c >= 3 && c <= 6) v = 2; break;
        case 4: v = ((c & 1) == 0 || r == 4) ? 1 : 0;
                if (r < 2) v = 2; break;
        default: v = 1 + (r < 2 ? 1 : 0);
                 if (c == 0 || c == 9) v = 0; break;
      }
      bo_br[r][c] = v;
      if (v) bo_left++;
    }
  }
}

void breakout_info() {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, 16, BO_INFO);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(BO_TX, BO_INFO);
  char b[40];
  snprintf(b, sizeof(b), "P%d Lv%d L%d", bo_score, bo_level, bo_lives);
  tft.drawString(b, 6, HEADER_HOEHE + 4, 1);
  tft.setTextDatum(TR_DATUM);
  snprintf(b, sizeof(b), "HS%d", bo_hs_n ? bo_hs[0].p : 0);
  tft.drawString(b, SCREEN_W - 6, HEADER_HOEHE + 4, 1);
}

void breakout_brick(int r, int c) {
  int x = bo_fx() + c * (BO_BW + BO_GAP);
  int y = bo_fy() + r * (BO_BH + BO_GAP);
  uint8_t v = bo_br[r][c];
  if (!v) { tft.fillRect(x, y, BO_BW, BO_BH, BO_BG); return; }
  char pfad[72];
  snprintf(pfad, sizeof(pfad), "/texturen/spiele/breakout/stein_%d.bmp", r + 1);
  if (grafik_zeichnen(pfad, x + BO_BW/2, y + BO_BH/2, BO_BW, BO_BH)) {
    if (v >= 2) tft.drawRect(x, y, BO_BW, BO_BH, BO_HI);
    return;
  }
  tft.fillRect(x, y, BO_BW, BO_BH, bo_col[r]);
  if (v >= 2) tft.drawRect(x, y, BO_BW, BO_BH, BO_HI);
}

void breakout_bricks() {
  for (int r = 0; r < BO_ROWS; r++)
    for (int c = 0; c < BO_COLS; c++) breakout_brick(r, c);
}

void breakout_paddle(bool clr) {
  int x = (int)bo_px, y = bo_py();
  if (clr) tft.fillRect(x - 1, y - 1, BO_PW + 2, BO_PH + 2, BO_BG);
  else {
    if (grafik_zeichnen("/texturen/spiele/breakout/paddel.bmp", x + BO_PW/2, y + BO_PH/2, BO_PW, BO_PH)) return;
    tft.fillRoundRect(x, y, BO_PW, BO_PH, 3, BO_PAD);
    tft.drawRoundRect(x, y, BO_PW, BO_PH, 3, BO_HI);
  }
}

void breakout_ball(bool clr) {
  int x = (int)bo_bx, y = (int)bo_by;
  if (clr) tft.fillCircle(x, y, BO_R + 1, BO_BG);
  else if (!grafik_zeichnen("/texturen/spiele/breakout/ball.bmp", x, y, 2*BO_R+1, 2*BO_R+1))
    tft.fillCircle(x, y, BO_R, BO_BALL);
}

void breakout_ball_reset() {
  bo_px = (SCREEN_W - BO_PW) / 2.0f;
  bo_bx = bo_px + BO_PW / 2.0f;
  bo_by = bo_py() - BO_R - 2;
  float sp = (1.5f + (bo_level - 1) * 0.22f) * BO_SPEED_MUL[bo_start_speed];
  if (sp > 3.0f) sp = 3.0f;
  bo_vx = (random(0, 2) ? -1.0f : 1.0f) * sp * 0.7f;
  bo_vy = -sp;
}

void breakout_msg(const char* t1, const char* t2) {
  int bx = SCREEN_W / 2 - 80, by = SCREEN_H / 2 - 24;
  tft.fillRoundRect(bx, by, 160, 48, 6, BO_INFO);
  tft.drawRoundRect(bx, by, 160, 48, 6, BO_HI);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(BO_HI, BO_INFO);
  tft.drawString(t1, SCREEN_W / 2, by + 16, 2);
  if (t2) { tft.setTextColor(BO_TX, BO_INFO); tft.drawString(t2, SCREEN_W / 2, by + 34, 1); }
}

void breakout_feld() {
  tft.fillScreen(BO_BG);
  header_zeichnen();
  breakout_info();
  breakout_bricks();
  breakout_paddle(false);
  breakout_ball(false);
}

void breakout_hs_zeichnen() {
  tft.fillScreen(BO_BG);
  header_zeichnen();
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(BO_HI, BO_BG);
  tft.drawString("HIGHSCORES", SCREEN_W / 2, HEADER_HOEHE + 12, 2);
  tft.setTextDatum(TL_DATUM);
  int y = HEADER_HOEHE + 36;
  if (!bo_hs_n) {
    tft.setTextColor(BO_TX, BO_BG);
    tft.drawString("Keine Eintraege", 16, y, 1);
  } else {
    for (int i = 0; i < bo_hs_n; i++) {
      char line[36];
      snprintf(line, sizeof(line), "%d. %5d  %s", i + 1, bo_hs[i].p, bo_hs[i].d);
      tft.setTextColor(BO_TX, BO_BG);
      tft.drawString(line, 16, y, 1);
      y += 16;
    }
  }
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Tippen = Neu", SCREEN_W / 2, SCREEN_H - 14, 1);
}

void breakout_menu_zeichnen() {
  tft.fillScreen(BO_BG);
  header_zeichnen();
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(BO_HI, BO_BG);
  tft.drawString("BREAKOUT", SCREEN_W / 2, HEADER_HOEHE + 28, 4);

  tft.setTextColor(BO_TX, BO_BG);
  tft.drawString("Geschwindigkeit", SCREEN_W / 2, HEADER_HOEHE + 70, 1);
  static const char* sn[] = { "Langsam", "Normal", "Schnell" };
  int bw = 80, bh = 28, gap = 8;
  int x0 = (SCREEN_W - (3 * bw + 2 * gap)) / 2;
  int y = HEADER_HOEHE + 88;
  for (int i = 0; i < 3; i++) {
    uint16_t bg = (i == bo_start_speed) ? tft.color565(60, 120, 80) : BO_INFO;
    tft.fillRoundRect(x0 + i * (bw + gap), y, bw, bh, 6, bg);
    tft.setTextColor(BO_HI, bg);
    tft.drawString(sn[i], x0 + i * (bw + gap) + bw / 2, y + bh / 2, 1);
  }

  int sx = SCREEN_W / 2 - 60, sy = HEADER_HOEHE + 140;
  tft.fillRoundRect(sx, sy, 120, 36, 8, tft.color565(50, 100, 160));
  tft.setTextColor(BO_HI, tft.color565(50, 100, 160));
  tft.drawString("Start", SCREEN_W / 2, sy + 18, 2);

  tft.setTextColor(tft.color565(140, 150, 160), BO_BG);
  tft.drawString("Home = zurueck", SCREEN_W / 2, SCREEN_H - 14, 1);
}

void breakout_spiel_neu() {
  bo_score = 0; bo_lives = BO_LIVES; bo_level = 1; bo_phase = BO_READY;
  breakout_hs_laden();
  breakout_level_laden(1);
  breakout_ball_reset();
  breakout_feld();
  breakout_msg("BREAKOUT", "Tippen = Start");
}

void breakout_spiel_starten() {
  bo_phase = BO_MENU;
  breakout_hs_laden();
  breakout_menu_zeichnen();
}

void breakout_spiel_verlassen() {}

void breakout_next_level() {
  if (bo_level >= BO_LVLS) {
    bo_score += 500;
    breakout_hs_eintragen(bo_score);
    bo_phase = BO_OVER;
    breakout_feld();
    char b[20]; snprintf(b, sizeof(b), "Score %d", bo_score);
    breakout_msg("GEWONNEN!", b);
    return;
  }
  bo_level++; bo_score += 100;
  breakout_level_laden(bo_level);
  breakout_ball_reset();
  bo_phase = BO_LEVEL;
  breakout_feld();
  char b[16]; snprintf(b, sizeof(b), "Level %d", bo_level);
  breakout_msg(b, "Tippen = Start");
}

void breakout_leben_weg() {
  bo_lives--;
  if (bo_lives <= 0) {
    breakout_hs_eintragen(bo_score);
    bo_phase = BO_OVER;
    breakout_feld();
    char b[20]; snprintf(b, sizeof(b), "Score %d", bo_score);
    breakout_msg("GAME OVER", b);
    led_fx_fail();
    return;
  }
  breakout_ball_reset();
  bo_phase = BO_READY;
  breakout_feld();
  char b[16]; snprintf(b, sizeof(b), "Leben %d", bo_lives);
  breakout_msg("Bereit", b);
  led_fx_flash(220, 120, 20, 350);
}

static bool bo_hit_brick() {
  int fx = bo_fx(), fy = bo_fy();
  int bx = (int)bo_bx, by = (int)bo_by;
  for (int r = 0; r < BO_ROWS; r++) {
    for (int c = 0; c < BO_COLS; c++) {
      if (!bo_br[r][c]) continue;
      int x = fx + c * (BO_BW + BO_GAP);
      int y = fy + r * (BO_BH + BO_GAP);
      int nx = constrain(bx, x, x + BO_BW);
      int ny = constrain(by, y, y + BO_BH);
      int dx = bx - nx, dy = by - ny;
      if (dx * dx + dy * dy > BO_R * BO_R) continue;
      bo_br[r][c]--;
      if (!bo_br[r][c]) {
        bo_left--;
        bo_score += 10 * bo_level;
        led_fx_flash(80, 160, 255, 200);
      } else {
        bo_score += 5;
        led_fx_flash(40, 80, 160, 120);
      }
      breakout_brick(r, c);
      breakout_info();
      int ol = (bx + BO_R) - x, orr = (x + BO_BW) - (bx - BO_R);
      int ot = (by + BO_R) - y, ob = (y + BO_BH) - (by - BO_R);
      if (min(ol, orr) < min(ot, ob)) bo_vx = -bo_vx; else bo_vy = -bo_vy;
      bo_bx += bo_vx; bo_by += bo_vy;
      return true;
    }
  }
  return false;
}

void breakout_tick_ausfuehren() {
  if (bo_phase != BO_PLAY) return;
  unsigned long n = millis();
  if (n - bo_tick < 16) return;
  bo_tick = n;

  breakout_ball(true);
  bo_bx += bo_vx; bo_by += bo_vy;

  if (bo_bx - BO_R < 2) { bo_bx = BO_R + 2; bo_vx = fabsf(bo_vx); }
  else if (bo_bx + BO_R > SCREEN_W - 2) { bo_bx = SCREEN_W - 2 - BO_R; bo_vx = -fabsf(bo_vx); }
  int top = HEADER_HOEHE + 18;
  if (bo_by - BO_R < top) { bo_by = top + BO_R; bo_vy = fabsf(bo_vy); }

  bo_hit_brick();
  if (bo_left <= 0) { breakout_next_level(); return; }

  int py = bo_py(), px = (int)bo_px;
  if (bo_by + BO_R >= py && bo_by - BO_R <= py + BO_PH &&
      bo_bx + BO_R >= px && bo_bx - BO_R <= px + BO_PW && bo_vy > 0) {
    bo_by = py - BO_R - 1;
    bo_vy = -fabsf(bo_vy);
    float rel = (bo_bx - px) / (float)BO_PW;
    float sp = sqrtf(bo_vx * bo_vx + bo_vy * bo_vy);
    bo_vx = (rel - 0.5f) * 2.4f * sp;
    if (fabsf(bo_vy) < 1.2f) bo_vy = -1.2f;
  }

  if (bo_by - BO_R > SCREEN_H) { breakout_leben_weg(); return; }
  breakout_ball(false);
}

void breakout_touch_halten() {
  if (bo_phase == BO_PLAY) {
    float nx = (float)touch_x - BO_PW / 2.0f;
    if (nx < 2) nx = 2;
    if (nx > SCREEN_W - BO_PW - 2) nx = SCREEN_W - BO_PW - 2;
    if ((int)nx != (int)bo_px) {
      breakout_paddle(true);
      bo_px = nx;
      breakout_paddle(false);
    } else bo_px = nx;
    return;
  }
  if (!touch_wurde_losgelassen) return;
  touch_wurde_losgelassen = false;

  if (bo_phase == BO_MENU) {
    int bw = 80, bh = 28, gap = 8;
    int x0 = (SCREEN_W - (3 * bw + 2 * gap)) / 2;
    int y = HEADER_HOEHE + 88;
    for (int i = 0; i < 3; i++) {
      int bx = x0 + i * (bw + gap);
      if (touch_x >= bx && touch_x <= bx + bw && touch_y >= y && touch_y <= y + bh) {
        bo_start_speed = i;
        breakout_menu_zeichnen();
        return;
      }
    }
    int sx = SCREEN_W / 2 - 60, sy = HEADER_HOEHE + 140;
    if (touch_x >= sx && touch_x <= sx + 120 && touch_y >= sy && touch_y <= sy + 36) {
      breakout_spiel_neu();
    }
    return;
  }

  if (bo_phase == BO_OVER) { bo_phase = BO_HS; breakout_hs_zeichnen(); return; }
  if (bo_phase == BO_HS) { bo_phase = BO_MENU; breakout_menu_zeichnen(); return; }
  if (bo_phase == BO_READY || bo_phase == BO_LEVEL) {
    bo_phase = BO_PLAY;
    breakout_feld();
    bo_tick = millis();
  }
}

void breakout_touch_behandeln() { breakout_touch_halten(); }
