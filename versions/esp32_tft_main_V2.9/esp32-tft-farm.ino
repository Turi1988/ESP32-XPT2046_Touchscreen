// ============================================================================
//  SPIEL: TURINO  (spiel_aktiv == SPIEL_TURINO)
//  Datei: esp32-tft-farm.ino
//  Draufsicht-Hof im Stil von Harvest Moon, Welt groesser als der Bildschirm.
//
//  Display 320x240, Kachel 32x32, sichtbar 10 x 5 Kacheln unter der Statusleiste.
//  Home-Button bleibt der normale Kopfleisten-Home (kein Sonderfall).
//  Ein Finger: Steuerkreuz oder Tippen auf die Karte (ein Tipp = ein Schritt),
//  dann OK fuer das Werkzeug / Gebaeude in Blickrichtung.
//
//  Sprites (optional, SD): /sprites/turino/<name>.raw
//    4 Bytes Header uint16 LE Breite, uint16 LE Hoehe, dann RGB565 LE
//    zeilenweise, 32x32 = 2052 Bytes. Magenta 0xF81F = transparent.
//    Fehlt die Datei, zeichnet das Spiel eine Ersatzgrafik.
//  Speicherstand: /turino/save.txt  (Autosave, Schlafen, Home)
//
//  ---------- Balance (V2.7) ----------
//  Start: 500 G, 6 Ruebensamen, Hacke 1, Kanne 1 (10 Wasser), Haus 1,
//         Energie 80, Tag 1 um 06:00.
//  Uhr: +8 Spielminuten pro echter Sekunde. 06:00-24:00 ~ 2:15 min.
//       Ab 18:00 Abenddaemmerung, ab 22:00 mehr Energiekosten,
//       um 24:00 Zusammenbruch (halbe Energie, -10% Geld).
//  Energie: Hacke 2, Giessen 1, Saeen 1, Ernten 2, Gras sicheln 1, Laufen 0.
//  Reichweite: Hacke = Hackenstufe, Kanne = Kannenstufe (1/2/3 Felder
//  geradeaus). Sichel und Samen immer 1 Feld.
//  Kanne: Stufe 1 = 10 Wasser, 2 = 20 (1000 G), 3 = 30 (4000 G). Brunnen fuellt.
//  Hacke: Stufe 2 = 800 G, Stufe 3 = 2500 G.
//  Haus: Stufe 1 Energie 80 / Stapel 20
//        Stufe 2 3000 G, Energie 100 / Stapel 40
//        Stufe 3 10000 G, Energie 130 / Stapel 99
//  Wachstum (gegossene Naechte): Ruebe 2, Kartoffel 3, Weizen 3,
//        Erdbeere 4, Mais 4, Kuerbis 5. Ohne Wasser kein Wachstum.
//  Kauf Samen:  Rb 15, Ka 20, Wz 30, Eb 50, Ma 40, Ku 80. Futter 20.
//  Verkauf:     Rb 40, Ka 70, Wz 90, Eb 180, Ma 140, Ku 260.
//               Milch 150 (Kuh, jeden gefuetterten Tag),
//               Wolle 280 (Schaf, alle 2 gefuetterten Tage).
//  Tiere: Kuh 2000 G, Schaf 1500 G, je max. 2. Kein Huhn / keine Eier.
//  Gras sicheln -> 1 Futter, Gras wird zu Erde (endlich).
// ============================================================================

#define TU_W            22
#define TU_H            16
#define TU_TILE         32
#define TU_VIEW_C       10
#define TU_VIEW_R       5
#define TU_WELT_Y       HEADER_HOEHE
#define TU_WELT_H       (TU_VIEW_R * TU_TILE)
#define TU_INFO_Y       (HEADER_HOEHE + TU_WELT_H)
#define TU_CTRL_Y       (TU_INFO_Y + 22)
#define TU_MAG          0xF81F
#define TU_CACHE_N      18
#define TU_MIN_PRO_SEK  8

#define TU_G_GRAS       0
#define TU_G_ERDE       1
#define TU_G_PFLUG      2
#define TU_G_NASS       3
#define TU_G_WASSER     4
#define TU_G_WEG        5

#define TU_O_BAUM       1
#define TU_O_FELS       2
#define TU_O_ZAUN       3
#define TU_O_BRUNNEN    4
#define TU_O_KISTE      5
#define TU_O_HAUS       6
#define TU_O_STALL      7
#define TU_O_SHOP       8
#define TU_O_BLUME      9

#define TU_TOOL_HACKE   0
#define TU_TOOL_KANNE   1
#define TU_TOOL_SICHEL  2
#define TU_TOOL_SAAT    3

#define TU_SCR_WELT     0
#define TU_SCR_INV      1
#define TU_SCR_SHOP     2
#define TU_SCR_SELL     3
#define TU_SCR_STALL    4
#define TU_SCR_DLG      5

#define TU_DLG_SCHLAF   1
#define TU_DLG_KAUF     2
#define TU_DLG_NEU      3

#define TU_B_L          1
#define TU_B_R          2
#define TU_B_U          3
#define TU_B_D          4
#define TU_B_OK         5
#define TU_B_TOOL       6
#define TU_B_BAG        7
#define TU_B_CLOSE      8
#define TU_B_YES        9
#define TU_B_NO         10
#define TU_B_PAGE       11
#define TU_B_SELL       12
#define TU_B_FEED       13
#define TU_B_PICK       14
#define TU_B_NEW        15
#define TU_B_UP         16
#define TU_B_DN         17

struct TuTile {
  uint8_t g;
  uint8_t crop;
  uint8_t grow;
  uint8_t flags; // bit0 = heute gegossen
  uint8_t obj;
};

struct TuTier {
  uint8_t art;   // 0 leer, 1 Kuh, 2 Schaf
  uint8_t gef;
  uint8_t prod;
  uint8_t extra;
  int8_t x, y;
};

struct TuBtn {
  int16_t x, y, w, h, id;
};

struct TuRow {
  int8_t kind; // 0 Hacke, 1 Kanne, 2 Sichel, 3 Item
  int8_t id;
};

struct TuCacheE {
  char name[16];
  uint16_t* px;
  uint16_t frame;
  uint8_t flags; // bit0 belegt, bit1 geladen
};

static const uint8_t TU_TAGE[7] = { 0, 2, 3, 3, 4, 4, 5 };
static const uint16_t TU_KAUF[16] = {
  0, 15, 20, 30, 50, 40, 80, 0, 0, 0, 0, 0, 0, 0, 0, 20
};
static const uint16_t TU_VERK[16] = {
  0, 0, 0, 0, 0, 0, 0, 40, 70, 90, 180, 140, 260, 150, 280, 0
};
static const char* const TU_INAME[16] = {
  "", "Ruebensamen", "Kartoffelsamen", "Weizensamen", "Erdbeersamen", "Maissamen", "Kuerbissamen",
  "Rueben", "Kartoffeln", "Weizen", "Erdbeeren", "Mais", "Kuerbis",
  "Milch", "Wolle", "Futter"
};
static const char* const TU_IDESC[16] = {
  "",
  "Auf gepfluegten Boden saeen.",
  "Auf gepfluegten Boden saeen.",
  "Auf gepfluegten Boden saeen.",
  "Auf gepfluegten Boden saeen.",
  "Auf gepfluegten Boden saeen.",
  "Auf gepfluegten Boden saeen.",
  "Ernte. Kiste oder Laden.",
  "Ernte. Kiste oder Laden.",
  "Ernte. Kiste oder Laden.",
  "Ernte. Kiste oder Laden.",
  "Ernte. Kiste oder Laden.",
  "Ernte. Kiste oder Laden.",
  "Von der Kuh, taeglich.",
  "Vom Schaf, alle 2 Tage.",
  "Fuerttert Kuh und Schaf."
};
static const char* const TU_KURZ[7] = { "", "Rb", "Ka", "Wz", "Eb", "Ma", "Ku" };
static const int TU_SHOP_WAREN[] = { 1, 2, 3, 4, 5, 6, 15 };
static const int TU_SHOP_AUSBAU[] = { 100, 101, 102, 103, 104 };
static const int8_t TU_TIER_XY[4][2] = { { 18, 12 }, { 19, 12 }, { 18, 13 }, { 19, 13 } };

static TuTile tu_map[TU_H][TU_W];
static TuTier tu_tiere[4];
static uint8_t tu_inv[16];
static int tu_geld = 500;
static int tu_tag = 1;
static int tu_minute = 6 * 60;
static int tu_energie = 80;
static int tu_haus = 1;
static int tu_hacke = 1;
static int tu_kanne_lv = 1;
static int tu_wasser = 10;
static int tu_px = 9;
static int tu_py = 10;
static int tu_dir = 0;
static int tu_tool = 0;
static int tu_saat = 1;
static int tu_scr = TU_SCR_WELT;
static int tu_zurueck = TU_SCR_WELT;
static int tu_dlg_art = 0;
static int tu_dlg_id = 0;
static int tu_shop_seite = 0;
static int tu_verk_zurueck = TU_SCR_WELT;
static int tu_scroll = 0;
static int tu_sel = 0;
static int tu_frame_anim = 0;
static bool tu_laeuft = false;
static bool tu_dirty = false;
static unsigned long tu_sek = 0;
static unsigned long tu_anim_ms = 0;
static unsigned long tu_save_ms = 0;
static unsigned long tu_hinweis_bis = 0;
static char tu_hinweis[48];
static char tu_l1[48];
static char tu_l2[48];
static TuRow tu_rows[20];
static int tu_row_n = 0;
static TuBtn tu_btns[24];
static int tu_btn_n = 0;
static uint16_t tu_comp[32 * 32];
static uint16_t* tu_pxmem = nullptr;
static TuCacheE tu_ce[TU_CACHE_N];
static uint16_t tu_frame_id = 1;

static bool tu_speichern();

static uint16_t tu_c(int r, int g, int b) { return tft.color565(r, g, b); }

static int tu_emax() {
  if (tu_haus >= 3) return 130;
  if (tu_haus == 2) return 100;
  return 80;
}
static int tu_stapel() {
  if (tu_haus >= 3) return 99;
  if (tu_haus == 2) return 40;
  return 20;
}
static int tu_kanne_max() {
  if (tu_kanne_lv >= 3) return 30;
  if (tu_kanne_lv == 2) return 20;
  return 10;
}
static bool tu_im(int x, int y) {
  return x >= 0 && y >= 0 && x < TU_W && y < TU_H;
}
static bool tu_obj_solid(uint8_t o) {
  return o == TU_O_BAUM || o == TU_O_FELS || o == TU_O_ZAUN || o == TU_O_BRUNNEN ||
         o == TU_O_KISTE || o == TU_O_HAUS || o == TU_O_STALL || o == TU_O_SHOP;
}
static int tu_tier_an(int x, int y) {
  for (int i = 0; i < 4; i++) {
    if (tu_tiere[i].art && tu_tiere[i].x == x && tu_tiere[i].y == y) return i;
  }
  return -1;
}
static int tu_tier_zahl(int art) {
  int n = 0;
  for (int i = 0; i < 4; i++) if (tu_tiere[i].art == art) n++;
  return n;
}
static bool tu_begehbar(int x, int y) {
  if (!tu_im(x, y)) return false;
  TuTile& t = tu_map[y][x];
  if (t.g == TU_G_WASSER) return false;
  if (tu_obj_solid(t.obj)) return false;
  if (tu_tier_an(x, y) >= 0) return false;
  return true;
}
static void tu_hinweis_setzen(const char* s) {
  strncpy(tu_hinweis, s ? s : "", sizeof(tu_hinweis) - 1);
  tu_hinweis[sizeof(tu_hinweis) - 1] = 0;
  tu_hinweis_bis = millis() + 3200;
}
static bool tu_hinweis_an() {
  return tu_hinweis_bis && millis() < tu_hinweis_bis && tu_hinweis[0];
}
static void tu_btn_reset() { tu_btn_n = 0; }
static void tu_btn_add(int x, int y, int w, int h, int id) {
  if (tu_btn_n >= 24) return;
  TuBtn& b = tu_btns[tu_btn_n++];
  b.x = (int16_t)x; b.y = (int16_t)y; b.w = (int16_t)w; b.h = (int16_t)h; b.id = (int16_t)id;
}
static int tu_btn_hit() {
  for (int i = 0; i < tu_btn_n; i++) {
    TuBtn& b = tu_btns[i];
    if (touch_x >= b.x && touch_x < b.x + b.w && touch_y >= b.y && touch_y < b.y + b.h) return b.id;
  }
  return -1;
}
static void tu_knopf(int x, int y, int w, int h, const char* txt, int id, bool an) {
  uint16_t bg = an ? tu_c(78, 128, 74) : tu_c(42, 64, 50);
  uint16_t bd = an ? tu_c(230, 210, 120) : tu_c(150, 180, 140);
  tft.fillRoundRect(x, y, w, h, 4, bg);
  tft.drawRoundRect(x, y, w, h, 4, bd);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(tu_c(245, 248, 240), bg);
  tft.drawString(txt, x + w / 2, y + h / 2 + 1, 1);
  tu_btn_add(x, y, w, h, id);
}
static int tu_cam_x() {
  int c = tu_px - 4;
  if (c < 0) c = 0;
  if (c > TU_W - TU_VIEW_C) c = TU_W - TU_VIEW_C;
  return c;
}
static int tu_cam_y() {
  int c = tu_py - 2;
  if (c < 0) c = 0;
  if (c > TU_H - TU_VIEW_R) c = TU_H - TU_VIEW_R;
  return c;
}
static void tu_dir_delta(int d, int* dx, int* dy) {
  *dx = 0; *dy = 0;
  if (d == 0) *dy = -1;
  else if (d == 1) *dx = 1;
  else if (d == 2) *dy = 1;
  else *dx = -1;
}
static int tu_stufe_vis(int crop, int grow) {
  if (crop < 1 || crop > 6) return 0;
  int need = TU_TAGE[crop];
  if (need < 1) need = 1;
  if (grow <= 0) return 0;
  if (grow >= need) return 3;
  if (grow * 2 < need) return 1;
  return 2;
}
static bool tu_energie_zahlen(int kosten) {
  if (kosten <= 0) return true;
  if (tu_minute >= 22 * 60) kosten += 1;
  if (tu_energie < kosten) {
    tu_hinweis_setzen("Zu muede. Schlaf im Haus.");
    led_fx_fail();
    return false;
  }
  tu_energie -= kosten;
  return true;
}

// ----------------------------------------------------------------------------
//  Welt
// ----------------------------------------------------------------------------
static void tu_set_g(int x, int y, uint8_t g) {
  if (tu_im(x, y)) tu_map[y][x].g = g;
}
static void tu_set_o(int x, int y, uint8_t o) {
  if (tu_im(x, y)) tu_map[y][x].obj = o;
}

static void tu_welt_erzeugen() {
  memset(tu_map, 0, sizeof(tu_map));
  for (int y = 0; y < TU_H; y++) {
    for (int x = 0; x < TU_W; x++) {
      tu_map[y][x].g = TU_G_GRAS;
      if (x == 0 || y == 0 || x == TU_W - 1 || y == TU_H - 1) tu_map[y][x].obj = TU_O_BAUM;
    }
  }
  for (int y = 12; y <= 14; y++) {
    for (int x = 1; x <= 3; x++) {
      tu_map[y][x].g = TU_G_WASSER;
      tu_map[y][x].obj = 0;
    }
  }
  for (int x = 3; x <= 11; x++) { tu_set_o(x, 2, TU_O_ZAUN); tu_set_o(x, 7, TU_O_ZAUN); }
  for (int y = 2; y <= 7; y++) { tu_set_o(3, y, TU_O_ZAUN); tu_set_o(11, y, TU_O_ZAUN); }
  tu_set_o(7, 7, 0);
  for (int x = 2; x <= 19; x++) tu_set_g(x, 9, TU_G_WEG);
  for (int y = 8; y <= 13; y++) tu_set_g(11, y, TU_G_WEG);
  tu_set_o(8, 8, TU_O_BRUNNEN);
  tu_set_o(5, 8, TU_O_KISTE);
  tu_set_o(3, 11, TU_O_HAUS);
  tu_set_o(16, 11, TU_O_STALL);
  tu_set_o(18, 4, TU_O_SHOP);
  tu_set_o(14, 3, TU_O_FELS);
  tu_set_o(15, 6, TU_O_FELS);
  tu_set_o(13, 8, TU_O_BLUME);
  tu_set_o(4, 10, TU_O_BLUME);
  tu_set_o(2, 5, TU_O_BAUM);
  tu_set_o(19, 8, TU_O_BAUM);
  tu_set_o(17, 3, TU_O_BAUM);
  tu_set_o(20, 12, TU_O_BAUM);
}

static void tu_neues_spiel() {
  memset(tu_inv, 0, sizeof(tu_inv));
  memset(tu_tiere, 0, sizeof(tu_tiere));
  tu_welt_erzeugen();
  tu_geld = 500;
  tu_tag = 1;
  tu_minute = 6 * 60;
  tu_haus = 1;
  tu_hacke = 1;
  tu_kanne_lv = 1;
  tu_wasser = tu_kanne_max();
  tu_energie = tu_emax();
  tu_px = 9;
  tu_py = 10;
  tu_dir = 0;
  tu_tool = TU_TOOL_HACKE;
  tu_saat = 1;
  tu_inv[1] = 6;
  tu_scr = TU_SCR_WELT;
  tu_shop_seite = 0;
  tu_scroll = 0;
  tu_sel = 0;
  tu_frame_anim = 0;
  tu_dirty = true;
  tu_hinweis_setzen("Willkommen in Turino!");
}

// ----------------------------------------------------------------------------
//  Sprites
// ----------------------------------------------------------------------------
static void tu_cache_init() {
  if (tu_pxmem) return;
  tu_pxmem = (uint16_t*)malloc(sizeof(uint16_t) * 1024 * TU_CACHE_N);
  if (!tu_pxmem) {
    Serial.println("Turino: Sprite-Cache nicht genug RAM");
    return;
  }
  for (int i = 0; i < TU_CACHE_N; i++) {
    tu_ce[i].px = tu_pxmem + i * 1024;
    tu_ce[i].name[0] = 0;
    tu_ce[i].flags = 0;
    tu_ce[i].frame = 0;
  }
}

// 1 = ok, 0 = fehlt, -1 = keine SD
static int tu_sprite_lesen(const char* name, uint16_t* dst) {
  if (!sd_stand.mount_ok) return -1;
  char pfad[40];
  snprintf(pfad, sizeof(pfad), "/sprites/turino/%s.raw", name);
  sd_bus_sichern();
  File f = SD.open(pfad, FILE_READ);
  if (!f) { sd_bus_freigeben(); return 0; }
  uint8_t hdr[4];
  if ((int)f.read(hdr, 4) != 4) { f.close(); sd_bus_freigeben(); return 0; }
  uint16_t w = (uint16_t)(hdr[0] | (hdr[1] << 8));
  uint16_t h = (uint16_t)(hdr[2] | (hdr[3] << 8));
  if (w != 32 || h != 32) { f.close(); sd_bus_freigeben(); return 0; }
  int n = (int)f.read((uint8_t*)dst, 2048);
  f.close();
  sd_bus_freigeben();
  return n == 2048 ? 1 : 0;
}

static uint16_t* tu_sprite(const char* name) {
  if (!name || !name[0] || !tu_pxmem) return nullptr;
  for (int i = 0; i < TU_CACHE_N; i++) {
    if ((tu_ce[i].flags & 1) && strcmp(tu_ce[i].name, name) == 0) {
      tu_ce[i].frame = tu_frame_id;
      if (tu_ce[i].flags & 2) return tu_ce[i].px;
      return nullptr;
    }
  }
  int slot = -1;
  for (int i = 0; i < TU_CACHE_N; i++) {
    if (!(tu_ce[i].flags & 1)) { slot = i; break; }
  }
  if (slot < 0) {
    uint16_t alt = 0xFFFF;
    for (int i = 0; i < TU_CACHE_N; i++) {
      if (tu_ce[i].frame != tu_frame_id && (slot < 0 || tu_ce[i].frame < alt)) {
        alt = tu_ce[i].frame;
        slot = i;
      }
    }
  }
  if (slot < 0) return nullptr;
  int rc = tu_sprite_lesen(name, tu_ce[slot].px);
  if (rc < 0) return nullptr;
  strncpy(tu_ce[slot].name, name, 15);
  tu_ce[slot].name[15] = 0;
  tu_ce[slot].frame = tu_frame_id;
  tu_ce[slot].flags = (rc == 1) ? 3 : 1;
  return (rc == 1) ? tu_ce[slot].px : nullptr;
}

static void tu_pix(int x, int y, uint16_t c) {
  if ((unsigned)x < 32u && (unsigned)y < 32u) tu_comp[y * 32 + x] = c;
}
static void tu_rect(int x, int y, int w, int h, uint16_t c) {
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) tu_pix(x + i, y + j, c);
}
static void tu_fillc(uint16_t c) {
  for (int i = 0; i < 1024; i++) tu_comp[i] = c;
}
static void tu_ellipse(int cx, int cy, int rx, int ry, uint16_t c) {
  if (rx < 1 || ry < 1) return;
  int rx2 = rx * rx;
  int ry2 = ry * ry;
  for (int y = -ry; y <= ry; y++) {
    for (int x = -rx; x <= rx; x++) {
      if (x * x * ry2 + y * y * rx2 <= rx2 * ry2) tu_pix(cx + x, cy + y, c);
    }
  }
}
static void tu_comp_key(const uint16_t* sp) {
  for (int i = 0; i < 1024; i++) if (sp[i] != TU_MAG) tu_comp[i] = sp[i];
}
static void tu_abend() {
  int m = tu_minute - 18 * 60;
  if (m <= 0) return;
  if (m > 360) m = 360;
  int keep = 100 - (m * 48) / 360;
  for (int i = 0; i < 1024; i++) {
    uint16_t c = tu_comp[i];
    int r = ((c >> 11) & 31) * keep / 100;
    int g = ((c >> 5) & 63) * keep / 100;
    int b = (c & 31) * keep / 100;
    tu_comp[i] = (uint16_t)((r << 11) | (g << 5) | b);
  }
}

static void tu_fallback_boden(uint8_t g) {
  uint16_t base, a, b;
  if (g == TU_G_ERDE) { base = tu_c(148, 102, 60); a = tu_c(120, 78, 42); b = tu_c(170, 124, 78); }
  else if (g == TU_G_PFLUG) { base = tu_c(132, 88, 48); a = tu_c(86, 54, 30); b = tu_c(156, 108, 64); }
  else if (g == TU_G_NASS) { base = tu_c(78, 62, 40); a = tu_c(48, 70, 90); b = tu_c(96, 78, 52); }
  else if (g == TU_G_WASSER) { base = tu_c(52, 120, 190); a = tu_c(30, 80, 150); b = tu_c(150, 200, 230); }
  else if (g == TU_G_WEG) { base = tu_c(168, 148, 96); a = tu_c(130, 112, 70); b = tu_c(196, 176, 124); }
  else { base = tu_c(70, 150, 62); a = tu_c(46, 112, 48); b = tu_c(120, 186, 84); }
  tu_fillc(base);
  for (int y = 0; y < 32; y++) {
    for (int x = 0; x < 32; x++) {
      uint8_t h = (uint8_t)(x * 13 + y * 29 + x * y);
      if (g == TU_G_PFLUG || g == TU_G_NASS) {
        if ((y % 6) == 2) tu_pix(x, y, a);
      } else if ((h & 15) == 0) tu_pix(x, y, a);
      else if ((h & 15) == 1) tu_pix(x, y, b);
      if (g == TU_G_WASSER && ((x + y * 2) % 9) == 0) tu_pix(x, y, b);
    }
  }
  uint16_t kante = tu_c(20, 30, 20);
  for (int i = 0; i < 32; i++) { tu_pix(i, 31, kante); tu_pix(31, i, kante); }
}

static void tu_fallback_crop(int crop, int st) {
  uint16_t leaf = tu_c(54, 140, 48);
  uint16_t leaf2 = tu_c(90, 170, 60);
  uint16_t fruit = tu_c(220, 180, 40);
  if (crop == 1) fruit = tu_c(230, 220, 200);
  else if (crop == 2) fruit = tu_c(170, 120, 60);
  else if (crop == 3) fruit = tu_c(214, 180, 60);
  else if (crop == 4) fruit = tu_c(210, 40, 50);
  else if (crop == 5) fruit = tu_c(230, 200, 50);
  else fruit = tu_c(220, 110, 30);
  if (st <= 0) {
    tu_pix(15, 18, tu_c(90, 60, 30));
    tu_pix(16, 18, tu_c(90, 60, 30));
    tu_pix(15, 19, tu_c(70, 46, 24));
    return;
  }
  if (st == 1) {
    tu_rect(15, 16, 2, 8, leaf);
    tu_pix(14, 16, leaf2);
    tu_pix(17, 17, leaf2);
    return;
  }
  tu_ellipse(16, 18, 6, 5, leaf);
  tu_ellipse(16, 17, 3, 2, leaf2);
  if (st >= 3) {
    if (crop == 3) { tu_rect(14, 8, 2, 14, fruit); tu_rect(17, 10, 2, 12, fruit); }
    else if (crop == 5) { tu_rect(15, 8, 3, 14, leaf); tu_rect(12, 14, 3, 5, fruit); tu_rect(18, 12, 3, 5, fruit); }
    else if (crop == 6) tu_ellipse(16, 20, 7, 5, fruit);
    else if (crop == 1) tu_ellipse(16, 22, 4, 3, fruit);
    else { tu_pix(13, 16, fruit); tu_pix(18, 18, fruit); tu_pix(15, 14, fruit); tu_pix(16, 20, fruit); }
  }
}

static void tu_fallback_obj(uint8_t obj) {
  if (obj == TU_O_BAUM) {
    tu_rect(14, 18, 4, 10, tu_c(110, 72, 40));
    tu_ellipse(16, 13, 9, 8, tu_c(40, 120, 48));
    tu_ellipse(13, 12, 4, 3, tu_c(80, 160, 70));
  } else if (obj == TU_O_FELS) {
    tu_ellipse(16, 18, 10, 7, tu_c(140, 144, 148));
    tu_ellipse(13, 16, 4, 3, tu_c(180, 184, 188));
  } else if (obj == TU_O_ZAUN) {
    tu_rect(0, 14, 32, 4, tu_c(150, 104, 58));
    tu_rect(4, 8, 3, 16, tu_c(120, 78, 40));
    tu_rect(25, 8, 3, 16, tu_c(120, 78, 40));
  } else if (obj == TU_O_BRUNNEN) {
    tu_ellipse(16, 18, 10, 8, tu_c(120, 124, 130));
    tu_ellipse(16, 18, 6, 4, tu_c(70, 140, 190));
    tu_rect(6, 8, 20, 3, tu_c(100, 70, 46));
    tu_rect(8, 4, 3, 8, tu_c(90, 60, 40));
    tu_rect(21, 4, 3, 8, tu_c(90, 60, 40));
  } else if (obj == TU_O_KISTE) {
    tu_rect(6, 12, 20, 14, tu_c(168, 116, 62));
    tu_rect(6, 12, 20, 4, tu_c(130, 84, 44));
    tu_rect(14, 16, 4, 6, tu_c(80, 56, 36));
  } else if (obj == TU_O_HAUS) {
    uint16_t dach = tu_haus >= 3 ? tu_c(60, 90, 160) : (tu_haus == 2 ? tu_c(180, 60, 50) : tu_c(140, 78, 48));
    uint16_t wand = tu_haus >= 2 ? tu_c(230, 214, 180) : tu_c(176, 140, 90);
    tu_rect(6, 14, 20, 14, wand);
    tu_rect(4, 12, 24, 4, dach);
    tu_rect(8, 6, 16, 6, dach);
    tu_rect(13, 20, 6, 8, tu_c(90, 60, 40));
    if (tu_haus >= 2) tu_rect(20, 8, 3, 6, tu_c(150, 150, 156));
  } else if (obj == TU_O_STALL) {
    tu_rect(4, 14, 24, 14, tu_c(190, 170, 140));
    tu_rect(4, 10, 24, 5, tu_c(170, 50, 46));
    tu_rect(12, 18, 8, 10, tu_c(90, 60, 40));
  } else if (obj == TU_O_SHOP) {
    tu_rect(4, 16, 24, 12, tu_c(150, 100, 60));
    tu_rect(2, 12, 28, 5, tu_c(190, 50, 55));
    tu_rect(2, 17, 28, 2, tu_c(240, 210, 80));
    tu_ellipse(16, 10, 4, 4, tu_c(244, 204, 168));
    tu_rect(13, 6, 6, 3, tu_c(90, 56, 32));
  } else if (obj == TU_O_BLUME) {
    tu_rect(15, 16, 2, 10, tu_c(50, 130, 50));
    tu_ellipse(16, 13, 4, 4, tu_c(230, 80, 110));
    tu_pix(16, 13, tu_c(240, 210, 80));
  }
  (void)0;
}

static void tu_fallback_tier(int art, int frame) {
  int bob = frame ? 1 : 0;
  if (art == 1) {
    tu_ellipse(16, 18 + bob, 11, 7, tu_c(245, 245, 245));
    tu_ellipse(10, 16, 3, 2, tu_c(30, 30, 30));
    tu_ellipse(20, 20, 3, 2, tu_c(30, 30, 30));
    tu_ellipse(22, 16, 5, 4, tu_c(245, 245, 245));
    tu_pix(24, 16, tu_c(30, 30, 30));
    tu_pix(20, 16, tu_c(30, 30, 30));
    tu_ellipse(26, 18, 2, 2, tu_c(230, 150, 160));
  } else {
    tu_ellipse(16, 18 + bob, 10, 7, tu_c(248, 248, 248));
    tu_ellipse(12, 14, 4, 3, tu_c(248, 248, 248));
    tu_ellipse(20, 15, 4, 3, tu_c(248, 248, 248));
    tu_ellipse(24, 18, 4, 3, tu_c(40, 40, 40));
    tu_rect(10, 23, 2, 4, tu_c(40, 40, 40));
    tu_rect(20, 23, 2, 4, tu_c(40, 40, 40));
  }
}

static void tu_fallback_spieler() {
  int dx = 0, dy = 0;
  if (tu_dir == 1) dx = 2;
  if (tu_dir == 3) dx = -2;
  uint16_t haut = tu_c(244, 204, 168);
  uint16_t haar = tu_c(92, 56, 32);
  uint16_t shirt = tu_c(64, 140, 78);
  uint16_t hose = tu_c(52, 78, 150);
  uint16_t schuh = tu_c(60, 44, 32);
  tu_ellipse(16, 27, 6, 2, tu_c(30, 50, 30));
  tu_rect(12 + dx, 18, 8, 7, hose);
  tu_rect(12 + dx, 13, 8, 7, shirt);
  tu_rect(13 + dx, 24, 2, 3, schuh);
  tu_rect(18 + dx, 24, 2, 3, schuh);
  tu_ellipse(16 + dx, 10, 5, 5, haut);
  tu_ellipse(16 + dx, 7, 5, 3, haar);
  if (tu_dir == 0) {
    tu_ellipse(16 + dx, 9, 5, 4, haar);
  } else if (tu_dir == 2) {
    tu_pix(14 + dx, 10, tu_c(40, 30, 30));
    tu_pix(18 + dx, 10, tu_c(40, 30, 30));
    tu_pix(16 + dx, 12, tu_c(200, 120, 110));
  } else if (tu_dir == 1) {
    tu_pix(18 + dx, 10, tu_c(40, 30, 30));
  } else {
    tu_pix(14 + dx, 10, tu_c(40, 30, 30));
  }
  if (tu_tool == TU_TOOL_KANNE) {
    uint16_t can = (tu_wasser > 0) ? tu_c(70, 150, 200) : tu_c(120, 140, 150);
    int cx = (tu_dir == 3) ? 8 : 22;
    tu_rect(cx, 16, 6, 5, can);
    tu_rect(cx + 5, 17, 3, 2, tu_c(80, 80, 90));
    if (tu_wasser > 0) tu_pix(cx + 2, 17, tu_c(180, 220, 240));
  } else if (tu_tool == TU_TOOL_HACKE) {
    tu_rect(22, 14, 2, 10, tu_c(120, 80, 40));
    tu_rect(20, 13, 6, 3, tu_c(170, 174, 180));
  } else if (tu_tool == TU_TOOL_SICHEL) {
    tu_rect(22, 14, 2, 10, tu_c(120, 80, 40));
    tu_pix(23, 14, tu_c(200, 200, 210));
    tu_pix(24, 15, tu_c(200, 200, 210));
    tu_pix(24, 16, tu_c(200, 200, 210));
  }
}

static const char* tu_boden_name(uint8_t g) {
  switch (g) {
    case TU_G_ERDE: return "g_erde";
    case TU_G_PFLUG: return "g_pflug";
    case TU_G_NASS: return "g_nass";
    case TU_G_WASSER: return "g_wasser";
    case TU_G_WEG: return "g_weg";
    default: return "g_gras";
  }
}
static const char* tu_obj_name(uint8_t obj) {
  switch (obj) {
    case TU_O_BAUM: return "baum";
    case TU_O_FELS: return "fels";
    case TU_O_ZAUN: return "zaun";
    case TU_O_BRUNNEN: return "brunnen";
    case TU_O_KISTE: return "kiste";
    case TU_O_HAUS: return (tu_haus >= 3) ? "haus3" : (tu_haus == 2 ? "haus2" : "haus1");
    case TU_O_STALL: return "stall";
    case TU_O_SHOP: return "shop";
    case TU_O_BLUME: return "blume";
    default: return nullptr;
  }
}
static const char* tu_spieler_name() {
  static char buf[8];
  char c = "nesw"[tu_dir & 3];
  if (tu_tool == TU_TOOL_KANNE && tu_wasser > 0) snprintf(buf, sizeof(buf), "p_%c_f", c);
  else if (tu_tool == TU_TOOL_KANNE) snprintf(buf, sizeof(buf), "p_%c_e", c);
  else snprintf(buf, sizeof(buf), "p_%c", c);
  return buf;
}

static void tu_tile_push(int tx, int ty, int sx, int sy) {
  TuTile& t = tu_map[ty][tx];
  uint16_t* sp = tu_sprite(tu_boden_name(t.g));
  if (sp) memcpy(tu_comp, sp, 2048);
  else tu_fallback_boden(t.g);
  if (t.crop) {
    char nm[12];
    int st = tu_stufe_vis(t.crop, t.grow);
    snprintf(nm, sizeof(nm), "c%d_%d", t.crop, st);
    uint16_t* cs = tu_sprite(nm);
    if (cs) tu_comp_key(cs);
    else tu_fallback_crop(t.crop, st);
  }
  if (t.obj) {
    const char* on = tu_obj_name(t.obj);
    uint16_t* os = on ? tu_sprite(on) : nullptr;
    if (os) tu_comp_key(os);
    else tu_fallback_obj(t.obj);
  }
  int ai = tu_tier_an(tx, ty);
  if (ai >= 0) {
    const char* an = (tu_tiere[ai].art == 1)
      ? (tu_frame_anim ? "kuh1" : "kuh0")
      : (tu_frame_anim ? "schaf1" : "schaf0");
    uint16_t* as = tu_sprite(an);
    if (as) tu_comp_key(as);
    else tu_fallback_tier(tu_tiere[ai].art, tu_frame_anim);
  }
  if (tx == tu_px && ty == tu_py) {
    uint16_t* ps = tu_sprite(tu_spieler_name());
    if (ps) tu_comp_key(ps);
    else tu_fallback_spieler();
  }
  tu_abend();
  tft.pushImage(sx, sy, 32, 32, tu_comp);
}

static void tu_welt_zeichnen() {
  tu_frame_id++;
  if (tu_frame_id == 0) tu_frame_id = 1;
  int camx = tu_cam_x();
  int camy = tu_cam_y();
  for (int y = 0; y < TU_VIEW_R; y++) {
    for (int x = 0; x < TU_VIEW_C; x++) {
      tu_tile_push(camx + x, camy + y, x * 32, TU_WELT_Y + y * 32);
    }
  }
}

static void tu_info_zeichnen() {
  uint16_t bg = tu_c(24, 32, 28);
  tft.fillRect(0, TU_INFO_Y, SCREEN_W, 22, bg);
  tft.drawFastHLine(0, TU_INFO_Y, SCREEN_W, tu_c(80, 100, 70));
  tft.setTextDatum(TL_DATUM);
  int x = 4;
  int y = TU_INFO_Y + 3;
  char b[24];
  tft.setTextColor(tu_c(240, 210, 80), bg);
  snprintf(b, sizeof(b), "%dG", tu_geld);
  x += tft.drawString(b, x, y, 1) + 6;
  tft.setTextColor(tu_c(220, 230, 214), bg);
  snprintf(b, sizeof(b), "Tag%d", tu_tag);
  x += tft.drawString(b, x, y, 1) + 6;
  int hh = tu_minute / 60;
  int mm = tu_minute % 60;
  if (hh > 23) hh = 23;
  snprintf(b, sizeof(b), "%02d:%02d", hh, mm);
  x += tft.drawString(b, x, y, 1) + 6;
  const char* ph = "Tag";
  if (tu_minute < 8 * 60) ph = "Morgen";
  else if (tu_minute >= 22 * 60) ph = "Nacht";
  else if (tu_minute >= 18 * 60) ph = "Abend";
  x += tft.drawString(ph, x, y, 1) + 6;
  int emax = tu_emax();
  if (tu_energie * 3 < emax) tft.setTextColor(tu_c(230, 90, 70), bg);
  else if (tu_energie * 2 < emax) tft.setTextColor(tu_c(230, 180, 60), bg);
  else tft.setTextColor(tu_c(140, 220, 120), bg);
  snprintf(b, sizeof(b), "E%d", tu_energie);
  tft.drawString(b, x, y, 1);

  y = TU_INFO_Y + 12;
  tft.setTextColor(tu_c(180, 210, 190), bg);
  if (tu_hinweis_an()) {
    tft.setTextColor(tu_c(255, 230, 150), bg);
    tft.drawString(tu_hinweis, 4, y, 1);
  } else {
    char tool[20];
    if (tu_tool == TU_TOOL_HACKE) snprintf(tool, sizeof(tool), "Hacke %d", tu_hacke);
    else if (tu_tool == TU_TOOL_KANNE) snprintf(tool, sizeof(tool), "Kanne %d", tu_kanne_lv);
    else if (tu_tool == TU_TOOL_SICHEL) snprintf(tool, sizeof(tool), "Sichel");
    else snprintf(tool, sizeof(tool), "Saat %s", (tu_saat >= 1 && tu_saat <= 6) ? TU_KURZ[tu_saat] : "?");
    snprintf(b, sizeof(b), "%s  W%d/%d", tool, tu_wasser, tu_kanne_max());
    tft.drawString(b, 4, y, 1);
  }
}

static void tu_ctrl_zeichnen() {
  uint16_t bg = tu_c(20, 28, 24);
  tft.fillRect(0, TU_CTRL_Y, SCREEN_W, SCREEN_H - TU_CTRL_Y, bg);
  int y = TU_CTRL_Y + 3;
  // Statusleiste und Welt belegen bereits 214 Pixel. 22 Pixel hohe
  // Tasten passen vollständig in den verbleibenden Displaybereich.
  int h = 22;
  tu_btn_reset();
  tu_knopf(2, y, 30, h, "<", TU_B_L, false);
  tu_knopf(34, y, 30, h, "^", TU_B_U, false);
  tu_knopf(66, y, 30, h, "v", TU_B_D, false);
  tu_knopf(98, y, 30, h, ">", TU_B_R, false);
  tu_knopf(132, y, 40, h, "OK", TU_B_OK, true);
  char tool[16];
  if (tu_tool == TU_TOOL_HACKE) snprintf(tool, sizeof(tool), "Hacke%d", tu_hacke);
  else if (tu_tool == TU_TOOL_KANNE) snprintf(tool, sizeof(tool), "Kanne%d", tu_kanne_lv);
  else if (tu_tool == TU_TOOL_SICHEL) snprintf(tool, sizeof(tool), "Sichel");
  else snprintf(tool, sizeof(tool), "Saat%s", (tu_saat >= 1 && tu_saat <= 6) ? TU_KURZ[tu_saat] : "?");
  tu_knopf(176, y, 72, h, tool, TU_B_TOOL, false);
  tu_knopf(252, y, 64, h, "Tasche", TU_B_BAG, false);
}

static void tu_hud_zeichnen() {
  tu_info_zeichnen();
  tu_ctrl_zeichnen();
}

static uint16_t tu_bg() { return tu_c(28, 36, 32); }

static void tu_titel(const char* s) {
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, tu_bg());
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(tu_c(240, 230, 190), tu_bg());
  tft.drawString(s, 8, HEADER_HOEHE + 4, 2);
}

static void tu_rows_bauen() {
  tu_row_n = 0;
  tu_rows[tu_row_n].kind = 0; tu_rows[tu_row_n].id = 0; tu_row_n++;
  tu_rows[tu_row_n].kind = 1; tu_rows[tu_row_n].id = 0; tu_row_n++;
  tu_rows[tu_row_n].kind = 2; tu_rows[tu_row_n].id = 0; tu_row_n++;
  for (int id = 1; id <= 15; id++) {
    if (!tu_inv[id]) continue;
    if (tu_row_n >= 20) break;
    tu_rows[tu_row_n].kind = 3;
    tu_rows[tu_row_n].id = (int8_t)id;
    tu_row_n++;
  }
  if (tu_sel >= tu_row_n) tu_sel = tu_row_n - 1;
  if (tu_sel < 0) tu_sel = 0;
  int vis = 7;
  if (tu_row_n <= vis) tu_scroll = 0;
  else if (tu_scroll > tu_row_n - vis) tu_scroll = tu_row_n - vis;
  if (tu_scroll < 0) tu_scroll = 0;
}

static void tu_inv_zeichnen() {
  tu_rows_bauen();
  tu_titel("Tasche");
  tu_btn_reset();
  uint16_t bg = tu_bg();
  int vis = 7;
  for (int i = 0; i < vis; i++) {
    int idx = tu_scroll + i;
    int y = 46 + i * 18;
    if (idx >= tu_row_n) break;
    bool sel = (idx == tu_sel);
    uint16_t rowbg = sel ? tu_c(60, 88, 64) : tu_c(36, 48, 42);
    tft.fillRect(6, y, 280, 17, rowbg);
    TuRow r = tu_rows[idx];
    bool eq = false;
    char line[40];
    if (r.kind == 0) { snprintf(line, sizeof(line), "Hacke  Stufe %d", tu_hacke); eq = tu_tool == 0; }
    else if (r.kind == 1) { snprintf(line, sizeof(line), "Kanne Stufe %d  %d/%d", tu_kanne_lv, tu_wasser, tu_kanne_max()); eq = tu_tool == 1; }
    else if (r.kind == 2) { snprintf(line, sizeof(line), "Sichel"); eq = tu_tool == 2; }
    else {
      snprintf(line, sizeof(line), "%s  x%d", TU_INAME[r.id], tu_inv[r.id]);
      eq = (tu_tool == TU_TOOL_SAAT && r.id == tu_saat);
    }
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(eq ? tu_c(255, 220, 120) : tu_c(230, 236, 226), rowbg);
    char show[44];
    snprintf(show, sizeof(show), "%s%s", eq ? "> " : "  ", line);
    tft.drawString(show, 10, y + 8, 1);
    tu_btn_add(6, y, 280, 17, 1000 + i);
  }
  if (tu_row_n > vis) {
    tu_knopf(290, 48, 26, 24, "^", TU_B_UP, false);
    tu_knopf(290, 150, 26, 24, "v", TU_B_DN, false);
  }
  const char* desc = "";
  if (tu_row_n > 0) {
    TuRow r = tu_rows[tu_sel];
    if (r.kind == 0) desc = "Pfluegt. Reichweite = Stufe. 2 E.";
    else if (r.kind == 1) desc = "Giesst geradeaus. Brunnen fuellt.";
    else if (r.kind == 2) desc = "Ernte reif / Gras = Futter.";
    else if (r.id >= 0 && r.id <= 15) desc = TU_IDESC[r.id];
  }
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(tu_c(190, 200, 180), bg);
  tft.drawString(desc, 8, 176, 1);
  if (tu_hinweis_an()) {
    tft.setTextColor(tu_c(255, 220, 140), bg);
    tft.drawString(tu_hinweis, 8, 188, 1);
  }
  tu_knopf(8, 206, 90, 26, "Zurueck", TU_B_CLOSE, false);
  tu_knopf(214, 206, 98, 26, "Neues Spiel", TU_B_NEW, false);
}

static int tu_preis_id(int id) {
  if (id >= 1 && id <= 15) return TU_KAUF[id];
  if (id == 100) return 2000;
  if (id == 101) return 1500;
  if (id == 102) return (tu_kanne_lv <= 1) ? 1000 : 4000;
  if (id == 103) return (tu_hacke <= 1) ? 800 : 2500;
  if (id == 104) return (tu_haus <= 1) ? 3000 : 10000;
  return -1;
}
static bool tu_kauf_moeglich(int id, bool hinweis) {
  if (id >= 1 && id <= 15) {
    if (TU_KAUF[id] <= 0) return false;
    if (tu_inv[id] >= tu_stapel()) {
      if (hinweis) tu_hinweis_setzen("Lager voll.");
      return false;
    }
    return true;
  }
  if (id == 100) {
    if (tu_tier_zahl(1) >= 2) { if (hinweis) tu_hinweis_setzen("Maximal 2 Kuehe."); return false; }
    return true;
  }
  if (id == 101) {
    if (tu_tier_zahl(2) >= 2) { if (hinweis) tu_hinweis_setzen("Maximal 2 Schafe."); return false; }
    return true;
  }
  if (id == 102) {
    if (tu_kanne_lv >= 3) { if (hinweis) tu_hinweis_setzen("Kanne ist Stufe 3."); return false; }
    return true;
  }
  if (id == 103) {
    if (tu_hacke >= 3) { if (hinweis) tu_hinweis_setzen("Hacke ist Stufe 3."); return false; }
    return true;
  }
  if (id == 104) {
    if (tu_haus >= 3) { if (hinweis) tu_hinweis_setzen("Haus ist Stufe 3."); return false; }
    return true;
  }
  return false;
}
static void tu_kauf_name(int id, char* buf, int n) {
  if (id >= 1 && id <= 15) { snprintf(buf, n, "%s", TU_INAME[id]); return; }
  if (id == 100) { snprintf(buf, n, "Kuh"); return; }
  if (id == 101) { snprintf(buf, n, "Schaf"); return; }
  if (id == 102) { snprintf(buf, n, "Kanne Stufe %d", tu_kanne_lv + 1); return; }
  if (id == 103) { snprintf(buf, n, "Hacke Stufe %d", tu_hacke + 1); return; }
  if (id == 104) { snprintf(buf, n, "Haus Stufe %d", tu_haus + 1); return; }
  snprintf(buf, n, "?");
}

static void tu_shop_zeichnen() {
  tu_titel(tu_shop_seite == 0 ? "Laden  Waren" : "Laden  Ausbau");
  tu_btn_reset();
  const int* ids = (tu_shop_seite == 0) ? TU_SHOP_WAREN : TU_SHOP_AUSBAU;
  int n = (tu_shop_seite == 0) ? 7 : 5;
  uint16_t bg = tu_bg();
  for (int i = 0; i < n; i++) {
    int id = ids[i];
    int y = 46 + i * 20;
    bool ok = tu_kauf_moeglich(id, false) && tu_geld >= tu_preis_id(id);
    uint16_t rowbg = ok ? tu_c(40, 58, 46) : tu_c(36, 40, 40);
    tft.fillRect(6, y, 308, 18, rowbg);
    char name[28];
    tu_kauf_name(id, name, sizeof(name));
    char line[48];
    if (!tu_kauf_moeglich(id, false)) snprintf(line, sizeof(line), "%s   max", name);
    else snprintf(line, sizeof(line), "%s   %dG", name, tu_preis_id(id));
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(ok ? tu_c(236, 240, 230) : tu_c(140, 140, 130), rowbg);
    tft.drawString(line, 10, y + 9, 1);
    tu_btn_add(6, y, 308, 18, 1100 + i);
  }
  tft.setTextDatum(TL_DATUM);
  if (tu_hinweis_an()) {
    tft.setTextColor(tu_c(255, 220, 140), bg);
    tft.drawString(tu_hinweis, 8, 188, 1);
  } else {
    tft.setTextColor(tu_c(180, 190, 170), bg);
    tft.drawString("Tippen kauft. Ab 1000G Nachfrage.", 8, 188, 1);
  }
  tu_knopf(8, 206, 78, 26, tu_shop_seite == 0 ? "Ausbau" : "Waren", TU_B_PAGE, false);
  tu_knopf(92, 206, 90, 26, "Verkaufen", TU_B_SELL, false);
  tu_knopf(230, 206, 82, 26, "Zurueck", TU_B_CLOSE, false);
}

static int tu_sell_ids[8];
static int tu_sell_n = 0;
static void tu_sell_bauen() {
  tu_sell_n = 0;
  for (int id = 1; id <= 15 && tu_sell_n < 8; id++) {
    if (tu_inv[id] > 0 && TU_VERK[id] > 0) tu_sell_ids[tu_sell_n++] = id;
  }
}
static void tu_sell_zeichnen() {
  tu_sell_bauen();
  tu_titel(tu_verk_zurueck == TU_SCR_SHOP ? "Laden  Verkauf" : "Versandkiste");
  tu_btn_reset();
  uint16_t bg = tu_bg();
  if (tu_sell_n == 0) {
    tft.setTextColor(tu_c(200, 200, 190), bg);
    tft.setTextDatum(TL_DATUM);
    tft.drawString("Nichts zu verkaufen.", 8, 60, 1);
  }
  for (int i = 0; i < tu_sell_n; i++) {
    int id = tu_sell_ids[i];
    int y = 46 + i * 18;
    tft.fillRect(6, y, 200, 17, tu_c(40, 54, 44));
    char line[40];
    snprintf(line, sizeof(line), "%s x%d  %dG", TU_INAME[id], tu_inv[id], TU_VERK[id]);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tu_c(230, 236, 220), tu_c(40, 54, 44));
    tft.drawString(line, 10, y + 8, 1);
    tu_knopf(210, y, 40, 17, "1", 1200 + i, false);
    tu_knopf(254, y, 60, 17, "Alle", 1300 + i, false);
  }
  if (tu_hinweis_an()) {
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(tu_c(255, 220, 140), bg);
    tft.drawString(tu_hinweis, 8, 188, 1);
  }
  tu_knopf(230, 206, 82, 26, "Zurueck", TU_B_CLOSE, false);
}

static void tu_stall_zeichnen() {
  tu_titel("Stall");
  tu_btn_reset();
  uint16_t bg = tu_bg();
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(tu_c(230, 236, 220), bg);
  char b[48];
  snprintf(b, sizeof(b), "Kuehe %d/2    Schafe %d/2", tu_tier_zahl(1), tu_tier_zahl(2));
  tft.drawString(b, 8, 52, 1);
  int leben = 0, gef = 0, prod = 0;
  for (int i = 0; i < 4; i++) {
    if (!tu_tiere[i].art) continue;
    leben++;
    if (tu_tiere[i].gef) gef++;
    if (tu_tiere[i].prod) prod++;
  }
  snprintf(b, sizeof(b), "Gefuettert %d / %d", gef, leben);
  tft.drawString(b, 8, 70, 1);
  snprintf(b, sizeof(b), "Produkt bereit: %d", prod);
  tft.drawString(b, 8, 88, 1);
  snprintf(b, sizeof(b), "Futter im Lager: %d", tu_inv[15]);
  tft.drawString(b, 8, 106, 1);
  tft.setTextColor(tu_c(180, 190, 170), bg);
  tft.drawString("Kuh: Milch jeden gefuetterten Tag.", 8, 130, 1);
  tft.drawString("Schaf: Wolle alle 2 Tage.", 8, 144, 1);
  if (tu_hinweis_an()) {
    tft.setTextColor(tu_c(255, 220, 140), bg);
    tft.drawString(tu_hinweis, 8, 168, 1);
  }
  tu_knopf(8, 206, 90, 26, "Fuettern", TU_B_FEED, false);
  tu_knopf(106, 206, 100, 26, "Sammeln", TU_B_PICK, false);
  tu_knopf(230, 206, 82, 26, "Zurueck", TU_B_CLOSE, false);
}

static void tu_dialog_zeichnen() {
  int x = 16, y = 58, w = 288, h = 118;
  uint16_t bg = tu_c(32, 40, 36);
  tft.fillRoundRect(x, y, w, h, 6, bg);
  tft.drawRoundRect(x, y, w, h, 6, tu_c(200, 180, 110));
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(tu_c(245, 240, 220), bg);
  tft.drawString(tu_l1, x + 10, y + 12, 1);
  tft.drawString(tu_l2, x + 10, y + 28, 1);
  tu_btn_reset();
  const char* ja = "Ja";
  if (tu_dlg_art == TU_DLG_KAUF) ja = "Kaufen";
  if (tu_dlg_art == TU_DLG_NEU) ja = "Loeschen";
  tu_knopf(x + 16, y + 74, 110, 28, ja, TU_B_YES, true);
  tu_knopf(x + 150, y + 74, 110, 28, "Nein", TU_B_NO, false);
}

static void tu_alles_zeichnen() {
  int scr = (tu_scr == TU_SCR_DLG) ? tu_zurueck : tu_scr;
  if (scr == TU_SCR_WELT) { tu_welt_zeichnen(); tu_hud_zeichnen(); }
  else if (scr == TU_SCR_INV) tu_inv_zeichnen();
  else if (scr == TU_SCR_SHOP) tu_shop_zeichnen();
  else if (scr == TU_SCR_SELL) tu_sell_zeichnen();
  else if (scr == TU_SCR_STALL) tu_stall_zeichnen();
  else { tu_welt_zeichnen(); tu_hud_zeichnen(); }
  if (tu_scr == TU_SCR_DLG) tu_dialog_zeichnen();
}

static void tu_dialog_oeffnen(int art, int id, const char* a, const char* b) {
  tu_zurueck = tu_scr;
  tu_dlg_art = art;
  tu_dlg_id = id;
  strncpy(tu_l1, a ? a : "", sizeof(tu_l1) - 1);
  tu_l1[sizeof(tu_l1) - 1] = 0;
  strncpy(tu_l2, b ? b : "", sizeof(tu_l2) - 1);
  tu_l2[sizeof(tu_l2) - 1] = 0;
  tu_scr = TU_SCR_DLG;
  tu_alles_zeichnen();
}

// ----------------------------------------------------------------------------
//  Aktionen
// ----------------------------------------------------------------------------
static bool tu_tier_add(int art) {
  int a = (art == 1) ? 0 : 2;
  for (int i = a; i < a + 2; i++) {
    if (tu_tiere[i].art) continue;
    tu_tiere[i].art = (uint8_t)art;
    tu_tiere[i].gef = 0;
    tu_tiere[i].prod = 0;
    tu_tiere[i].extra = 0;
    tu_tiere[i].x = TU_TIER_XY[i][0];
    tu_tiere[i].y = TU_TIER_XY[i][1];
    return true;
  }
  return false;
}

static void tu_kauf_jetzt(int id) {
  int preis = tu_preis_id(id);
  if (preis < 0 || tu_geld < preis || !tu_kauf_moeglich(id, true)) {
    if (tu_geld < preis) tu_hinweis_setzen("Zu wenig Geld.");
    led_fx_fail();
    return;
  }
  tu_geld -= preis;
  if (id >= 1 && id <= 15) {
    tu_inv[id]++;
    led_fx_success();
  } else if (id == 100) {
    tu_tier_add(1);
    led_fx_levelup();
    tu_hinweis_setzen("Kuh gekauft.");
  } else if (id == 101) {
    tu_tier_add(2);
    led_fx_levelup();
    tu_hinweis_setzen("Schaf gekauft.");
  } else if (id == 102) {
    tu_kanne_lv++;
    if (tu_kanne_lv > 3) tu_kanne_lv = 3;
    tu_wasser = tu_kanne_max();
    led_fx_levelup();
    tu_hinweis_setzen("Kanne verbessert.");
  } else if (id == 103) {
    tu_hacke++;
    if (tu_hacke > 3) tu_hacke = 3;
    led_fx_levelup();
    tu_hinweis_setzen("Hacke verbessert.");
  } else if (id == 104) {
    tu_haus++;
    if (tu_haus > 3) tu_haus = 3;
    if (tu_energie > tu_emax()) tu_energie = tu_emax();
    led_fx_levelup();
    tu_hinweis_setzen("Haus ausgebaut.");
  }
  if (tu_geld < 0) tu_geld = 0;
  tu_dirty = true;
}

static void tu_verkaufen_item(int item, bool alle) {
  if (item < 1 || item > 15) return;
  int preis = TU_VERK[item];
  if (preis <= 0 || tu_inv[item] <= 0) return;
  int n = alle ? tu_inv[item] : 1;
  tu_inv[item] = (uint8_t)(tu_inv[item] - n);
  tu_geld += preis * n;
  if (tu_geld > 999999) tu_geld = 999999;
  tu_dirty = true;
  led_fx_success();
  char b[32];
  snprintf(b, sizeof(b), "+%d G", preis * n);
  tu_hinweis_setzen(b);
}

static void tu_fuettern() {
  int leben = tu_tier_zahl(1) + tu_tier_zahl(2);
  if (leben <= 0) { tu_hinweis_setzen("Keine Tiere im Stall."); led_fx_fail(); return; }
  int n = 0;
  for (int i = 0; i < 4; i++) {
    if (!tu_tiere[i].art || tu_tiere[i].gef) continue;
    if (tu_inv[15] <= 0) break;
    tu_inv[15]--;
    tu_tiere[i].gef = 1;
    n++;
  }
  if (n <= 0) tu_hinweis_setzen("Kein Futter oder alle satt.");
  else {
    char b[32];
    snprintf(b, sizeof(b), "%d Tiere gefuettert.", n);
    tu_hinweis_setzen(b);
    led_fx_success();
  }
  tu_dirty = true;
}

static void tu_sammeln() {
  int milch = 0, wolle = 0, voll = 0;
  for (int i = 0; i < 4; i++) {
    if (!tu_tiere[i].art || !tu_tiere[i].prod) continue;
    int id = (tu_tiere[i].art == 1) ? 13 : 14;
    if (tu_inv[id] >= tu_stapel()) { voll++; continue; }
    tu_inv[id]++;
    tu_tiere[i].prod = 0;
    if (id == 13) milch++; else wolle++;
  }
  if (milch + wolle == 0) {
    tu_hinweis_setzen(voll ? "Lager voll." : "Nichts zu holen.");
    if (voll) led_fx_fail();
    return;
  }
  char b[40];
  snprintf(b, sizeof(b), "Milch %d  Wolle %d", milch, wolle);
  tu_hinweis_setzen(b);
  led_fx_success();
  tu_dirty = true;
}

static void tu_tag_beenden(bool crash) {
  for (int y = 0; y < TU_H; y++) {
    for (int x = 0; x < TU_W; x++) {
      TuTile& t = tu_map[y][x];
      if (t.crop && (t.flags & 1) && t.grow < 250) t.grow++;
      t.flags = (uint8_t)(t.flags & ~1);
      if (t.g == TU_G_NASS) t.g = TU_G_PFLUG;
    }
  }
  for (int i = 0; i < 4; i++) {
    if (!tu_tiere[i].art) continue;
    if (tu_tiere[i].gef) {
      if (tu_tiere[i].art == 1) tu_tiere[i].prod = 1;
      else if (!tu_tiere[i].prod) {
        tu_tiere[i].extra++;
        if (tu_tiere[i].extra >= 2) { tu_tiere[i].prod = 1; tu_tiere[i].extra = 0; }
      }
    }
    tu_tiere[i].gef = 0;
  }
  tu_tag++;
  tu_minute = 6 * 60;
  int emax = tu_emax();
  if (crash) {
    tu_energie = emax / 2;
    tu_geld = tu_geld * 9 / 10;
    tu_hinweis_setzen("Zusammengesackt! Halbe Kraft.");
    led_fx_fail();
  } else {
    tu_energie = emax;
    tu_hinweis_setzen("Guten Morgen!");
    led_fx_success();
  }
  tu_scr = TU_SCR_WELT;
  tu_dirty = true;
}

static int tu_pfluegen(int x, int y) {
  TuTile& t = tu_map[y][x];
  if (t.obj || t.crop) return 2;
  if (t.g != TU_G_GRAS && t.g != TU_G_ERDE) return 2;
  if (!tu_energie_zahlen(2)) return 0;
  t.g = TU_G_PFLUG;
  t.flags = (uint8_t)(t.flags & ~1);
  tu_dirty = true;
  return 1;
}
static int tu_giessen(int x, int y) {
  TuTile& t = tu_map[y][x];
  if (t.g != TU_G_PFLUG && t.g != TU_G_NASS) return 2;
  if (t.g == TU_G_NASS) return 1;
  if (tu_wasser <= 0) { tu_hinweis_setzen("Kanne leer. Zum Brunnen!"); return 0; }
  if (!tu_energie_zahlen(1)) return 0;
  tu_wasser--;
  t.g = TU_G_NASS;
  t.flags = (uint8_t)(t.flags | 1);
  tu_dirty = true;
  return 1;
}
static int tu_saeen(int x, int y) {
  TuTile& t = tu_map[y][x];
  if (tu_saat < 1 || tu_saat > 6 || tu_inv[tu_saat] <= 0) {
    tu_hinweis_setzen("Keine Samen dieser Sorte.");
    return 0;
  }
  if (t.obj || t.crop) return 2;
  if (t.g != TU_G_PFLUG && t.g != TU_G_NASS) return 2;
  if (!tu_energie_zahlen(1)) return 0;
  tu_inv[tu_saat]--;
  t.crop = (uint8_t)tu_saat;
  t.grow = 0;
  if (t.g == TU_G_NASS) t.flags = (uint8_t)(t.flags | 1);
  else t.flags = (uint8_t)(t.flags & ~1);
  tu_dirty = true;
  return 1;
}
static int tu_sichel(int x, int y) {
  TuTile& t = tu_map[y][x];
  if (t.crop) {
    int need = TU_TAGE[t.crop];
    if (t.grow < need) { tu_hinweis_setzen("Noch nicht reif."); return 0; }
    int id = t.crop + 6;
    if (tu_inv[id] >= tu_stapel()) { tu_hinweis_setzen("Lager voll."); return 0; }
    if (!tu_energie_zahlen(2)) return 0;
    tu_inv[id]++;
    t.crop = 0;
    t.grow = 0;
    t.flags = (uint8_t)(t.flags & ~1);
    tu_dirty = true;
    led_fx_success();
    buzzer_kurz();
    return 1;
  }
  if (t.obj || t.g != TU_G_GRAS) return 2;
  if (tu_inv[15] >= tu_stapel()) { tu_hinweis_setzen("Lager voll."); return 0; }
  if (!tu_energie_zahlen(1)) return 0;
  t.g = TU_G_ERDE;
  tu_inv[15]++;
  tu_dirty = true;
  return 1;
}

static bool tu_werkzeug_block(int x, int y) {
  if (!tu_im(x, y)) return true;
  TuTile& t = tu_map[y][x];
  if (t.g == TU_G_WASSER) return true;
  if (tu_obj_solid(t.obj)) return true;
  if (tu_tier_an(x, y) >= 0) return true;
  return false;
}

static void tu_werkzeug() {
  int dx, dy;
  tu_dir_delta(tu_dir, &dx, &dy);
  int rw = 1;
  if (tu_tool == TU_TOOL_HACKE) rw = tu_hacke;
  else if (tu_tool == TU_TOOL_KANNE) rw = tu_kanne_lv;
  if (rw < 1) rw = 1;
  if (rw > 3) rw = 3;
  int wirk = 0;
  int code = 2;
  for (int i = 1; i <= rw; i++) {
    int x = tu_px + dx * i;
    int y = tu_py + dy * i;
    if (tu_werkzeug_block(x, y)) { code = 2; break; }
    if (tu_tool == TU_TOOL_HACKE) code = tu_pfluegen(x, y);
    else if (tu_tool == TU_TOOL_KANNE) code = tu_giessen(x, y);
    else if (tu_tool == TU_TOOL_SICHEL) code = tu_sichel(x, y);
    else code = tu_saeen(x, y);
    if (code == 1) wirk++;
    else break;
  }
  if (wirk == 0 && code == 2 && !tu_hinweis_an()) tu_hinweis_setzen("Geht hier nicht.");
}

static bool tu_interagieren() {
  int dx, dy;
  tu_dir_delta(tu_dir, &dx, &dy);
  int x = tu_px + dx;
  int y = tu_py + dy;
  if (!tu_im(x, y)) return false;
  uint8_t o = tu_map[y][x].obj;
  if (o == TU_O_BRUNNEN) {
    tu_wasser = tu_kanne_max();
    tu_hinweis_setzen("Kanne gefuellt.");
    led_fx_success();
    tu_dirty = true;
    return true;
  }
  if (o == TU_O_KISTE) {
    tu_verk_zurueck = TU_SCR_WELT;
    tu_scr = TU_SCR_SELL;
    tu_alles_zeichnen();
    return true;
  }
  if (o == TU_O_SHOP) {
    tu_shop_seite = 0;
    tu_scr = TU_SCR_SHOP;
    tu_alles_zeichnen();
    return true;
  }
  if (o == TU_O_HAUS) {
    tu_dialog_oeffnen(TU_DLG_SCHLAF, 0, "Schlafen und den Tag beenden?", "Gegossene Felder wachsen.");
    return true;
  }
  if (o == TU_O_STALL) {
    tu_scr = TU_SCR_STALL;
    tu_alles_zeichnen();
    return true;
  }
  return false;
}

static void tu_ok() {
  bool schon = tu_interagieren();
  if (tu_scr != TU_SCR_WELT) return;
  if (!schon) tu_werkzeug();
  tu_welt_zeichnen();
  tu_hud_zeichnen();
}

static void tu_schritt(int dx, int dy) {
  if (dx < 0) tu_dir = 3;
  else if (dx > 0) tu_dir = 1;
  else if (dy < 0) tu_dir = 0;
  else if (dy > 0) tu_dir = 2;
  int nx = tu_px + dx;
  int ny = tu_py + dy;
  if (tu_begehbar(nx, ny)) {
    tu_px = nx;
    tu_py = ny;
    tu_minute += 1;
    tu_dirty = true;
  }
  if (tu_scr == TU_SCR_WELT) {
    tu_welt_zeichnen();
    tu_hud_zeichnen();
  }
}

static void tu_tool_weiter() {
  tu_tool = (tu_tool + 1) & 3;
  if (tu_tool == TU_TOOL_SAAT && (tu_saat < 1 || tu_saat > 6 || tu_inv[tu_saat] <= 0)) {
    tu_hinweis_setzen("Keine Samen. Tasche oder Laden.");
  }
  if (tu_scr == TU_SCR_WELT) tu_hud_zeichnen();
}

static void tu_shop_tipp(int idx) {
  const int* ids = (tu_shop_seite == 0) ? TU_SHOP_WAREN : TU_SHOP_AUSBAU;
  int n = (tu_shop_seite == 0) ? 7 : 5;
  if (idx < 0 || idx >= n) return;
  int id = ids[idx];
  int preis = tu_preis_id(id);
  if (!tu_kauf_moeglich(id, true)) { led_fx_fail(); tu_alles_zeichnen(); return; }
  if (tu_geld < preis) { tu_hinweis_setzen("Zu wenig Geld."); led_fx_fail(); tu_alles_zeichnen(); return; }
  if (preis >= 1000) {
    char a[48], b[48];
    tu_kauf_name(id, a, sizeof(a));
    snprintf(b, sizeof(b), "Kaufen fuer %d G?", preis);
    tu_dialog_oeffnen(TU_DLG_KAUF, id, a, b);
    return;
  }
  tu_kauf_jetzt(id);
  tu_alles_zeichnen();
}

static void tu_inv_tipp(int vis_i) {
  int idx = tu_scroll + vis_i;
  if (idx < 0 || idx >= tu_row_n) return;
  tu_sel = idx;
  TuRow r = tu_rows[idx];
  if (r.kind == 0) tu_tool = TU_TOOL_HACKE;
  else if (r.kind == 1) tu_tool = TU_TOOL_KANNE;
  else if (r.kind == 2) tu_tool = TU_TOOL_SICHEL;
  else if (r.kind == 3 && r.id >= 1 && r.id <= 6) { tu_tool = TU_TOOL_SAAT; tu_saat = r.id; }
  tu_alles_zeichnen();
}

static void tu_dialog_ja() {
  int art = tu_dlg_art;
  int id = tu_dlg_id;
  if (art == TU_DLG_SCHLAF) {
    tu_tag_beenden(false);
    tu_speichern();
    tu_alles_zeichnen();
    return;
  }
  if (art == TU_DLG_NEU) {
    tu_neues_spiel();
    tu_speichern();
    tu_alles_zeichnen();
    return;
  }
  tu_scr = tu_zurueck;
  if (art == TU_DLG_KAUF) tu_kauf_jetzt(id);
  tu_alles_zeichnen();
}
static void tu_dialog_nein() {
  tu_scr = tu_zurueck;
  tu_alles_zeichnen();
}

// ----------------------------------------------------------------------------
//  Speicherstand
// ----------------------------------------------------------------------------
static bool tu_lesezeile(File& f, char* buf, int n) {
  if (!f.available()) return false;
  int i = 0;
  while (f.available() && i < n - 1) {
    int c = f.read();
    if (c < 0) break;
    if (c == '\r') continue;
    if (c == '\n') break;
    buf[i++] = (char)c;
  }
  buf[i] = 0;
  return true;
}
static int tu_hexval(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
static int tu_hbyte(const char* p) {
  int a = tu_hexval(p[0]);
  int b = tu_hexval(p[1]);
  if (a < 0 || b < 0) return -1;
  return (a << 4) | b;
}
static void tu_h2(File& f, uint8_t v) {
  const char* H = "0123456789abcdef";
  f.write((uint8_t)H[v >> 4]);
  f.write((uint8_t)H[v & 15]);
}
static int tu_parse_ints(const char* s, int* out, int maxn) {
  int n = 0, sign = 1, v = 0, have = 0;
  for (const char* p = s;; p++) {
    char c = *p;
    if (c == '-' && !have) { sign = -1; continue; }
    if (c >= '0' && c <= '9') { v = v * 10 + (c - '0'); have = 1; continue; }
    if (have && n < maxn) { out[n++] = v * sign; }
    v = 0; sign = 1; have = 0;
    if (c == 0) break;
  }
  return n;
}
static void tu_spieler_befreien() {
  if (tu_begehbar(tu_px, tu_py)) return;
  for (int y = 0; y < TU_H; y++) {
    for (int x = 0; x < TU_W; x++) {
      if (tu_begehbar(x, y)) { tu_px = x; tu_py = y; return; }
    }
  }
}

static bool tu_speichern() {
  if (!tu_laeuft && !tu_dirty) return false;
  if (!sd_stand.mount_ok) return false;
  sd_bus_sichern();
  if (!SD.exists("/turino")) SD.mkdir("/turino");
  // FILE_WRITE haengt beim ESP32 an vorhandene Dateien an. Erst die
  // temporaere Datei neu anlegen, danach den fertigen Stand austauschen.
  SD.remove("/turino/save.tmp");
  File f = SD.open("/turino/save.tmp", FILE_WRITE);
  if (!f) { sd_bus_freigeben(); Serial.println("Turino: Speichern fehlgeschlagen"); return false; }
  f.println("TURINO1");
  f.print("money="); f.println(tu_geld);
  f.print("day="); f.println(tu_tag);
  f.print("minute="); f.println(tu_minute);
  f.print("energy="); f.println(tu_energie);
  f.print("canlv="); f.println(tu_kanne_lv);
  f.print("canw="); f.println(tu_wasser);
  f.print("hoelv="); f.println(tu_hacke);
  f.print("house="); f.println(tu_haus);
  f.print("px="); f.println(tu_px);
  f.print("py="); f.println(tu_py);
  f.print("dir="); f.println(tu_dir);
  f.print("tool="); f.println(tu_tool);
  f.print("seed="); f.println(tu_saat);
  f.print("inv=");
  for (int i = 0; i < 16; i++) { if (i) f.print(','); f.print(tu_inv[i]); }
  f.println();
  for (int i = 0; i < 4; i++) {
    f.print('t'); f.print(i); f.print('=');
    f.print(tu_tiere[i].art); f.print(',');
    f.print(tu_tiere[i].gef); f.print(',');
    f.print(tu_tiere[i].prod); f.print(',');
    f.print(tu_tiere[i].extra); f.print(',');
    f.print(tu_tiere[i].x); f.print(',');
    f.println(tu_tiere[i].y);
  }
  for (int y = 0; y < TU_H; y++) {
    f.print('r');
    if (y < 10) f.print('0');
    f.print(y);
    f.print('=');
    for (int x = 0; x < TU_W; x++) {
      TuTile& t = tu_map[y][x];
      tu_h2(f, t.g); tu_h2(f, t.crop); tu_h2(f, t.grow); tu_h2(f, t.flags); tu_h2(f, t.obj);
    }
    f.print('\n');
  }
  f.close();
  SD.remove("/turino/save.bak");
  bool hatte_alt = SD.exists("/turino/save.txt");
  if (hatte_alt && !SD.rename("/turino/save.txt", "/turino/save.bak")) {
    SD.remove("/turino/save.tmp");
    sd_bus_freigeben();
    Serial.println("Turino: alter Spielstand konnte nicht gesichert werden");
    return false;
  }
  if (!SD.rename("/turino/save.tmp", "/turino/save.txt")) {
    SD.remove("/turino/save.tmp");
    if (hatte_alt) SD.rename("/turino/save.bak", "/turino/save.txt");
    sd_bus_freigeben();
    Serial.println("Turino: Spielstand konnte nicht ersetzt werden");
    return false;
  }
  if (hatte_alt) SD.remove("/turino/save.bak");
  sd_bus_freigeben();
  tu_dirty = false;
  tu_save_ms = millis();
  Serial.println("Turino: gespeichert");
  return true;
}

static bool tu_laden() {
  if (!sd_stand.mount_ok) return false;
  sd_bus_sichern();
  if (!SD.exists("/turino/save.txt")) { sd_bus_freigeben(); return false; }
  File f = SD.open("/turino/save.txt", FILE_READ);
  if (!f) { sd_bus_freigeben(); return false; }
  char buf[280];
  if (!tu_lesezeile(f, buf, sizeof(buf)) || strcmp(buf, "TURINO1") != 0) {
    f.close(); sd_bus_freigeben(); return false;
  }
  memset(tu_inv, 0, sizeof(tu_inv));
  memset(tu_tiere, 0, sizeof(tu_tiere));
  memset(tu_map, 0, sizeof(tu_map));
  int rows = 0;
  while (tu_lesezeile(f, buf, sizeof(buf))) {
    if (strncmp(buf, "money=", 6) == 0) tu_geld = atoi(buf + 6);
    else if (strncmp(buf, "day=", 4) == 0) tu_tag = atoi(buf + 4);
    else if (strncmp(buf, "minute=", 7) == 0) tu_minute = atoi(buf + 7);
    else if (strncmp(buf, "energy=", 7) == 0) tu_energie = atoi(buf + 7);
    else if (strncmp(buf, "canlv=", 6) == 0) tu_kanne_lv = atoi(buf + 6);
    else if (strncmp(buf, "canw=", 5) == 0) tu_wasser = atoi(buf + 5);
    else if (strncmp(buf, "hoelv=", 6) == 0) tu_hacke = atoi(buf + 6);
    else if (strncmp(buf, "house=", 6) == 0) tu_haus = atoi(buf + 6);
    else if (strncmp(buf, "px=", 3) == 0) tu_px = atoi(buf + 3);
    else if (strncmp(buf, "py=", 3) == 0) tu_py = atoi(buf + 3);
    else if (strncmp(buf, "dir=", 4) == 0) tu_dir = atoi(buf + 4);
    else if (strncmp(buf, "tool=", 5) == 0) tu_tool = atoi(buf + 5);
    else if (strncmp(buf, "seed=", 5) == 0) tu_saat = atoi(buf + 5);
    else if (strncmp(buf, "inv=", 4) == 0) {
      int v[16];
      int n = tu_parse_ints(buf + 4, v, 16);
      for (int i = 0; i < n && i < 16; i++) {
        if (v[i] < 0) v[i] = 0;
        if (v[i] > 99) v[i] = 99;
        tu_inv[i] = (uint8_t)v[i];
      }
    } else if (buf[0] == 't' && strlen(buf) >= 4 && buf[1] >= '0' && buf[1] <= '3' && buf[2] == '=') {
      int i = buf[1] - '0';
      int v[6];
      if (tu_parse_ints(buf + 3, v, 6) >= 6) {
        tu_tiere[i].art = (uint8_t)((v[0] < 0 || v[0] > 2) ? 0 : v[0]);
        tu_tiere[i].gef = (uint8_t)(v[1] ? 1 : 0);
        tu_tiere[i].prod = (uint8_t)(v[2] ? 1 : 0);
        tu_tiere[i].extra = (uint8_t)((v[3] < 0) ? 0 : v[3]);
        tu_tiere[i].x = (int8_t)v[4];
        tu_tiere[i].y = (int8_t)v[5];
      }
    } else if (strlen(buf) >= 4 && buf[0] == 'r' && buf[3] == '=' &&
               buf[1] >= '0' && buf[1] <= '9' && buf[2] >= '0' && buf[2] <= '9') {
      int y = (buf[1] - '0') * 10 + (buf[2] - '0');
      if (y >= 0 && y < TU_H && (int)strlen(buf + 4) >= TU_W * 10) {
        const char* p = buf + 4;
        for (int x = 0; x < TU_W; x++) {
          int g = tu_hbyte(p); p += 2;
          int crop = tu_hbyte(p); p += 2;
          int grow = tu_hbyte(p); p += 2;
          int fl = tu_hbyte(p); p += 2;
          int obj = tu_hbyte(p); p += 2;
          if (g < 0 || crop < 0 || grow < 0 || fl < 0 || obj < 0) break;
          tu_map[y][x].g = (uint8_t)(g > 5 ? 0 : g);
          tu_map[y][x].crop = (uint8_t)(crop > 6 ? 0 : crop);
          tu_map[y][x].grow = (uint8_t)grow;
          tu_map[y][x].flags = (uint8_t)fl;
          tu_map[y][x].obj = (uint8_t)(obj > 9 ? 0 : obj);
        }
        rows++;
      }
    }
  }
  f.close();
  sd_bus_freigeben();
  if (rows != TU_H) return false;
  if (tu_haus < 1 || tu_haus > 3) tu_haus = 1;
  if (tu_kanne_lv < 1) tu_kanne_lv = 1;
  if (tu_kanne_lv > 3) tu_kanne_lv = 3;
  if (tu_hacke < 1) tu_hacke = 1;
  if (tu_hacke > 3) tu_hacke = 3;
  if (tu_wasser < 0) tu_wasser = 0;
  if (tu_wasser > tu_kanne_max()) tu_wasser = tu_kanne_max();
  if (tu_energie < 0) tu_energie = 0;
  if (tu_energie > tu_emax()) tu_energie = tu_emax();
  if (tu_tool < 0 || tu_tool > 3) tu_tool = 0;
  if (tu_saat < 1 || tu_saat > 6) tu_saat = 1;
  if (tu_dir < 0 || tu_dir > 3) tu_dir = 2;
  if (tu_minute < 0 || tu_minute > 24 * 60) tu_minute = 6 * 60;
  if (tu_tag < 1) tu_tag = 1;
  if (tu_geld < 0) tu_geld = 0;
  tu_spieler_befreien();
  tu_dirty = false;
  tu_save_ms = millis();
  tu_scr = TU_SCR_WELT;
  Serial.println("Turino: geladen");
  return true;
}

// ----------------------------------------------------------------------------
//  Oeffentliche API (Hauptprogramm)
// ----------------------------------------------------------------------------
void turino_spiel_starten() {
  if (!tu_laeuft) {
    tu_cache_init();
    if (!tu_laden()) tu_neues_spiel();
    tu_laeuft = true;
    tu_sek = millis();
    tu_anim_ms = millis();
    tu_scr = TU_SCR_WELT;
  }
  tu_alles_zeichnen();
}

void turino_spiel_verlassen() {
  if (!tu_laeuft) return;
  tu_dirty = true;
  tu_speichern();
  tu_laeuft = false;
}

void turino_tick_ausfuehren() {
  if (!tu_laeuft) return;
  unsigned long jetzt = millis();
  if (tu_scr == TU_SCR_WELT) {
    if (jetzt - tu_sek >= 1000) {
      unsigned long schritte = (jetzt - tu_sek) / 1000;
      if (schritte > 5) schritte = 5;
      tu_sek += schritte * 1000;
      tu_minute += (int)schritte * TU_MIN_PRO_SEK;
      if (tu_minute >= 24 * 60) {
        tu_tag_beenden(true);
        tu_speichern();
        tu_alles_zeichnen();
        return;
      }
      tu_info_zeichnen();
    }
  } else {
    tu_sek = jetzt;
  }
  bool tiere = false;
  for (int i = 0; i < 4; i++) if (tu_tiere[i].art) tiere = true;
  if (tiere && tu_scr == TU_SCR_WELT && jetzt - tu_anim_ms >= 500) {
    tu_anim_ms = jetzt;
    tu_frame_anim ^= 1;
    tu_welt_zeichnen();
  }
  if (tu_hinweis_bis && jetzt > tu_hinweis_bis) {
    tu_hinweis_bis = 0;
    if (tu_scr == TU_SCR_WELT) tu_info_zeichnen();
  }
  if (tu_dirty && jetzt - tu_save_ms > 8000) tu_speichern();
}

void turino_touch_behandeln() {
  if (!tu_laeuft) return;
  int id = tu_btn_hit();
  if (tu_scr == TU_SCR_WELT && id < 0 && touch_y >= TU_WELT_Y && touch_y < TU_WELT_Y + TU_WELT_H) {
    int tx = tu_cam_x() + touch_x / 32;
    int ty = tu_cam_y() + (touch_y - TU_WELT_Y) / 32;
    int sdx = tx - tu_px;
    int sdy = ty - tu_py;
    if (sdx == 0 && sdy == 0) return;
    int adx = sdx < 0 ? -sdx : sdx;
    int ady = sdy < 0 ? -sdy : sdy;
    int mx = 0, my = 0;
    if (adx >= ady) mx = (sdx > 0) ? 1 : -1;
    else my = (sdy > 0) ? 1 : -1;
    tu_schritt(mx, my);
    return;
  }
  if (id < 0) return;
  if (id == TU_B_L) { tu_schritt(-1, 0); return; }
  if (id == TU_B_R) { tu_schritt(1, 0); return; }
  if (id == TU_B_U) { tu_schritt(0, -1); return; }
  if (id == TU_B_D) { tu_schritt(0, 1); return; }
  if (id == TU_B_OK) { tu_ok(); return; }
  if (id == TU_B_TOOL) { tu_tool_weiter(); return; }
  if (id == TU_B_BAG) { tu_scr = TU_SCR_INV; tu_alles_zeichnen(); return; }
  if (id == TU_B_CLOSE) {
    tu_scr = (tu_scr == TU_SCR_SELL) ? tu_verk_zurueck : TU_SCR_WELT;
    tu_alles_zeichnen();
    return;
  }
  if (id == TU_B_PAGE) { tu_shop_seite ^= 1; tu_alles_zeichnen(); return; }
  if (id == TU_B_SELL) { tu_verk_zurueck = TU_SCR_SHOP; tu_scr = TU_SCR_SELL; tu_alles_zeichnen(); return; }
  if (id == TU_B_FEED) { tu_fuettern(); tu_alles_zeichnen(); return; }
  if (id == TU_B_PICK) { tu_sammeln(); tu_alles_zeichnen(); return; }
  if (id == TU_B_NEW) {
    tu_dialog_oeffnen(TU_DLG_NEU, 0, "Neues Spiel?", "Der Speicherstand wird geloescht.");
    return;
  }
  if (id == TU_B_UP) { if (tu_scroll > 0) tu_scroll--; tu_alles_zeichnen(); return; }
  if (id == TU_B_DN) { tu_scroll++; tu_alles_zeichnen(); return; }
  if (id == TU_B_YES) { tu_dialog_ja(); return; }
  if (id == TU_B_NO) { tu_dialog_nein(); return; }
  if (id >= 1000 && id < 1100) { tu_inv_tipp(id - 1000); return; }
  if (id >= 1100 && id < 1200) { tu_shop_tipp(id - 1100); return; }
  if (id >= 1200 && id < 1300) {
    int i = id - 1200;
    if (i >= 0 && i < tu_sell_n) { tu_verkaufen_item(tu_sell_ids[i], false); tu_alles_zeichnen(); }
    return;
  }
  if (id >= 1300 && id < 1400) {
    int i = id - 1300;
    if (i >= 0 && i < tu_sell_n) { tu_verkaufen_item(tu_sell_ids[i], true); tu_alles_zeichnen(); }
    return;
  }
}
