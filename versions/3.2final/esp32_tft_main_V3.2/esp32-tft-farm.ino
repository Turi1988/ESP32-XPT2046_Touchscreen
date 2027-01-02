// ============================================================================
//  SPIEL: TURINO  (spiel_aktiv == SPIEL_TURINO)
//  Port des Pygame-Spiels auf das TuriOS TFT mit 320x240 Display.
//  Welt: 60x80 Hof, 10x5 Kacheln sichtbar; Stadt, Wald und 7 Hoehlenebenen.
//  Bedienung: Tippen / Steuerkreuz bewegt; OK nutzt Werkzeug oder interagiert.
//  Es gibt 11 Saaten, 4 Tierarten, Jahreszeiten, Wetter, Handwerk,
//  Lieferauftraege, Freundschaften, Dekoration und 3 SD-Spielstaende.
//
//  Texturen (SD): /texturen/turino/textures/<name>.bmp oder .raw
//    4 Bytes Breite/Hoehe uint16 LE, dann RGB565 LE; 32x32 = 2052 Bytes.
//    Magenta 0xF81F ist transparent. Ersatzgrafik ist eingebaut.
//  Spielstaende: /turino/save1.txt bis save3.txt; Gebietskarten als .bin.
// ============================================================================

#define TU_W            60
#define TU_H            80
#define TU_ITEM_N       57
#define TU_TIER_N       32
#define TU_CROP_N       11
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
#define TU_TOOL_AXT     4
#define TU_TOOL_SPITZ   5
#define TU_TOOL_ANGEL   6

#define TU_SCR_WELT     0
#define TU_SCR_INV      1
#define TU_SCR_SHOP     2
#define TU_SCR_SELL     3
#define TU_SCR_STALL    4
#define TU_SCR_DLG      5
#define TU_SCR_CRAFT    6
#define TU_SCR_MAP      7
#define TU_SCR_QUEST    8
#define TU_SCR_NPC      9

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
#define TU_B_MAP        18
#define TU_B_CRAFT      19
#define TU_B_TRAVEL     20
#define TU_B_PAGE2      21
#define TU_B_QUEST      22
#define TU_B_SLEEP      23
#define TU_B_HAY        24
#define TU_B_SLOT_PREV  25
#define TU_B_SLOT_NEXT  26

#define TU_O_SILO       10
#define TU_O_KUECHE     11
#define TU_O_WEBSTUHL   12
#define TU_O_SPRINKLER  13
#define TU_O_LATERNE    14
#define TU_O_BANK       15
#define TU_O_STUMPF     16
#define TU_O_UNKRAUT    17
#define TU_O_HOEHLE     18
#define TU_O_BRUECKE    19
#define TU_O_BRETT      20
#define TU_O_SCHMIEDE   21
#define TU_O_HAENDLER   22
#define TU_O_MINE       23
#define TU_O_TEICH      24
#define TU_O_TREPPE     25
#define TU_O_NPC        26
#define TU_O_PILZ       27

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
  uint16_t alter;
  uint8_t zufrieden;
  uint8_t name;
  uint8_t gebuerstet;
};

struct TuBtn {
  int16_t x, y, w, h, id;
};

struct TuRow {
  int8_t kind; // 0 Hacke, 1 Kanne, 2 Sichel, 3 Item
  int8_t id;
};

struct TuOrder {
  uint8_t item, qty, days, who;
  uint16_t reward;
};

struct TuCacheE {
  char name[16];
  uint16_t* px;
  uint16_t frame;
  uint8_t flags; // bit0 belegt, bit1 geladen
  uint32_t fehler_ms;
};

static const uint8_t TU_TAGE[TU_CROP_N + 1] = { 0, 4, 6, 5, 4, 5, 5, 7, 3, 5, 4, 3 };
// Bitmaske Fruehling/Sommer/Herbst/Winter der Python-Daten.
static const uint8_t TU_SAISON[TU_CROP_N + 1] = { 0, 7, 6, 5, 5, 6, 3, 4, 7, 7, 5, 3 };
static const uint8_t TU_FRUCHT_TAGE[4] = { 10,12,14,11 };
static const uint8_t TU_FRUCHT_SAISON[4] = { 4,4,2,6 };
static const uint16_t TU_KAUF[TU_ITEM_N] = {
  0,10,20,15,12,22,24,30,5,18,14,12,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,25,350,15,80,60,20,80,90,100,85,0,0,0,0,0,0,0,0,0,0,0,0
};
static const uint16_t TU_VERK[TU_ITEM_N] = {
  0,0,0,0,0,0,0,0,0,0,0,0,25,45,35,30,52,60,90,8,42,32,28,
  5,4,40,70,120,180,18,45,55,80,40,150,25,0,15,80,60,20,40,45,50,42,25,30,22,28,60,45,35,30,60,120,200,25
};
static const char* const TU_INAME[TU_ITEM_N] = {
  "", "Weizensaat", "Maissaat", "Kartoffelsaat", "Karottensaat", "Tomatensaat", "Erdbeersaat", "Kuerbissaat", "Grassaat", "Kohlsaat", "Zwiebelsaat", "Salatsaat",
  "Weizen", "Mais", "Kartoffeln", "Karotten", "Tomaten", "Erdbeeren", "Kuerbis", "Gras", "Kohl", "Zwiebeln", "Salat",
  "Holz", "Stein", "Milch", "Wolle", "Kaese", "Garn", "Ei", "Ziegenmilch", "Brot", "Eintopf", "Saft", "Stoff", "Duenger", "Sprinkler", "Blumen", "Laterne", "Sitzbank", "Zierzaun", "Apfelsetzling", "Birnensetzling", "Kirschsetzling", "Pflaumensetzling", "Apfel", "Birne", "Kirschen", "Pflaumen", "Forelle", "Karpfen", "Barsch", "Kupfererz", "Eisenerz", "Golderz", "Edelstein", "Pilz"
};
static const char* const TU_IDESC[TU_ITEM_N] = {
  "", "Auf gepfluegten Boden saeen.", "Auf gepfluegten Boden saeen.", "Auf gepfluegten Boden saeen.", "Auf gepfluegten Boden saeen.", "Auf gepfluegten Boden saeen.", "Auf gepfluegten Boden saeen.", "Auf gepfluegten Boden saeen.", "Grassaat fuer Futter.", "Auf gepfluegten Boden saeen.", "Auf gepfluegten Boden saeen.", "Auf gepfluegten Boden saeen.",
  "Ernte. Kiste oder Laden.", "Ernte. Kiste oder Laden.", "Ernte. Kiste oder Laden.", "Ernte. Kiste oder Laden.", "Ernte. Kiste oder Laden.", "Ernte. Kiste oder Laden.", "Ernte. Kiste oder Laden.", "Tierfutter / Verkauf.", "Ernte. Kiste oder Laden.", "Ernte. Kiste oder Laden.", "Ernte. Kiste oder Laden.",
  "Material zum Bauen.", "Material zum Bauen.", "Kuhprodukt.", "Schafprodukt.", "Aus Milch verarbeitet.", "Aus Wolle verarbeitet.", "Huhnprodukt.", "Ziegenprodukt.", "Handwerk / Verkauf.", "Handwerk / Verkauf.", "Handwerk / Verkauf.", "Handwerk / Verkauf.", "Beschleunigt Pflanzenwachstum.", "Giesst jede Nacht 3x3 Felder.", "Dekoration.", "Dekoration.", "Dekoration.", "Dekoration.", "Im Herbst pflanzen.", "Im Herbst pflanzen.", "Im Sommer pflanzen.", "Im Sommer/Herbst pflanzen.", "Obsternte.", "Obsternte.", "Obsternte.", "Obsternte.", "Angelertrag.", "Angelertrag.", "Angelertrag.", "Abbau-Erz.", "Abbau-Erz.", "Abbau-Erz.", "Seltenes Hoehlenfundstueck.", "Waldsammelgut."
};
static const char* const TU_KURZ[TU_CROP_N + 1] = { "", "Wz", "Ma", "Ka", "Kr", "To", "Eb", "Ku", "Gr", "Ko", "Zw", "Sa" };
static const int TU_SHOP_WAREN[] = { 1,2,3,4,5,6,7,8,9,10,11,19,41,42,43,44,35,36,37,38,39,40 };
static const int TU_SHOP_AUSBAU[] = { 100,101,108,109,102,103,104,105,106,107,110,111,112,113,114 };
static const int8_t TU_TIER_XY[4][2] = { { 28, 12 }, { 38, 12 }, { 45, 12 }, { 38, 14 } };

static TuTile tu_map[TU_H][TU_W];
static TuTier tu_tiere[TU_TIER_N];
static uint8_t tu_inv[TU_ITEM_N];
static int tu_geld = 500;
static int tu_tag = 1;
static int tu_jahr = 1;
static int tu_saison = 0;
static int tu_wetter = 0;
static int tu_minute = 6 * 60;
static int tu_energie = 80;
static int tu_haus = 1;
static int tu_hacke = 1;
static int tu_kanne_lv = 1;
static int tu_sichel_lv = 1;
static int tu_axt_lv = 1;
static int tu_spitz_lv = 1;
static int tu_wasser = 10;
static int tu_px = 9;
static int tu_py = 10;
static int tu_dir = 0;
static int tu_tool = 0;
static int tu_saat = 1;
static int tu_freund[5] = { 0,0,0,0,0 };
static uint16_t tu_quest_flags = 0;
static uint16_t tu_quests_done = 0;
static uint32_t tu_ernte = 0;
static uint32_t tu_aktionen = 0;
static uint16_t tu_stat_gepfluegt = 0;
static uint16_t tu_stat_gesaet = 0;
static uint16_t tu_stat_gegossen = 0;
static uint16_t tu_stat_verkauft = 0;
static uint16_t tu_stat_fisch = 0;
static uint16_t tu_stat_erz = 0;
static uint16_t tu_stat_orders = 0;
static uint16_t tu_stat_talks = 0;
static uint16_t tu_stat_gifts = 0;
static uint16_t tu_stat_love_gifts = 0;
static uint16_t tu_stat_bday_gifts = 0;
static uint8_t tu_social_talk = 0;
static uint8_t tu_social_gift = 0;
static uint8_t tu_rank_flags[5] = { 0,0,0,0,0 };
static TuOrder tu_orders[3] = {};
static int tu_npc_who = -1;
static int tu_npc_mode = 0;
static int tu_auftragsmodus = 0;
static uint8_t tu_platz_item = 0;
static int tu_tier_level[4] = { 1,1,1,1 };
static int tu_buerste_lv = 1;
static int tu_tier_ansicht = -1;
static int tu_silo_stufe = 1;
static int tu_heu = 0;
static int tu_kuese = 0;
static bool tu_partner = false;
static int tu_partner_who = -1;
static int tu_mapart = 0; // 0 Hof, 1 Stadt, 2 Wald, 3 Hoehle
static int tu_hoehlen_etage = 1;
static int tu_verk_scroll = 0;
static int tu_slot = 1;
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
static TuRow tu_rows[TU_ITEM_N + 3];
static int tu_row_n = 0;
static TuBtn tu_btns[24];
static int tu_btn_n = 0;
static uint16_t tu_comp[32 * 32];
static uint16_t tu_notfall_pixel[1024];
static int tu_cache_n = 0;
static TuCacheE tu_ce[TU_CACHE_N];
static uint16_t tu_frame_id = 1;

static bool tu_speichern();
static bool tu_laden();
static void tu_alles_zeichnen();

static uint16_t tu_c(int r, int g, int b) { return tft.color565(r, g, b); }

static int tu_emax() {
  if (tu_haus >= 3) return 160;
  if (tu_haus == 2) return 130;
  return 100;
}
static int tu_stapel() {
  if (tu_haus >= 3) return 99;
  if (tu_haus == 2) return 40;
  return 20;
}
static int tu_kanne_max() {
  static const int cap[5] = { 15,30,45,80,120 };
  int lv = tu_kanne_lv;
  if (lv < 1) lv = 1;
  if (lv > 5) lv = 5;
  return cap[lv - 1];
}
static bool tu_im(int x, int y) {
  return x >= 0 && y >= 0 && x < TU_W && y < TU_H;
}
static bool tu_obj_solid(uint8_t o) {
  return o == TU_O_BAUM || o == TU_O_FELS || o == TU_O_ZAUN || o == TU_O_BRUNNEN ||
         o == TU_O_KISTE || o == TU_O_HAUS || o == TU_O_STALL || o == TU_O_SHOP ||
         o == TU_O_SILO || o == TU_O_KUECHE || o == TU_O_WEBSTUHL || o == TU_O_SPRINKLER ||
         o == TU_O_LATERNE || o == TU_O_BANK || o == TU_O_STUMPF || o == TU_O_HOEHLE ||
         o == TU_O_BRUECKE || o == TU_O_BRETT || o == TU_O_SCHMIEDE || o == TU_O_HAENDLER ||
         o == TU_O_MINE || o == TU_O_TEICH || o == TU_O_TREPPE || o == TU_O_NPC;
}
static int tu_tier_an(int x, int y) {
  for (int i = 0; i < TU_TIER_N; i++) {
    if (tu_tiere[i].art && tu_tiere[i].x == x && tu_tiere[i].y == y) return i;
  }
  return -1;
}
static int tu_tier_zahl(int art) {
  int n = 0;
  for (int i = 0; i < TU_TIER_N; i++) if (tu_tiere[i].art == art) n++;
  return n;
}
static int tu_stall_kap(int art) {
  static const int cap[3] = { 4,6,8 };
  int idx = art == 1 ? 0 : (art == 3 ? 2 : 1);
  int lv = tu_tier_level[idx];
  if (lv < 1) lv = 1;
  if (lv > 3) lv = 3;
  return cap[lv - 1];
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
  if (crop < 1 || crop > TU_CROP_N) return 0;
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
  // Ufer und Angelstellen an der Westseite des grossen Hofs.
  for (int y = 1; y < TU_H - 1; y++) {
    for (int x = 1; x <= 4; x++) {
      if ((y % 7) < 3) { tu_map[y][x].g = TU_G_WASSER; tu_map[y][x].obj = 0; }
    }
    if ((y % 7) >= 3) tu_set_o(5, y, TU_O_ZAUN);
  }
  // Wohnhaus, Silo und drei Stallbereiche wie im Python-Neustart.
  for (int y = 1; y <= 6; y++) for (int x = 12; x <= 17; x++) tu_set_o(x, y, TU_O_HAUS);
  tu_set_o(14, 7, TU_O_HAUS);
  for (int y = 2; y <= 7; y++) for (int x = 20; x <= 22; x++) tu_set_o(x, y, TU_O_SILO);
  for (int y = 2; y <= 8; y++) for (int x = 26; x <= 31; x++) tu_set_o(x, y, TU_O_STALL);
  for (int y = 2; y <= 8; y++) for (int x = 35; x <= 40; x++) tu_set_o(x, y, TU_O_STALL);
  for (int y = 2; y <= 8; y++) for (int x = 43; x <= 48; x++) tu_set_o(x, y, TU_O_STALL);
  // Freie Flaeche des Hofs, Einfahrt und feste Gebaeudepunkte.
  for (int x = 9; x <= 50; x++) if (x < 29 || x > 32) tu_set_o(x, 70, TU_O_ZAUN);
  for (int y = 15; y <= 69; y++) {
    if (y < 37 || y > 39) { tu_set_o(9, y, TU_O_ZAUN); tu_set_o(50, y, TU_O_ZAUN); }
  }
  tu_set_o(16, 9, TU_O_BRUNNEN);
  tu_set_o(33, 10, TU_O_BRUNNEN);
  tu_set_o(47, 10, TU_O_BRUNNEN);
  tu_set_o(24, 8, TU_O_KISTE);
  tu_set_o(12, 28, TU_O_KUECHE);
  tu_set_o(12, 30, TU_O_STALL);
  tu_set_o(12, 32, TU_O_WEBSTUHL);
  tu_set_o(18, 10, TU_O_SHOP);
  tu_set_o(15, 8, TU_O_BRETT);
  tu_set_o(18, 8, TU_O_HAENDLER);
  for (int x = 10; x <= 49; x++) tu_set_g(x, 12, TU_G_WEG);
  for (int y = 9; y <= 14; y++) tu_set_g(25, y, TU_G_WEG);
  for (int y = 15; y <= 69; y++) {
    for (int x = 10; x <= 49; x++) {
      uint32_t h = (uint32_t)(x * 73856093UL) ^ (uint32_t)(y * 19349663UL);
      if ((h % 101) < 5 && !tu_map[y][x].obj) tu_map[y][x].obj = TU_O_UNKRAUT;
    }
  }
  for (int x = 10; x <= 50; x += 8) {
    tu_set_o(x, 9, TU_O_BAUM);
    tu_set_o(x, 14, TU_O_BAUM);
  }
  // Kleine Waldkante und Sammelressourcen ausserhalb des Felds.
  for (int y = 18; y < 68; y += 6) tu_set_o(7, y, TU_O_BAUM);
  for (int x = 12; x < 49; x += 11) tu_set_o(x, 74, TU_O_FELS);
  tu_set_o(54, 60, TU_O_HOEHLE);
  tu_set_o(54, 59, TU_O_BRUECKE);
}

static int tu_map_index(int art, int etage) {
  return art == 3 ? 2 + constrain(etage, 1, 7) : art;
}
static void tu_map_pfad(int art, int etage, char* out, size_t n) {
  snprintf(out, n, "/turino/slot%d_map%d.bin", tu_slot, tu_map_index(art, etage));
}
static void tu_slot_maps_leeren() {
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  char path[48];
  for (int i = 0; i < 10; i++) {
    snprintf(path, sizeof(path), "/turino/slot%d_map%d.bin", tu_slot, i);
    SD.remove(path);
  }
  sd_bus_freigeben();
}
static void tu_gebiet_erzeugen(int art, int etage) {
  if (art == 0) { tu_welt_erzeugen(); return; }
  memset(tu_map, 0, sizeof(tu_map));
  for (int y = 0; y < TU_H; y++) for (int x = 0; x < TU_W; x++) tu_map[y][x].g = art == 3 ? TU_G_ERDE : TU_G_GRAS;
  if (art == 1) {
    for (int x = 2; x < TU_W - 2; x++) { tu_set_g(x, 20, TU_G_WEG); tu_set_g(x, 40, TU_G_WEG); }
    for (int y = 18; y <= 42; y++) tu_set_g(4, y, TU_G_WEG);
    for (int x = 6; x <= 14; x++) tu_set_o(x, 17, TU_O_SHOP);
    for (int x = 22; x <= 29; x++) tu_set_o(x, 17, TU_O_SCHMIEDE);
    for (int x = 39; x <= 47; x++) tu_set_o(x, 17, TU_O_HAENDLER);
    tu_set_o(4, 40, TU_O_BRUECKE);
    tu_set_o(55, 40, TU_O_BRUECKE);
    tu_set_o(12, 24, TU_O_BRETT);
    tu_set_o(12, 27, TU_O_NPC); tu_set_o(24, 27, TU_O_NPC); tu_set_o(34, 27, TU_O_NPC);
    tu_set_o(44, 27, TU_O_NPC); tu_set_o(48, 34, TU_O_NPC);
    for (int x = 10; x < 50; x += 8) tu_set_o(x, 30, TU_O_BANK);
    for (int x = 10; x < 50; x += 6) tu_set_o(x, 16, TU_O_LATERNE);
  } else if (art == 2) {
    for (int x = 25; x < 29; x++) for (int y = 2; y < TU_H - 2; y++) tu_map[y][x].g = TU_G_WASSER;
    for (int y = 0; y < TU_H; y += 3) {
      tu_set_o(10 + (y % 13), y, TU_O_BAUM);
      tu_set_o(34 + (y % 11), y, TU_O_BAUM);
      if (y % 4 == 0) tu_set_o(18 + (y % 7), y, TU_O_FELS);
      if (y % 5 == 0) tu_set_o(8 + (y % 9), y, TU_O_BLUME);
      if (y % 6 == 0) tu_set_o(22 + (y % 12), y + 1, TU_O_PILZ);
    }
    tu_set_o(4, 40, TU_O_BRUECKE);
    tu_set_o(50, 50, TU_O_HOEHLE);
    tu_set_o(18, 19, TU_O_TEICH);
  } else {
    for (int x = 0; x < TU_W; x++) { tu_set_o(x, 0, TU_O_FELS); tu_set_o(x, TU_H - 1, TU_O_FELS); }
    for (int y = 0; y < TU_H; y++) { tu_set_o(0, y, TU_O_FELS); tu_set_o(TU_W - 1, y, TU_O_FELS); }
    for (int y = 4; y < TU_H - 4; y += 7) for (int x = 5; x < TU_W - 5; x += 8) {
      if (random(100) < 70) tu_set_o(x + random(3), y + random(3), TU_O_FELS);
    }
    tu_set_o(3, 3, TU_O_TREPPE);
    if (etage < 7) tu_set_o(55, 74, TU_O_TREPPE);
    for (int y = 8; y < TU_H - 8; y += 15) tu_set_o(30, y, TU_O_MINE);
  }
}
static bool tu_map_speichern() {
  if (!sd_stand.mount_ok) return false;
  char path[48], tmp[52];
  tu_map_pfad(tu_mapart, tu_hoehlen_etage, path, sizeof(path));
  snprintf(tmp, sizeof(tmp), "%s.tmp", path);
  sd_bus_sichern();
  if (!SD.exists("/turino")) SD.mkdir("/turino");
  SD.remove(tmp);
  File f = SD.open(tmp, FILE_WRITE);
  if (!f) { sd_bus_freigeben(); return false; }
  size_t need = sizeof(tu_map);
  size_t wrote = f.write((const uint8_t*)tu_map, need);
  f.close();
  if (wrote != need) { SD.remove(tmp); sd_bus_freigeben(); return false; }
  SD.remove(path);
  bool ok = SD.rename(tmp, path);
  sd_bus_freigeben();
  return ok;
}
static bool tu_map_laden(int art, int etage) {
  if (!sd_stand.mount_ok) return false;
  char path[48]; tu_map_pfad(art, etage, path, sizeof(path));
  sd_bus_sichern();
  File f = SD.open(path, FILE_READ);
  if (!f) { sd_bus_freigeben(); return false; }
  bool ok = f.size() == sizeof(tu_map) && f.read((uint8_t*)tu_map, sizeof(tu_map)) == sizeof(tu_map);
  f.close(); sd_bus_freigeben();
  return ok;
}
static void tu_reisen(int art, int etage) {
  if (art < 0 || art > 3) return;
  if (etage < 1) etage = 1;
  if (etage > 7) etage = 7;
  tu_map_speichern();
  tu_mapart = art;
  if (art == 1) tu_quest_flags |= 1;
  if (art == 2) tu_quest_flags |= 2;
  if (art == 3) tu_quest_flags |= 4;
  if (art == 3) tu_hoehlen_etage = etage;
  if (!tu_map_laden(tu_mapart, tu_hoehlen_etage)) tu_gebiet_erzeugen(tu_mapart, tu_hoehlen_etage);
  if (art == 0) { tu_px = 14; tu_py = 8; tu_dir = 0; }
  else if (art == 1) { tu_px = 4; tu_py = 39; tu_dir = 2; }
  else if (art == 2) { tu_px = 4; tu_py = 39; tu_dir = 2; }
  else { tu_px = 3; tu_py = 4; tu_dir = 2; }
  tu_scr = TU_SCR_WELT;
  tu_dirty = true;
  tu_alles_zeichnen();
}

static void tu_state_defaults() {
  memset(tu_inv, 0, sizeof(tu_inv));
  memset(tu_tiere, 0, sizeof(tu_tiere));
  memset(tu_freund, 0, sizeof(tu_freund));
  memset(tu_tier_level, 0, sizeof(tu_tier_level));
  for (int i = 0; i < 4; i++) tu_tier_level[i] = 1;
  tu_welt_erzeugen();
  tu_geld = 500;
  tu_tag = 1;
  tu_jahr = 1;
  tu_saison = 0;
  tu_wetter = 0;
  tu_minute = 6 * 60;
  tu_haus = 1;
  tu_hacke = 1;
  tu_sichel_lv = 1;
  tu_axt_lv = 1;
  tu_spitz_lv = 1;
  tu_kanne_lv = 1;
  tu_wasser = tu_kanne_max();
  tu_energie = tu_emax();
  tu_px = 14;
  tu_py = 8;
  tu_dir = 0;
  tu_tool = TU_TOOL_HACKE;
  tu_saat = 1;
  tu_quest_flags = 0;
  tu_quests_done = 0;
  tu_ernte = 0;
  tu_aktionen = 0;
  tu_stat_gepfluegt = 0;
  tu_stat_gesaet = 0;
  tu_stat_gegossen = 0;
  tu_stat_verkauft = 0;
  tu_stat_fisch = 0;
  tu_stat_erz = 0;
  tu_stat_orders = 0;
  tu_stat_talks = 0;
  tu_stat_gifts = 0;
  tu_stat_love_gifts = 0;
  tu_stat_bday_gifts = 0;
  tu_social_talk = 0;
  tu_social_gift = 0;
  memset(tu_rank_flags, 0, sizeof(tu_rank_flags));
  memset(tu_orders, 0, sizeof(tu_orders));
  tu_npc_who = -1;
  tu_npc_mode = 0;
  tu_auftragsmodus = 0;
  tu_platz_item = 0;
  tu_tier_ansicht = -1;
  tu_silo_stufe = 1;
  tu_buerste_lv = 1;
  tu_heu = 0;
  tu_kuese = 0;
  tu_partner = false;
  tu_partner_who = -1;
  tu_mapart = 0;
  tu_hoehlen_etage = 1;
  tu_verk_scroll = 0;
  for (int i = 1; i <= TU_CROP_N; i++) tu_inv[i] = 5;
  for (int i = 41; i <= 44; i++) tu_inv[i] = 1;
  tu_scr = TU_SCR_WELT;
  tu_shop_seite = 0;
  tu_scroll = 0;
  tu_sel = 0;
  tu_frame_anim = 0;
  tu_hinweis_bis = 0;
  tu_dirty = true;
}
static void tu_neues_spiel() {
  tu_slot_maps_leeren();
  tu_state_defaults();
  tu_dirty = true;
  tu_hinweis_setzen("Willkommen in Turino!");
}

// ----------------------------------------------------------------------------
//  Sprites
// ----------------------------------------------------------------------------
static void tu_cache_init() {
  if (tu_cache_n) return;
  for (int i = 0; i < TU_CACHE_N; i++) {
    // Platz fuer WLAN und laufende Systemfunktionen lassen.
    if (i > 0 && ESP.getFreeHeap() < 48 * 1024 + 2048) break;
    uint16_t* px = i == 0 ? tu_notfall_pixel : (uint16_t*)malloc(1024 * sizeof(uint16_t));
    if (!px) break;
    tu_ce[i].px = px;
    tu_ce[i].name[0] = 0;
    tu_ce[i].flags = 0;
    tu_ce[i].frame = 0;
    tu_cache_n++;
  }
  Serial.printf("Turino: %d Sprite-Puffer bereit\n", tu_cache_n);
}

static void tu_cache_frei() {
  for (int i = 0; i < tu_cache_n; ++i) {
    if (i > 0) free(tu_ce[i].px);
    tu_ce[i] = {};
  }
  tu_cache_n = 0;
}

// 32x32, unkomprimiertes 24-Bit-BMP. Magenta wird als TU_MAG uebernommen.
static bool tu_bmp_lesen(File& f, uint16_t* dst) {
  uint8_t hdr[54];
  if (f.read(hdr, sizeof(hdr)) != sizeof(hdr) || hdr[0] != 'B' || hdr[1] != 'M') return false;
  uint32_t offset = (uint32_t)hdr[10] | ((uint32_t)hdr[11] << 8) |
                    ((uint32_t)hdr[12] << 16) | ((uint32_t)hdr[13] << 24);
  uint32_t dib = (uint32_t)hdr[14] | ((uint32_t)hdr[15] << 8) |
                 ((uint32_t)hdr[16] << 16) | ((uint32_t)hdr[17] << 24);
  int32_t w = (int32_t)((uint32_t)hdr[18] | ((uint32_t)hdr[19] << 8) |
                        ((uint32_t)hdr[20] << 16) | ((uint32_t)hdr[21] << 24));
  int32_t h = (int32_t)((uint32_t)hdr[22] | ((uint32_t)hdr[23] << 8) |
                        ((uint32_t)hdr[24] << 16) | ((uint32_t)hdr[25] << 24));
  uint16_t planes = (uint16_t)hdr[26] | ((uint16_t)hdr[27] << 8);
  uint16_t bpp = (uint16_t)hdr[28] | ((uint16_t)hdr[29] << 8);
  uint32_t kompression = (uint32_t)hdr[30] | ((uint32_t)hdr[31] << 8) |
                         ((uint32_t)hdr[32] << 16) | ((uint32_t)hdr[33] << 24);
  if (dib < 40 || w != 32 || (h != 32 && h != -32) || planes != 1 ||
      bpp != 24 || kompression != 0 || offset < 54 ||
      f.size() < offset + 3072UL || !f.seek(offset)) return false;
  uint8_t zeile[96];
  for (int row = 0; row < 32; row++) {
    if (f.read(zeile, sizeof(zeile)) != sizeof(zeile)) return false;
    int y = h < 0 ? row : 31 - row;
    for (int x = 0; x < 32; x++) {
      dst[y * 32 + x] = tft.color565(zeile[x * 3 + 2], zeile[x * 3 + 1], zeile[x * 3]);
    }
  }
  return true;
}

// 1 = ok, 0 = fehlt, -1 = keine SD
static int tu_sprite_lesen(const char* name, uint16_t* dst) {
  if (!sd_stand.mount_ok) return -1;
  char pfad[64];
  sd_bus_sichern();
  snprintf(pfad, sizeof(pfad), "/texturen/turino/textures/%s.bmp", name);
  File bmp = SD.open(pfad, FILE_READ);
  if (bmp) {
    bool ok = tu_bmp_lesen(bmp, dst);
    bmp.close();
    if (ok) { sd_bus_freigeben(); return 1; }
  }
  // RAW bleibt als Rueckfall fuer fehlende oder ungueltige BMPs erhalten.
  snprintf(pfad, sizeof(pfad), "/texturen/turino/textures/%s.raw", name);
  File f = SD.open(pfad, FILE_READ);
  // Alte SD-Installationen werden weiter akzeptiert.
  if (!f) {
    snprintf(pfad, sizeof(pfad), "/texturen/turino/sprites/turino/%s.raw", name);
    f = SD.open(pfad, FILE_READ);
  }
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
  if (!name || !name[0] || !tu_cache_n) return nullptr;
  for (int i = 0; i < tu_cache_n; i++) {
    if ((tu_ce[i].flags & 1) && strcmp(tu_ce[i].name, name) == 0) {
      tu_ce[i].frame = tu_frame_id;
      if (tu_ce[i].flags & 2) return tu_ce[i].px;
      if (millis() - tu_ce[i].fehler_ms < 5000UL) return nullptr;
      tu_ce[i].flags = 0;
      break;
    }
  }
  int slot = -1;
  for (int i = 0; i < tu_cache_n; i++) {
    if (!(tu_ce[i].flags & 1)) { slot = i; break; }
  }
  if (slot < 0) {
    uint16_t alt = 0xFFFF;
    for (int i = 0; i < tu_cache_n; i++) {
      if (tu_ce[i].frame != tu_frame_id && (slot < 0 || tu_ce[i].frame < alt)) {
        alt = tu_ce[i].frame;
        slot = i;
      }
    }
  }
  // Auch bei mehr als TU_CACHE_N verschiedenen Kacheln pro Bild laden.
  // Aufrufer kopieren die Pixel vor dem naechsten Cache-Zugriff.
  if (slot < 0) {
    static int ersatz = 0;
    slot = ersatz;
    ersatz = (ersatz + 1) % tu_cache_n;
  }
  int rc = tu_sprite_lesen(name, tu_ce[slot].px);
  if (rc < 0) return nullptr;
  if (rc == 0) {
    static unsigned long letzte_meldung = 0;
    unsigned long jetzt = millis();
    if (!letzte_meldung || jetzt - letzte_meldung >= 2000UL) {
      Serial.printf("Turino: Sprite nicht lesbar: %s\n", name);
      letzte_meldung = jetzt;
    }
  }
  strncpy(tu_ce[slot].name, name, 15);
  tu_ce[slot].name[15] = 0;
  tu_ce[slot].frame = tu_frame_id;
  tu_ce[slot].flags = (rc == 1) ? 3 : 1;
  tu_ce[slot].fehler_ms = millis();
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
}

static void tu_fallback_crop(int crop, int st) {
  uint16_t leaf = tu_c(54, 140, 48);
  uint16_t leaf2 = tu_c(90, 170, 60);
  uint16_t fruit = tu_c(220, 180, 40);
  if (crop == 1) fruit = tu_c(230, 200, 80);
  else if (crop == 2) fruit = tu_c(238, 220, 60);
  else if (crop == 3) fruit = tu_c(170, 120, 60);
  else if (crop == 4) fruit = tu_c(238, 132, 45);
  else if (crop == 5) fruit = tu_c(220, 65, 55);
  else if (crop == 6) fruit = tu_c(226, 55, 90);
  else if (crop == 7) fruit = tu_c(238, 137, 42);
  else if (crop == 8) fruit = tu_c(90, 200, 80);
  else if (crop == 9) fruit = tu_c(90, 170, 70);
  else if (crop == 10) fruit = tu_c(220, 190, 90);
  else fruit = tu_c(120, 200, 90);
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
    if (crop == 1) { tu_rect(12, 8, 2, 14, fruit); tu_rect(16, 6, 2, 16, fruit); tu_rect(20, 9, 2, 13, fruit); }
    else if (crop == 2) { tu_rect(15, 6, 3, 16, leaf); tu_rect(11, 13, 4, 6, fruit); tu_rect(18, 11, 4, 6, fruit); }
    else if (crop == 7) tu_ellipse(16, 20, 7, 5, fruit);
    else if (crop == 8) { tu_rect(13, 11, 3, 13, leaf); tu_rect(17, 8, 3, 16, leaf2); }
    else if (crop == 9) { tu_ellipse(16, 18, 8, 7, leaf); tu_ellipse(16, 17, 5, 5, leaf2); }
    else if (crop == 10) { tu_ellipse(16, 21, 5, 6, fruit); tu_rect(15, 12, 2, 7, leaf); }
    else if (crop == 11) { tu_ellipse(16, 18, 8, 6, leaf); tu_rect(15, 8, 2, 10, leaf2); }
    else if (crop == 6) tu_ellipse(16, 20, 7, 5, fruit);
    else if (crop == 4) tu_ellipse(16, 22, 4, 3, fruit);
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
  } else if (obj == TU_O_SILO) {
    tu_rect(8, 9, 16, 19, tu_c(150, 164, 170));
    tu_ellipse(16, 9, 8, 4, tu_c(185, 196, 198));
    tu_rect(10, 15, 12, 2, tu_c(110, 125, 135));
    tu_rect(10, 22, 12, 2, tu_c(110, 125, 135));
  } else if (obj == TU_O_KUECHE || obj == TU_O_WEBSTUHL) {
    tu_rect(5, 14, 22, 14, tu_c(132, 88, 52));
    tu_rect(3, 10, 26, 5, tu_c(188, 60, 54));
    tu_rect(12, 18, 8, 10, tu_c(238, 210, 120));
  } else if (obj == TU_O_SPRINKLER) {
    tu_rect(14, 12, 4, 14, tu_c(128, 160, 185));
    tu_rect(8, 10, 16, 3, tu_c(160, 195, 220));
    tu_pix(8, 8, tu_c(80, 180, 240)); tu_pix(23, 8, tu_c(80, 180, 240));
  } else if (obj == TU_O_LATERNE) {
    tu_rect(14, 13, 4, 16, tu_c(62, 62, 68));
    tu_rect(10, 5, 12, 9, tu_c(236, 205, 95));
    tu_rect(12, 7, 8, 5, tu_c(255, 240, 170));
  } else if (obj == TU_O_BANK) {
    tu_rect(5, 13, 22, 5, tu_c(150, 96, 50));
    tu_rect(7, 18, 18, 4, tu_c(126, 78, 40));
    tu_rect(8, 22, 3, 7, tu_c(92, 60, 38)); tu_rect(21, 22, 3, 7, tu_c(92, 60, 38));
  } else if (obj == TU_O_STUMPF) {
    tu_rect(9, 16, 14, 12, tu_c(112, 72, 39));
    tu_ellipse(16, 16, 7, 4, tu_c(170, 125, 75));
  } else if (obj == TU_O_UNKRAUT) {
    tu_rect(14, 18, 3, 10, tu_c(45, 122, 48)); tu_rect(8, 14, 7, 3, tu_c(68, 148, 54));
    tu_rect(17, 11, 8, 3, tu_c(72, 156, 58));
  } else if (obj == TU_O_HOEHLE || obj == TU_O_MINE) {
    tu_ellipse(16, 18, 12, 10, tu_c(92, 82, 78));
    tu_ellipse(16, 18, 7, 7, tu_c(24, 20, 28));
  } else if (obj == TU_O_BRUECKE) {
    tu_rect(0, 9, 32, 14, tu_c(150, 104, 60));
    tu_rect(0, 12, 32, 2, tu_c(194, 146, 86)); tu_rect(0, 20, 32, 2, tu_c(112, 76, 46));
  } else if (obj == TU_O_BRETT) {
    tu_rect(7, 9, 18, 16, tu_c(152, 100, 54)); tu_rect(10, 12, 12, 9, tu_c(235, 220, 175));
  } else if (obj == TU_O_SCHMIEDE || obj == TU_O_HAENDLER) {
    tu_rect(5, 14, 22, 14, tu_c(154, 104, 64)); tu_rect(3, 10, 26, 5, tu_c(94, 86, 120));
  } else if (obj == TU_O_TREPPE) {
    tu_rect(8, 4, 4, 24, tu_c(166, 120, 72)); tu_rect(20, 4, 4, 24, tu_c(166, 120, 72));
    for (int y = 7; y < 28; y += 6) tu_rect(8, y, 16, 3, tu_c(210, 168, 102));
  } else if (obj == TU_O_TEICH) {
    tu_ellipse(16, 18, 12, 8, tu_c(50, 125, 190)); tu_ellipse(12, 16, 3, 1, tu_c(170, 220, 240));
  } else if (obj == TU_O_NPC) {
    tu_rect(11, 15, 10, 13, tu_c(92, 114, 200)); tu_ellipse(16, 10, 6, 6, tu_c(230, 184, 145));
    tu_rect(10, 5, 12, 3, tu_c(92, 56, 38));
  } else if (obj == TU_O_PILZ) {
    tu_rect(14, 17, 4, 10, tu_c(230, 220, 190)); tu_ellipse(16, 15, 10, 6, tu_c(190, 65, 55));
    tu_pix(12, 14, tu_c(245, 220, 190)); tu_pix(19, 16, tu_c(245, 220, 190));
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
  } else if (art == 2) {
    tu_ellipse(16, 18 + bob, 10, 7, tu_c(248, 248, 248));
    tu_ellipse(12, 14, 4, 3, tu_c(248, 248, 248));
    tu_ellipse(20, 15, 4, 3, tu_c(248, 248, 248));
    tu_ellipse(24, 18, 4, 3, tu_c(40, 40, 40));
    tu_rect(10, 23, 2, 4, tu_c(40, 40, 40));
    tu_rect(20, 23, 2, 4, tu_c(40, 40, 40));
  } else if (art == 3) {
    tu_ellipse(16, 18 + bob, 8, 7, tu_c(244, 238, 216));
    tu_ellipse(22, 14, 5, 5, tu_c(244, 238, 216));
    tu_ellipse(24, 15, 1, 1, tu_c(30, 30, 30));
    tu_rect(10, 23, 2, 4, tu_c(210, 170, 45)); tu_rect(18, 23, 2, 4, tu_c(210, 170, 45));
    tu_ellipse(27, 17, 2, 1, tu_c(220, 100, 60));
  } else {
    tu_ellipse(16, 18 + bob, 9, 7, tu_c(210, 210, 198));
    tu_ellipse(22, 14, 5, 5, tu_c(210, 210, 198));
    tu_rect(23, 8, 2, 5, tu_c(140, 140, 130)); tu_rect(10, 23, 2, 4, tu_c(65, 65, 58));
    tu_rect(19, 23, 2, 4, tu_c(65, 65, 58));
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

static const char* tu_boden_name(uint8_t g, int x, int y) {
  switch (g) {
    case TU_G_ERDE: return "g_erde";
    case TU_G_PFLUG: return "g_pflug";
    case TU_G_NASS: return "g_nass";
    case TU_G_WASSER: return "g_wasser";
    case TU_G_WEG: return "g_weg";
    case TU_G_GRAS: break;
    default: return "g_gras";
  }
  // Stabile Verteilung ohne Aenderung der gespeicherten Karte.
  uint32_t h = (uint32_t)x * 73856093UL ^ (uint32_t)y * 19349663UL;
  h ^= h >> 13;
  h *= 1274126177UL;
  h ^= h >> 16;
  unsigned v = h % 100;
  int variante = v < 55 ? 0 : (v < 85 ? 1 : 2);
  static const char* const wiesen[3][3] = {
    { "g_gras_hof_0", "g_gras_hof_1", "g_gras_hof_2" },
    { "g_gras_stadt_0", "g_gras_stadt_1", "g_gras_stadt_2" },
    { "g_gras_wald_0", "g_gras_wald_1", "g_gras_wald_2" }
  };
  return tu_mapart >= 0 && tu_mapart <= 2 ? wiesen[tu_mapart][variante] : "g_gras";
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
    case TU_O_SILO: return "silo";
    case TU_O_KUECHE: return "kueche";
    case TU_O_WEBSTUHL: return "webstuhl";
    case TU_O_SPRINKLER: return "sprinkler";
    case TU_O_LATERNE: return "laterne";
    case TU_O_BANK: return "bank";
    case TU_O_STUMPF: return "stumpf";
    case TU_O_UNKRAUT: return "unkraut";
    case TU_O_HOEHLE: return "hoehle";
    case TU_O_BRUECKE: return "bruecke";
    case TU_O_BRETT: return "brett";
    case TU_O_SCHMIEDE: return "schmiede";
    case TU_O_HAENDLER: return "haendler";
    case TU_O_MINE: return "mine";
    case TU_O_TEICH: return "teich";
    case TU_O_TREPPE: return "treppe";
    case TU_O_NPC: return "npc";
    case TU_O_PILZ: return "pilz";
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

// Uebergaenge auf der Wiesenseite zu Erde, Wegen und Wasser.
static uint16_t tu_boden_mischen(uint16_t a, uint16_t b, int gewicht) {
  int r = (((a >> 11) & 31) * (4 - gewicht) + ((b >> 11) & 31) * gewicht) / 4;
  int g = (((a >> 5) & 63) * (4 - gewicht) + ((b >> 5) & 63) * gewicht) / 4;
  int bl = ((a & 31) * (4 - gewicht) + (b & 31) * gewicht) / 4;
  return (uint16_t)((r << 11) | (g << 5) | bl);
}
static void tu_boden_kanten(int tx, int ty) {
  static const int dx[4] = { -1, 1, 0, 0 };
  static const int dy[4] = { 0, 0, -1, 1 };
  for (int seite = 0; seite < 4; seite++) {
    int nx = tx + dx[seite], ny = ty + dy[seite];
    if (!tu_im(nx, ny) || tu_map[ny][nx].g == TU_G_GRAS) continue;
    uint16_t* nachbar = tu_sprite(tu_boden_name(tu_map[ny][nx].g, nx, ny));
    if (!nachbar) continue;
    for (int k = 0; k < 32; k++) {
      uint32_t h = (uint32_t)k * 2654435761UL ^ (uint32_t)tx * 73856093UL ^
                   (uint32_t)ty * 19349663UL ^ (uint32_t)seite * 83492791UL;
      h ^= h >> 16;
      int tiefe = 2 + h % 3;
      for (int d = 0; d < tiefe; d++) {
        int x = seite == 0 ? d : (seite == 1 ? 31 - d : k);
        int y = seite == 2 ? d : (seite == 3 ? 31 - d : k);
        int bx = seite == 0 ? 31 - d : (seite == 1 ? d : k);
        int by = seite == 2 ? 31 - d : (seite == 3 ? d : k);
        int gewicht = ((tiefe - d) * 4 + tiefe - 1) / (tiefe + 1);
        int i = y * 32 + x;
        tu_comp[i] = tu_boden_mischen(tu_comp[i], nachbar[by * 32 + bx], gewicht);
      }
    }
  }
}

// Zaunverbindungen zu den vier direkt benachbarten Feldern.
// Bitfolge: Nord, Ost, Sued, West.
static int tu_zaun_maske(int x, int y) {
  static const int dx[4] = { 0, 1, 0, -1 };
  static const int dy[4] = { -1, 0, 1, 0 };
  int maske = 0;
  for (int i = 0; i < 4; ++i) {
    int nx = x + dx[i], ny = y + dy[i];
    if (tu_im(nx, ny) && tu_map[ny][nx].obj == TU_O_ZAUN) maske |= 1 << i;
  }
  return maske;
}

static const char* tu_zaun_name(int maske) {
  static const char* const namen[16] = {
    "zaun", "zaun_n", "zaun_e", "zaun_ne",
    "zaun_s", "zaun_senkrecht", "zaun_se", "zaun_nes",
    "zaun_w", "zaun_nw", "zaun_waagrecht", "zaun_new",
    "zaun_sw", "zaun_nsw", "zaun_esw", "zaun_nesw"
  };
  return namen[maske & 15];
}

static void tu_fallback_zaun(int maske) {
  if (!maske) { tu_fallback_obj(TU_O_ZAUN); return; }
  uint16_t holz = tu_c(150, 104, 58), dunkel = tu_c(96, 63, 34);
  if (maske & 1) { tu_rect(14, 0, 4, 17, dunkel); tu_rect(15, 0, 2, 17, holz); }
  if (maske & 2) { tu_rect(16, 13, 16, 5, dunkel); tu_rect(16, 14, 16, 2, holz); }
  if (maske & 4) { tu_rect(14, 16, 4, 16, dunkel); tu_rect(15, 16, 2, 16, holz); }
  if (maske & 8) { tu_rect(0, 13, 16, 5, dunkel); tu_rect(0, 14, 16, 2, holz); }
  tu_rect(13, 8, 6, 16, dunkel);
  tu_rect(14, 9, 3, 14, holz);
}

static void tu_tile_push(int tx, int ty, int sx, int sy) {
  TuTile& t = tu_map[ty][tx];
  uint16_t* sp = tu_sprite(tu_boden_name(t.g, tx, ty));
  if (!sp && t.g == TU_G_GRAS) sp = tu_sprite("g_gras");
  if (sp) memcpy(tu_comp, sp, 2048);
  else tu_fallback_boden(t.g);
  if (t.g == TU_G_GRAS) tu_boden_kanten(tx, ty);
  if (t.crop) {
    char nm[12];
    int st = tu_stufe_vis(t.crop, t.grow);
    snprintf(nm, sizeof(nm), "c%d_%d", t.crop, st);
    uint16_t* cs = tu_sprite(nm);
    if (cs) tu_comp_key(cs);
    else tu_fallback_crop(t.crop, st);
  }
  if (t.obj == TU_O_ZAUN) {
    int maske = tu_zaun_maske(tx, ty);
    uint16_t* zaun = tu_sprite(tu_zaun_name(maske));
    if (!zaun && maske == 10) zaun = tu_sprite("zaun");
    if (zaun) tu_comp_key(zaun);
    else tu_fallback_zaun(maske);
  } else if (t.obj) {
    const char* on = tu_obj_name(t.obj);
    if (t.obj == TU_O_BAUM && (t.flags & 2)) {
      static const char* const base[4] = { "baum_apfel", "baum_birne", "baum_kirsche", "baum_pflaume" };
      static const char* const reif[4] = { "baum_apfel_r", "baum_birne_r", "baum_kirsche_r", "baum_pflaume_r" };
      int art = (t.flags >> 2) & 3;
      on = (t.flags & 16) ? reif[art] : base[art];
    }
    uint16_t* os = on ? tu_sprite(on) : nullptr;
    if (os) tu_comp_key(os);
    else tu_fallback_obj(t.obj);
  }
  int ai = tu_tier_an(tx, ty);
  if (ai >= 0) {
    static const char* const a0[4] = { "kuh0", "schaf0", "huhn0", "ziege0" };
    static const char* const a1[4] = { "kuh1", "schaf1", "huhn1", "ziege1" };
    int art = tu_tiere[ai].art;
    const char* an = art >= 1 && art <= 4 ? (tu_frame_anim ? a1[art - 1] : a0[art - 1]) : nullptr;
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
  // tu_comp enthaelt native RGB565-Werte aus BMP, RAW und Zeichenroutinen.
  bool swap_alt = tft.getSwapBytes();
  tft.setSwapBytes(true);
  tft.pushImage(sx, sy, 32, 32, tu_comp);
  tft.setSwapBytes(swap_alt);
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
  static const char* saisons[4] = { "Fr", "So", "He", "Wi" };
  snprintf(b, sizeof(b), "J%d %s T%d", tu_jahr, saisons[tu_saison & 3], tu_tag);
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
  const char* wx = tu_wetter == 1 ? "Regen" : (tu_wetter == 2 ? "Schnee" : "Sonne");
  x += tft.drawString(wx, x, y, 1) + 5;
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
    else if (tu_tool == TU_TOOL_SAAT) snprintf(tool, sizeof(tool), "Saat %s", (tu_saat >= 1 && tu_saat <= TU_CROP_N) ? TU_KURZ[tu_saat] : "?");
    else if (tu_tool == TU_TOOL_AXT) snprintf(tool, sizeof(tool), "Axt %d", tu_axt_lv);
    else if (tu_tool == TU_TOOL_SPITZ) snprintf(tool, sizeof(tool), "Spitz %d", tu_spitz_lv);
    else snprintf(tool, sizeof(tool), "Angel");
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
  else if (tu_tool == TU_TOOL_SAAT) snprintf(tool, sizeof(tool), "Saat%s", (tu_saat >= 1 && tu_saat <= TU_CROP_N) ? TU_KURZ[tu_saat] : "?");
  else if (tu_tool == TU_TOOL_AXT) snprintf(tool, sizeof(tool), "Axt%d", tu_axt_lv);
  else if (tu_tool == TU_TOOL_SPITZ) snprintf(tool, sizeof(tool), "Spitz%d", tu_spitz_lv);
  else snprintf(tool, sizeof(tool), "Angel");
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
  for (int id = 1; id < TU_ITEM_N; id++) {
    if (!tu_inv[id]) continue;
    if (tu_row_n >= TU_ITEM_N + 3) break;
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
  tu_titel(tu_npc_mode == 1 ? "Geschenk auswaehlen" : "Tasche");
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
    else if (r.id >= 0 && r.id < TU_ITEM_N) desc = TU_IDESC[r.id];
  }
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(tu_c(190, 200, 180), bg);
  tft.drawString(desc, 8, 176, 1);
  if (tu_hinweis_an()) {
    tft.setTextColor(tu_c(255, 220, 140), bg);
    tft.drawString(tu_hinweis, 8, 188, 1);
  }
  tu_knopf(8, 206, 68, 26, "Zurueck", TU_B_CLOSE, false);
  if (tu_npc_mode != 1) {
    tu_knopf(80, 206, 62, 26, "Karte", TU_B_MAP, false);
    tu_knopf(146, 206, 62, 26, "Aufgaben", TU_B_QUEST, false);
    tu_knopf(214, 206, 98, 26, "Neues Spiel", TU_B_NEW, false);
  }
}

static int tu_preis_id(int id) {
  if (id >= 1 && id < TU_ITEM_N) return TU_KAUF[id];
  if (id == 100) return 800;   // Kuh
  if (id == 101) return 500;   // Schaf
  if (id == 108) return 120;   // Huhn
  if (id == 109) return 650;   // Ziege
  if (id == 102) return (tu_kanne_lv == 1) ? 150 : (tu_kanne_lv == 2 ? 300 : (tu_kanne_lv == 3 ? 600 : 1200));
  if (id == 103) return (tu_hacke == 1) ? 150 : (tu_hacke == 2 ? 300 : (tu_hacke == 3 ? 600 : 1200));
  if (id == 104) return (tu_haus == 1) ? 800 : 2000;
  if (id == 105) return (tu_sichel_lv == 1) ? 150 : (tu_sichel_lv == 2 ? 300 : (tu_sichel_lv == 3 ? 600 : 1200));
  if (id == 106) return (tu_axt_lv == 1) ? 300 : 800;
  if (id == 107) return (tu_spitz_lv == 1) ? 300 : 800;
  if (id == 110) return tu_silo_stufe == 1 ? 600 : 1500;
  if (id == 114) return 150 * tu_buerste_lv;
  if (id >= 111 && id <= 113) {
    int lv = tu_tier_level[id - 111];
    return lv == 1 ? 800 : 2000;
  }
  return -1;
}
static bool tu_kauf_moeglich(int id, bool hinweis) {
  if (id >= 1 && id < TU_ITEM_N) {
    if (TU_KAUF[id] <= 0) return false;
    if (tu_inv[id] >= tu_stapel()) {
      if (hinweis) tu_hinweis_setzen("Lager voll.");
      return false;
    }
    return true;
  }
  if (id == 100 || id == 101 || id == 108 || id == 109) {
    int art = id == 100 ? 1 : (id == 101 ? 2 : (id == 108 ? 3 : 4));
    int n = tu_tier_zahl(art);
    int cap = tu_stall_kap(art);
    if ((art == 2 || art == 4) && tu_tier_zahl(2) + tu_tier_zahl(4) >= cap) n = cap;
    if (n >= cap) { if (hinweis) tu_hinweis_setzen("Stallkapazitaet erreicht."); return false; }
    return true;
  }
  if (id == 102) return tu_kanne_lv < 5;
  if (id == 103) return tu_hacke < 5;
  if (id == 104) return tu_haus < 3;
  if (id == 105) return tu_sichel_lv < 5;
  if (id == 106) return tu_axt_lv < 3;
  if (id == 107) return tu_spitz_lv < 3;
  if (id == 110) return tu_silo_stufe < 3;
  if (id == 114) return tu_buerste_lv < 3;
  if (id >= 111 && id <= 113) {
    int lv = tu_tier_level[id - 111];
    int wood = lv == 1 ? 20 : 50, stone = lv == 1 ? 0 : 20;
    if (lv >= 3) return false;
    if (tu_inv[23] < wood || tu_inv[24] < stone) {
      if (hinweis) tu_hinweis_setzen("Fuer den Stallausbau fehlen Holz oder Stein.");
      return false;
    }
    return true;
  }
  return false;
}
static void tu_kauf_name(int id, char* buf, int n) {
  if (id >= 1 && id < TU_ITEM_N) { snprintf(buf, n, "%s", TU_INAME[id]); return; }
  if (id == 100) { snprintf(buf, n, "Kuh"); return; }
  if (id == 101) { snprintf(buf, n, "Schaf"); return; }
  if (id == 108) { snprintf(buf, n, "Huhn"); return; }
  if (id == 109) { snprintf(buf, n, "Ziege"); return; }
  if (id == 102) { snprintf(buf, n, "Kanne Stufe %d", tu_kanne_lv + 1); return; }
  if (id == 103) { snprintf(buf, n, "Hacke Stufe %d", tu_hacke + 1); return; }
  if (id == 104) { snprintf(buf, n, "Haus Stufe %d", tu_haus + 1); return; }
  if (id == 105) { snprintf(buf, n, "Sense Stufe %d", tu_sichel_lv + 1); return; }
  if (id == 106) { snprintf(buf, n, "Axt Stufe %d", tu_axt_lv + 1); return; }
  if (id == 107) { snprintf(buf, n, "Spitzhacke Stufe %d", tu_spitz_lv + 1); return; }
  if (id == 110) { snprintf(buf, n, "Silo Stufe %d", tu_silo_stufe + 1); return; }
  if (id == 111) { snprintf(buf, n, "Kuhstall Stufe %d", tu_tier_level[0] + 1); return; }
  if (id == 112) { snprintf(buf, n, "Schafstall Stufe %d", tu_tier_level[1] + 1); return; }
  if (id == 113) { snprintf(buf, n, "Huehnerstall Stufe %d", tu_tier_level[2] + 1); return; }
  if (id == 114) { snprintf(buf, n, "Buerste Stufe %d", tu_buerste_lv + 1); return; }
  snprintf(buf, n, "?");
}
static int tu_shop_n() {
  if (tu_shop_seite < 3) return tu_shop_seite == 2 ? 8 : 7;
  return tu_shop_seite == 4 ? 8 : 7;
}
static int tu_shop_id(int idx) {
  if (idx < 0 || idx >= tu_shop_n()) return -1;
  if (tu_shop_seite < 3) return TU_SHOP_WAREN[tu_shop_seite * 7 + idx];
  return TU_SHOP_AUSBAU[(tu_shop_seite == 3 ? 0 : 7) + idx];
}
static void tu_shop_zeichnen() {
  const char* titel = tu_shop_seite < 3 ? "Laden  Saat & Hof" : (tu_shop_seite == 3 ? "Hof  Tiere & Ausbau" : "Hof  Werkzeuge & Staelle");
  tu_titel(titel);
  tu_btn_reset();
  int n = tu_shop_n();
  uint16_t bg = tu_bg();
  int row_h = n > 7 ? 16 : 18;
  int row_step = n > 7 ? 17 : 20;
  for (int i = 0; i < n; i++) {
    int id = tu_shop_id(i);
    int y = 46 + i * row_step;
    bool ok = tu_kauf_moeglich(id, false) && tu_geld >= tu_preis_id(id);
    uint16_t rowbg = ok ? tu_c(40, 58, 46) : tu_c(36, 40, 40);
    tft.fillRect(6, y, 308, row_h, rowbg);
    char name[28], line[48];
    tu_kauf_name(id, name, sizeof(name));
    if (id >= 111 && id <= 113 && tu_tier_level[id - 111] < 3) {
      int lv = tu_tier_level[id - 111];
      snprintf(line, sizeof(line), "%s %dG +%dH %dS", name, tu_preis_id(id), lv == 1 ? 20 : 50, lv == 1 ? 0 : 20);
    } else if (!tu_kauf_moeglich(id, false)) snprintf(line, sizeof(line), "%s   max", name);
    else snprintf(line, sizeof(line), "%s   %dG", name, tu_preis_id(id));
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(ok ? tu_c(236, 240, 230) : tu_c(140, 140, 130), rowbg);
    tft.drawString(line, 10, y + row_h / 2, 1);
    tu_btn_add(6, y, 308, row_h, 1100 + i);
  }
  tft.setTextDatum(TL_DATUM);
  if (tu_hinweis_an()) {
    tft.setTextColor(tu_c(255, 220, 140), bg);
    tft.drawString(tu_hinweis, 8, 188, 1);
  } else {
    char page[28]; snprintf(page, sizeof(page), "Seite %d/5 - Tippen kauft", tu_shop_seite + 1);
    tft.setTextColor(tu_c(180, 190, 170), bg);
    tft.drawString(page, 8, 188, 1);
  }
  tu_knopf(8, 206, 78, 26, "Weiter", TU_B_PAGE, false);
  tu_knopf(92, 206, 90, 26, "Verkaufen", TU_B_SELL, false);
  tu_knopf(230, 206, 82, 26, "Zurueck", TU_B_CLOSE, false);
}

static int tu_sell_ids[8];
static int tu_sell_n = 0;
static int tu_sell_gesamt = 0;
static void tu_sell_bauen() {
  tu_sell_n = 0;
  tu_sell_gesamt = 0;
  for (int id = 1; id < TU_ITEM_N; id++) {
    if (tu_inv[id] == 0 || TU_VERK[id] == 0) continue;
    if (tu_sell_gesamt++ < tu_verk_scroll) continue;
    if (tu_sell_n < 8) tu_sell_ids[tu_sell_n++] = id;
  }
  if (tu_verk_scroll >= tu_sell_gesamt) tu_verk_scroll = tu_sell_gesamt > 8 ? tu_sell_gesamt - 8 : 0;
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
    tft.drawString(tu_hinweis, 8, 184, 1);
  } else {
    char page[28]; snprintf(page, sizeof(page), "Verkauf %d-%d / %d", tu_verk_scroll + 1, tu_verk_scroll + tu_sell_n, tu_sell_gesamt);
    tft.setTextDatum(TL_DATUM); tft.setTextColor(tu_c(180, 190, 170), bg); tft.drawString(page, 8, 184, 1);
  }
  if (tu_verk_scroll > 0) tu_knopf(8, 206, 58, 26, "Hoch", TU_B_UP, false);
  if (tu_verk_scroll + 8 < tu_sell_gesamt) tu_knopf(72, 206, 58, 26, "Runter", TU_B_DN, false);
  tu_knopf(230, 206, 82, 26, "Zurueck", TU_B_CLOSE, false);
}

static void tu_tier_label(int idx, char* out, size_t n) {
  static const char* namen[12] = { "Berta", "Luna", "Rosi", "Frieda", "Emma", "Molly", "Wolke", "Flocke", "Heidi", "Klara", "Paula", "Milla" };
  static const char* arten[5] = { "", "Kuh", "Schaf", "Huhn", "Ziege" };
  if (idx < 0 || idx >= TU_TIER_N || !tu_tiere[idx].art) { snprintf(out, n, "Tier"); return; }
  TuTier& a = tu_tiere[idx];
  snprintf(out, n, "%s die %s", namen[a.name % 12], arten[a.art]);
}
static void tu_tier_buersten(int idx) {
  if (idx < 0 || idx >= TU_TIER_N || !tu_tiere[idx].art) return;
  TuTier& a = tu_tiere[idx];
  if (a.gebuerstet) { tu_hinweis_setzen("Heute schon gebuerstet."); return; }
  static const uint8_t bonus[3] = { 1,2,4 };
  int lv = constrain(tu_buerste_lv, 1, 3);
  a.zufrieden = (uint8_t)constrain((int)a.zufrieden + bonus[lv - 1], 0, 10);
  a.gebuerstet = 1;
  tu_hinweis_setzen("Das Tier geniesst die Pflege."); tu_dirty = true; led_fx_success();
}
static void tu_tier_produkt(int idx) {
  if (idx < 0 || idx >= TU_TIER_N || !tu_tiere[idx].art) return;
  TuTier& a = tu_tiere[idx];
  if (!a.prod) { tu_hinweis_setzen("Noch ist nichts bereit."); return; }
  int item = a.art == 1 ? 25 : (a.art == 2 ? 26 : (a.art == 3 ? 29 : 30));
  if (tu_inv[item] >= tu_stapel()) { tu_hinweis_setzen("Lager voll."); led_fx_fail(); return; }
  tu_inv[item]++; a.prod = 0;
  if (a.zufrieden < 10) a.zufrieden++;
  char b[48]; snprintf(b, sizeof(b), "+1 %s", TU_INAME[item]);
  tu_hinweis_setzen(b); tu_dirty = true; led_fx_success();
}
static void tu_tier_verkaufen(int idx) {
  if (idx < 0 || idx >= TU_TIER_N || !tu_tiere[idx].art) return;
  TuTier& a = tu_tiere[idx];
  static const uint16_t kauf[5] = { 0,800,500,120,650 };
  int preis = ((int)kauf[a.art] * (50 + 5 * constrain((int)a.zufrieden, 0, 10))) / 100;
  tu_geld += preis;
  if (tu_geld > 999999) tu_geld = 999999;
  char msg[48];
  snprintf(msg, sizeof(msg), "Tier verkauft: +%d G", preis);
  memset(&a, 0, sizeof(a)); tu_tier_ansicht = -1; tu_dirty = true;
  tu_hinweis_setzen(msg); led_fx_success();
}
static void tu_stall_zeichnen() {
  tu_titel(tu_tier_ansicht >= 0 ? "Tierpflege" : "Stall & Silo");
  tu_btn_reset();
  uint16_t bg = tu_bg();
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(tu_c(230, 236, 220), bg);
  char b[64];
  if (tu_tier_ansicht >= 0 && tu_tier_ansicht < TU_TIER_N && tu_tiere[tu_tier_ansicht].art) {
    TuTier& a = tu_tiere[tu_tier_ansicht];
    tu_tier_label(tu_tier_ansicht, b, sizeof(b)); tft.drawString(b, 8, 48, 1);
    snprintf(b, sizeof(b), "Alter %u Tage   Zufriedenheit %u/10", (unsigned)a.alter, (unsigned)a.zufrieden); tft.drawString(b, 8, 68, 1);
    snprintf(b, sizeof(b), "Futter: %s   Pflege: %s", a.gef ? "satt" : "hungrig", a.gebuerstet ? "heute erledigt" : "offen"); tft.drawString(b, 8, 88, 1);
    int item = a.art == 1 ? 25 : (a.art == 2 ? 26 : (a.art == 3 ? 29 : 30));
    snprintf(b, sizeof(b), "Produkt %s: %s", TU_INAME[item], a.prod ? "bereit" : "noch nicht bereit"); tft.drawString(b, 8, 108, 1);
    tu_knopf(8, 132, 96, 28, "Buersten", 536, false);
    tu_knopf(112, 132, 96, 28, a.prod ? "Produkt" : "Pruefen", 537, false);
    tu_knopf(216, 132, 96, 28, "Verkaufen", 538, false);
    if (tu_hinweis_an()) { tft.setTextColor(tu_c(255, 220, 140), bg); tft.drawString(tu_hinweis, 8, 180, 1); }
    tu_knopf(240, 206, 72, 26, "Zurueck", 539, false);
    return;
  }
  tu_tier_ansicht = -1;
  snprintf(b, sizeof(b), "Kuehe %d/%d  Schafe %d/%d", tu_tier_zahl(1), tu_stall_kap(1), tu_tier_zahl(2), tu_stall_kap(2));
  tft.drawString(b, 8, 48, 1);
  snprintf(b, sizeof(b), "Huhn %d/%d Ziege %d  Heu %d/%d", tu_tier_zahl(3), tu_stall_kap(3), tu_tier_zahl(4), tu_heu, tu_silo_stufe == 1 ? 100 : (tu_silo_stufe == 2 ? 200 : 400));
  tft.drawString(b, 8, 66, 1);
  int leben = 0, gef = 0, prod = 0;
  for (int i = 0; i < TU_TIER_N; i++) if (tu_tiere[i].art) { leben++; if (tu_tiere[i].gef) gef++; if (tu_tiere[i].prod) prod++; }
  snprintf(b, sizeof(b), "Gefuettert %d/%d   Produkte %d", gef, leben, prod); tft.drawString(b, 8, 84, 1);
  int pages = (leben + 2) / 3;
  if (pages < 1) pages = 1;
  if (tu_scroll >= pages) tu_scroll = pages - 1;
  snprintf(b, sizeof(b), "Tiere %d/%d", tu_scroll + 1, pages);
  tft.setTextColor(tu_c(180, 190, 170), bg); tft.drawString(b, 252, 48, 1);
  tu_knopf(274, 70, 38, 20, ">", TU_B_DN, false);
  tu_knopf(274, 94, 38, 20, "<", TU_B_UP, false);
  int ordinal = 0, visible = 0;
  for (int i = 0; i < TU_TIER_N && visible < 3; i++) {
    TuTier& a = tu_tiere[i]; if (!a.art) continue;
    if (ordinal++ < tu_scroll * 3) continue;
    char name[32], row[64]; tu_tier_label(i, name, sizeof(name));
    snprintf(row, sizeof(row), "%s  %uT  %u/10  %s%s", name, (unsigned)a.alter, (unsigned)a.zufrieden, a.gef ? "satt" : "Hunger", a.prod ? "  *" : "");
    tu_knopf(8, 112 + visible * 27, 258, 22, row, 503 + i, false); visible++;
  }
  if (!leben) { tft.setTextColor(tu_c(180, 190, 170), bg); tft.drawString("Im Hofladen kannst du Tiere kaufen.", 8, 124, 1); }
  if (tu_hinweis_an()) { tft.setTextColor(tu_c(255, 220, 140), bg); tft.drawString(tu_hinweis, 8, 184, 1); }
  tu_knopf(8, 206, 68, 26, "Fuettern", TU_B_FEED, false);
  tu_knopf(80, 206, 78, 26, "Heu lagern", TU_B_HAY, false);
  tu_knopf(162, 206, 72, 26, "Sammeln", TU_B_PICK, false);
  tu_knopf(240, 206, 72, 26, "Zurueck", TU_B_CLOSE, false);
}

static void tu_freund_add(int who, int punkte) {
  if (who < 0 || who >= 5) return;
  int alt = tu_freund[who];
  tu_freund[who] = constrain(alt + punkte, 0, 500);
  static const int grenze[3] = { 150, 300, 500 };
  static const int gold[3] = { 30, 60, 120 };
  for (int i = 0; i < 3; i++) {
    uint8_t bit = (uint8_t)(1U << i);
    if (tu_freund[who] >= grenze[i] && !(tu_rank_flags[who] & bit)) {
      tu_rank_flags[who] |= bit;
      tu_geld += gold[i];
      if (tu_geld > 999999) tu_geld = 999999;
    }
  }
}
static bool tu_npc_bday(int who) {
  static const uint8_t saison[5] = { 0,1,2,3,1 };
  static const uint8_t tag[5] = { 5,3,7,2,9 };
  return who >= 0 && who < 5 && tu_saison == saison[who] && tu_tag == tag[who];
}

static void tu_auftrag_fuellen() {
  static const uint8_t pool[] = { 12,13,14,15,16,17,18,23,24,25,26,27,28,29,30,49,50,51,56 };
  bool changed = false;
  for (int i = 0; i < 3; i++) {
    if (tu_orders[i].item) continue;
    int item = pool[random((int)(sizeof(pool) / sizeof(pool[0])))];
    int qty = (item == 23 || item == 24) ? 3 + random(4) : 1 + random(3);
    tu_orders[i].item = (uint8_t)item;
    tu_orders[i].qty = (uint8_t)qty;
    tu_orders[i].days = 3;
    tu_orders[i].who = (uint8_t)random(5);
    int reward = (TU_VERK[item] * qty * 3) / 2 + 10;
    tu_orders[i].reward = (uint16_t)(reward > 65535 ? 65535 : reward);
    changed = true;
  }
  if (changed) tu_dirty = true;
}
static void tu_auftrag_liefern(int i) {
  if (i < 0 || i >= 3 || !tu_orders[i].item) return;
  TuOrder& o = tu_orders[i];
  if (tu_inv[o.item] < o.qty) { tu_hinweis_setzen("Dafuer fehlen noch Waren im Beutel."); led_fx_fail(); return; }
  tu_inv[o.item] -= o.qty;
  tu_geld += o.reward;
  if (tu_geld > 999999) tu_geld = 999999;
  if (o.who < 5) tu_freund_add(o.who, 20);
  tu_stat_orders++;
  tu_orders[i] = {};
  tu_auftrag_fuellen();
  tu_hinweis_setzen("Auftrag geliefert! Belohnung und Freundschaft erhalten.");
  tu_dirty = true; led_fx_success();
}
static void tu_npc_talk() {
  if (tu_npc_who < 0 || tu_npc_who >= 5) return;
  uint8_t bit = (uint8_t)(1U << tu_npc_who);
  static const char* names[5] = { "Hanna", "Gero", "Mara", "Lotte", "Finn" };
  if (!(tu_social_talk & bit)) {
    tu_social_talk |= bit;
    tu_freund_add(tu_npc_who, 10);
    tu_stat_talks++;
    tu_quest_flags |= 8;
    tu_hinweis_setzen(tu_npc_bday(tu_npc_who) ? "Alles Gute zum Geburtstag! Freundschaft +30." : "Ein nettes Gespraech: Freundschaft +10.");
    if (tu_npc_bday(tu_npc_who)) tu_freund_add(tu_npc_who, 20);
  } else {
    char b[48]; snprintf(b, sizeof(b), "%s freut sich, dass du vorbeischaust.", names[tu_npc_who]); tu_hinweis_setzen(b);
  }
  tu_dirty = true;
}
static void tu_npc_geschenk(int item) {
  if (tu_npc_who < 0 || tu_npc_who >= 5 || item < 1 || item >= TU_ITEM_N || !tu_inv[item]) return;
  uint8_t bit = (uint8_t)(1U << tu_npc_who);
  if (tu_social_gift & bit) { tu_hinweis_setzen("Diese Person hat heute schon ein Geschenk bekommen."); return; }
  tu_social_gift |= bit;
  tu_inv[item]--;
  static const uint8_t love[5][3] = { {13,27,0}, {54,53,55}, {26,27,0}, {14,56,0}, {55,49,50} };
  static const uint8_t like[5][3] = { {12,14,25}, {52,24,23}, {25,19,28}, {12,13,28}, {56,51,13} };
  static const uint8_t hate[5][2] = { {24,23}, {56,26}, {53,0}, {24,0}, {14,0} };
  int taste = 0;
  for (int i = 0; i < 3; i++) if (love[tu_npc_who][i] == item && item) taste = 2;
  if (taste == 0) for (int i = 0; i < 3; i++) if (like[tu_npc_who][i] == item && item) taste = 1;
  if (taste == 0) for (int i = 0; i < 2; i++) if (hate[tu_npc_who][i] == item && item) taste = -1;
  int punkte = taste == 2 ? 50 : (taste == 1 ? 25 : (taste == -1 ? -30 : 10));
  bool birthday = tu_npc_bday(tu_npc_who);
  if (birthday && punkte > 0) { punkte *= 2; tu_stat_bday_gifts++; }
  if (taste == 2) tu_stat_love_gifts++;
  tu_stat_gifts++;
  tu_freund_add(tu_npc_who, punkte);
  tu_quest_flags |= 8;
  tu_npc_mode = 0; tu_scr = TU_SCR_NPC;
  tu_hinweis_setzen(birthday ? "Geburtstagsgeschenk! Freundschaft stark gestiegen." : "Geschenk angenommen. Freundschaft hat sich veraendert.");
  tu_dirty = true; led_fx_success();
}
static void tu_npc_zeichnen() {
  static const char* names[5] = { "Hanna", "Gero", "Mara", "Lotte", "Finn" };
  if (tu_npc_who < 0 || tu_npc_who >= 5) tu_npc_who = 0;
  tu_titel(names[tu_npc_who]); tu_btn_reset();
  char line[52];
  snprintf(line, sizeof(line), "Freundschaft %d / 500", tu_freund[tu_npc_who]);
  tft.setTextDatum(TL_DATUM); tft.setTextColor(tu_c(225, 230, 215), tu_bg());
  tft.drawString(line, 12, 50, 1);
  int h = tu_freund[tu_npc_who] / 50;
  if (h > 10) h = 10;
  snprintf(line, sizeof(line), "Herzen: %d / 10", h);
  tft.drawString(line, 12, 68, 1);
  tft.drawString("Ein Geschenk pro Person und Tag.", 12, 86, 1);
  if (tu_partner && tu_partner_who == tu_npc_who) tft.drawString("Das ist deine Partnerperson.", 12, 104, 1);
  if (tu_hinweis_an()) {
    tft.setTextColor(tu_c(255, 220, 140), tu_bg());
    tft.drawString(tu_hinweis, 12, 190, 1);
  }
  tu_knopf(12, 112, 296, 24, "Plaudern", 500, false);
  tu_knopf(12, 141, 296, 24, "Geschenk aus Tasche waehlen", 501, false);
  tu_knopf(12, 170, 296, 24, tu_partner ? "Partnerschaft bereits geschlossen" : "Partnerschaft (10 Herzen)", 502, false);
  tu_knopf(8, 206, 82, 26, "Zurueck", TU_B_CLOSE, false);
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

static const char* tu_karten_name(int art) {
  static const char* n[4] = { "Hof", "Stadt Turino", "Wald", "Hoehle" };
  return n[(art < 0 || art > 3) ? 0 : art];
}
static int tu_quest_fortschritt(int q) {
  switch (q) {
    case 0: return tu_stat_gepfluegt;
    case 1: return tu_stat_gesaet;
    case 2: return tu_stat_gegossen;
    case 3: return tu_ernte;
    case 4: return tu_stat_verkauft;
    case 5: return (tu_quest_flags & 1) ? 1 : 0;
    case 6: return (tu_quest_flags & 2) ? 1 : 0;
    case 7: return tu_tier_zahl(1) + tu_tier_zahl(2) + tu_tier_zahl(3) + tu_tier_zahl(4);
    case 8: return tu_stat_fisch;
    case 9: return tu_hoehlen_etage;
    case 10: return tu_aktionen >= 50 ? 5 : tu_aktionen / 10;
    case 11: return tu_freund[0] + tu_freund[1] + tu_freund[2] + tu_freund[3] + tu_freund[4] > 0 ? 1 : 0;
  }
  return 0;
}
static int tu_quest_ziel(int q) {
  static const uint8_t z[12] = { 1,1,3,1,1,1,1,1,1,2,5,1 };
  return q >= 0 && q < 12 ? z[q] : 1;
}
static void tu_quest_abholen(int q) {
  if (q < 0 || q >= 12) return;
  uint16_t bit = (uint16_t)(1U << q);
  if (tu_quests_done & bit) { tu_hinweis_setzen("Schon erledigt."); return; }
  if (tu_quest_fortschritt(q) < tu_quest_ziel(q)) { tu_hinweis_setzen("Aufgabe noch nicht geschafft."); led_fx_fail(); return; }
  tu_quests_done |= bit;
  tu_geld += 10 + q * 5;
  if (tu_geld > 999999) tu_geld = 999999;
  tu_hinweis_setzen("Aufgabe abgeschlossen! Belohnung erhalten.");
  led_fx_success(); tu_dirty = true;
}
static void tu_quest_zeichnen() {
  static const char* titel[12] = { "Erde vorbereiten", "Erste Saat", "Wasser geben", "Erste Ernte", "Erster Verkauf", "Besuch in Turino", "Waldspaziergang", "Erstes Tier", "Petri Heil", "Hoehle Ebene 2", "Fleissiger Hof", "Nette Nachbarn" };
  tu_titel(tu_auftragsmodus ? "Lieferauftraege" : "Aufgaben & Erfolge"); tu_btn_reset();
  if (tu_auftragsmodus) {
    tu_auftrag_fuellen();
    static const char* names[5] = { "Hanna", "Gero", "Mara", "Lotte", "Finn" };
    for (int i = 0; i < 3; i++) {
      TuOrder& o = tu_orders[i];
      int y = 58 + i * 40;
      uint16_t bg = tu_inv[o.item] >= o.qty ? tu_c(40, 58, 46) : tu_c(42, 46, 42);
      tft.fillRect(6, y, 308, 34, bg);
      char line[72];
      snprintf(line, sizeof(line), "%s: %dx %s  +%uG  %dT", names[o.who], o.qty, TU_INAME[o.item], o.reward, o.days);
      tft.setTextDatum(TL_DATUM); tft.setTextColor(tu_c(230, 236, 220), bg); tft.drawString(line, 10, y + 3, 1);
      snprintf(line, sizeof(line), "Im Beutel: %d    Zum Liefern tippen", tu_inv[o.item]);
      tft.drawString(line, 10, y + 18, 1);
      tu_btn_add(6, y, 308, 34, 420 + i);
    }
  } else {
    for (int i = 0; i < 8; i++) {
      int q = i + tu_scroll;
      if (q >= 12) break;
      int y = 44 + i * 18;
      uint16_t bg = tu_quests_done & (1U << q) ? tu_c(34, 52, 40) : tu_c(40, 50, 42);
      tft.fillRect(6, y, 308, 17, bg);
      char line[52];
      snprintf(line, sizeof(line), "%s  %d/%d  %s", titel[q], tu_quest_fortschritt(q), tu_quest_ziel(q),
               (tu_quests_done & (1U << q)) ? "OK" : (tu_quest_fortschritt(q) >= tu_quest_ziel(q) ? "+G" : "..."));
      tft.setTextDatum(ML_DATUM); tft.setTextColor(tu_c(230, 236, 220), bg); tft.drawString(line, 10, y + 8, 1);
      tu_btn_add(6, y, 308, 17, 400 + q);
    }
  }
  tu_knopf(8, 206, 80, 26, "Zurueck", TU_B_CLOSE, false);
  tu_knopf(94, 206, 110, 26, tu_auftragsmodus ? "Erfolge" : "Auftraege", 423, false);
  if (!tu_auftragsmodus) {
    tu_knopf(208, 206, 48, 26, "Hoch", TU_B_UP, false);
    tu_knopf(260, 206, 52, 26, "Runter", TU_B_DN, false);
  }
}
static void tu_karte_zeichnen() {
  tu_titel("Weltkarte & Reise"); tu_btn_reset();
  // Ein Pixel pro Kachel zeigt die gesamte aktuelle Region.
  tft.drawRect(7, 48, TU_W + 2, TU_H + 2, tu_c(100, 120, 90));
  for (int y = 0; y < TU_H; y++) for (int x = 0; x < TU_W; x++) {
    TuTile& t = tu_map[y][x];
    uint16_t color = t.g == TU_G_WASSER ? tu_c(48, 118, 188) : (t.g == TU_G_WEG ? tu_c(176, 154, 102) : (t.g == TU_G_PFLUG || t.g == TU_G_NASS ? tu_c(124, 82, 48) : tu_c(62, 132, 58)));
    if (t.obj == TU_O_HAUS || t.obj == TU_O_STALL || t.obj == TU_O_SILO || t.obj == TU_O_SHOP) color = tu_c(194, 110, 66);
    else if (t.obj == TU_O_BAUM || t.obj == TU_O_FELS || t.obj == TU_O_HOEHLE) color = tu_c(36, 76, 44);
    else if (t.obj == TU_O_NPC) color = tu_c(72, 118, 224);
    tft.drawPixel(8 + x, 49 + y, color);
  }
  if (tu_im(tu_px, tu_py)) tft.drawPixel(8 + tu_px, 49 + tu_py, tu_c(255, 240, 120));
  const char* subt = tu_karten_name(tu_mapart);
  tft.setTextDatum(TL_DATUM); tft.setTextColor(tu_c(225, 230, 215), tu_bg());
  tft.drawString("Aktuell:", 82, 48, 1); tft.drawString(subt, 125, 48, 1);
  tft.drawString("Reisen nach:", 82, 68, 1);
  const int ys[4] = { 87, 115, 143, 171 };
  for (int i = 0; i < 4; i++) {
    bool active = i == tu_mapart;
    tu_knopf(82, ys[i], 230, 23, tu_karten_name(i), 200 + i, active);
  }
  char slotline[28]; snprintf(slotline, sizeof(slotline), "Slot %d/3", tu_slot);
  tft.setTextDatum(TL_DATUM); tft.setTextColor(tu_c(190, 200, 180), tu_bg());
  tft.drawString(slotline, 10, 190, 1);
  tu_knopf(8, 206, 82, 26, "Zurueck", TU_B_CLOSE, false);
  tu_knopf(112, 206, 72, 26, "Slot -", TU_B_SLOT_PREV, false);
  tu_knopf(192, 206, 72, 26, "Slot +", TU_B_SLOT_NEXT, false);
}
static void tu_slot_wechslen(int delta) {
  if (tu_dirty) tu_speichern();
  tu_slot = ((tu_slot - 1 + delta + 3) % 3) + 1;
  if (!tu_laden()) {
    tu_neues_spiel();
    tu_speichern();
  }
  tu_scr = TU_SCR_MAP;
  tu_alles_zeichnen();
}
static void tu_craft_machen(int id) {
  static const uint8_t needA[7] = { 12,14,17,26,28,56,25 };
  static const uint8_t needB[7] = { 12,15,17,26,28,24,25 };
  static const uint8_t costA[7] = { 2,1,2,2,2,1,2 };
  static const uint8_t costB[7] = { 0,1,0,0,0,1,0 };
  static const uint8_t out[7] = { 31,32,33,28,34,35,27 };
  static const uint8_t amount[7] = { 1,1,1,2,1,2,1 };
  if (id < 0 || id >= 7) return;
  if (needA[id] == needB[id]) {
    if (tu_inv[needA[id]] < costA[id] + costB[id]) { tu_hinweis_setzen("Zutaten fehlen."); return; }
  } else if (tu_inv[needA[id]] < costA[id] || (costB[id] && tu_inv[needB[id]] < costB[id])) {
    tu_hinweis_setzen("Zutaten fehlen."); return;
  }
  if (tu_inv[out[id]] + amount[id] > tu_stapel()) { tu_hinweis_setzen("Lager voll."); return; }
  tu_inv[needA[id]] -= costA[id];
  if (costB[id]) tu_inv[needB[id]] -= costB[id];
  tu_inv[out[id]] += amount[id]; tu_aktionen++;
  tu_hinweis_setzen("Handwerk fertig."); led_fx_success(); tu_dirty = true;
}
static void tu_craft_zeichnen() {
  static const char* recipe[7] = { "Brot  (2 Weizen)", "Eintopf  (Kartoffel + Karotte)", "Saft  (2 Erdbeeren)", "Garn  (2 Wolle -> 2)", "Stoff  (2 Garn)", "Duenger  (Pilz + Stein -> 2)", "Kaese  (2 Milch)" };
  tu_titel("Kueche & Handwerk"); tu_btn_reset();
  for (int i = 0; i < 7; i++) {
    int y = 44 + i * 21;
    tu_knopf(10, y, 300, 18, recipe[i], 300 + i, false);
  }
  tft.setTextDatum(TL_DATUM); tft.setTextColor(tu_c(190, 200, 180), tu_bg());
  if (tu_partner && tu_partner_who >= 0) {
    static const char* names[5] = { "Hanna", "Gero", "Mara", "Lotte", "Finn" };
    char line[48]; snprintf(line, sizeof(line), "Partner: %s", names[tu_partner_who]);
    tft.drawString(line, 10, 194, 1);
  } else tft.drawString("Rezepte verwenden Zutaten aus der Tasche.", 10, 194, 1);
  tu_knopf(8, 206, 82, 26, "Zurueck", TU_B_CLOSE, false);
  tu_knopf(230, 206, 82, 26, "Schlafen", TU_B_SLEEP, false);
}

static void tu_alles_zeichnen() {
  int scr = (tu_scr == TU_SCR_DLG) ? tu_zurueck : tu_scr;
  if (scr == TU_SCR_WELT) { tu_welt_zeichnen(); tu_hud_zeichnen(); }
  else if (scr == TU_SCR_INV) tu_inv_zeichnen();
  else if (scr == TU_SCR_SHOP) tu_shop_zeichnen();
  else if (scr == TU_SCR_SELL) tu_sell_zeichnen();
  else if (scr == TU_SCR_STALL) tu_stall_zeichnen();
  else if (scr == TU_SCR_CRAFT) tu_craft_zeichnen();
  else if (scr == TU_SCR_MAP) tu_karte_zeichnen();
  else if (scr == TU_SCR_QUEST) tu_quest_zeichnen();
  else if (scr == TU_SCR_NPC) tu_npc_zeichnen();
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
  if (art < 1 || art > 4) return false;
  int count = tu_tier_zahl(art);
  if (count >= tu_stall_kap(art)) return false;
  if ((art == 2 || art == 4) && tu_tier_zahl(2) + tu_tier_zahl(4) >= tu_stall_kap(art)) return false;
  for (int i = 0; i < TU_TIER_N; i++) {
    if (tu_tiere[i].art) continue;
    tu_tiere[i].art = (uint8_t)art;
    tu_tiere[i].gef = 0;
    tu_tiere[i].prod = 0;
    tu_tiere[i].extra = 0;
    tu_tiere[i].alter = 0;
    tu_tiere[i].zufrieden = 10;
    uint8_t nameId = (uint8_t)random(12);
    for (int tries = 0; tries < 12; tries++) {
      bool used = false;
      for (int j = 0; j < TU_TIER_N; j++) if (j != i && tu_tiere[j].art && tu_tiere[j].name == nameId) used = true;
      if (!used) break;
      nameId = (uint8_t)((nameId + 1) % 12);
    }
    tu_tiere[i].name = nameId;
    tu_tiere[i].gebuerstet = 0;
    int bx = TU_TIER_XY[art - 1][0];
    int by = TU_TIER_XY[art - 1][1];
    tu_tiere[i].x = (int8_t)(bx + (count % 3));
    tu_tiere[i].y = (int8_t)(by + (count / 3));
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
  if (id >= 1 && id < TU_ITEM_N) {
    tu_inv[id]++;
    led_fx_success();
  } else if (id == 100) { tu_tier_add(1); tu_hinweis_setzen("Kuh gekauft."); led_fx_levelup(); }
  else if (id == 101) { tu_tier_add(2); tu_hinweis_setzen("Schaf gekauft."); led_fx_levelup(); }
  else if (id == 108) { tu_tier_add(3); tu_hinweis_setzen("Huhn gekauft."); led_fx_levelup(); }
  else if (id == 109) { tu_tier_add(4); tu_hinweis_setzen("Ziege gekauft."); led_fx_levelup(); }
  else if (id == 102) { tu_kanne_lv++; tu_wasser = tu_kanne_max(); tu_hinweis_setzen("Kanne verbessert."); led_fx_levelup(); }
  else if (id == 103) { tu_hacke++; tu_hinweis_setzen("Hacke verbessert."); led_fx_levelup(); }
  else if (id == 104) { tu_haus++; if (tu_energie > tu_emax()) tu_energie = tu_emax(); tu_hinweis_setzen("Haus ausgebaut."); led_fx_levelup(); }
  else if (id == 105) { tu_sichel_lv++; tu_hinweis_setzen("Sense verbessert."); led_fx_levelup(); }
  else if (id == 106) { tu_axt_lv++; tu_hinweis_setzen("Axt verbessert."); led_fx_levelup(); }
  else if (id == 107) { tu_spitz_lv++; tu_hinweis_setzen("Spitzhacke verbessert."); led_fx_levelup(); }
  else if (id == 110) { tu_silo_stufe++; tu_hinweis_setzen("Silo ausgebaut."); led_fx_levelup(); }
  else if (id == 114) { tu_buerste_lv++; tu_hinweis_setzen("Buerste verbessert."); led_fx_levelup(); }
  else if (id >= 111 && id <= 113) {
    int idx = id - 111, lv = tu_tier_level[idx];
    tu_inv[23] -= lv == 1 ? 20 : 50;
    if (lv > 1) tu_inv[24] -= 20;
    tu_tier_level[idx]++;
    tu_hinweis_setzen("Stall ausgebaut: mehr Tierplaetze."); led_fx_levelup();
  }
  if (tu_geld < 0) tu_geld = 0;
  tu_dirty = true;
}

static void tu_verkaufen_item(int item, bool alle) {
  if (item < 1 || item >= TU_ITEM_N) return;
  int preis = TU_VERK[item];
  if (preis <= 0 || tu_inv[item] <= 0) return;
  int n = alle ? tu_inv[item] : 1;
  tu_inv[item] = (uint8_t)(tu_inv[item] - n);
  tu_stat_verkauft += n;
  tu_geld += preis * n;
  if (tu_geld > 999999) tu_geld = 999999;
  tu_dirty = true;
  led_fx_success();
  char b[32];
  snprintf(b, sizeof(b), "+%d G", preis * n);
  tu_hinweis_setzen(b);
}

static void tu_fuettern() {
  int leben = tu_tier_zahl(1) + tu_tier_zahl(2) + tu_tier_zahl(3) + tu_tier_zahl(4);
  if (leben <= 0) { tu_hinweis_setzen("Keine Tiere im Stall."); led_fx_fail(); return; }
  int n = 0;
  for (int i = 0; i < TU_TIER_N; i++) {
    if (!tu_tiere[i].art || tu_tiere[i].gef) continue;
    if (tu_heu > 0) tu_heu--;
    else if (tu_inv[19] > 0) tu_inv[19]--;
    else break;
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
static void tu_heu_einlagern() {
  int cap = tu_silo_stufe == 1 ? 100 : (tu_silo_stufe == 2 ? 200 : 400);
  int frei = cap - tu_heu;
  if (frei <= 0 || tu_inv[19] <= 0) { tu_hinweis_setzen(frei <= 0 ? "Silo ist voll." : "Kein Gras zum Einlagern."); return; }
  int n = tu_inv[19] < frei ? tu_inv[19] : frei;
  tu_inv[19] -= n; tu_heu += n; tu_dirty = true;
  char b[40]; snprintf(b, sizeof(b), "%d Gras ins Silo gelegt.", n); tu_hinweis_setzen(b);
}

static void tu_sammeln() {
  int mengen[4] = { 0,0,0,0 }, voll = 0;
  for (int i = 0; i < TU_TIER_N; i++) {
    if (!tu_tiere[i].art || !tu_tiere[i].prod) continue;
    int art = tu_tiere[i].art;
    int id = art == 1 ? 25 : (art == 2 ? 26 : (art == 3 ? 29 : 30));
    if (tu_inv[id] >= tu_stapel()) { voll++; continue; }
    tu_inv[id]++;
    tu_tiere[i].prod = 0;
    mengen[art - 1]++;
  }
  int n = mengen[0] + mengen[1] + mengen[2] + mengen[3];
  if (!n) {
    tu_hinweis_setzen(voll ? "Lager voll." : "Nichts zu holen.");
    if (voll) led_fx_fail();
    return;
  }
  char b[48];
  snprintf(b, sizeof(b), "Produkte gesammelt: %d", n);
  tu_hinweis_setzen(b);
  led_fx_success();
  tu_dirty = true;
}

static void tu_tag_beenden_aktuell(bool crash) {
  int saisonmaske = 1 << (tu_saison & 3);
  // Erst alle Sprinklerfelder markieren, damit der Wachstumsschritt nicht von
  // der Reihenfolge abhängt, in der die Karte durchlaufen wird.
  for (int y = 0; y < TU_H; y++) for (int x = 0; x < TU_W; x++) {
    if (tu_map[y][x].obj != TU_O_SPRINKLER) continue;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
      int sx = x + dx, sy = y + dy;
      if (tu_im(sx, sy) && (tu_map[sy][sx].g == TU_G_PFLUG || tu_map[sy][sx].g == TU_G_NASS)) tu_map[sy][sx].flags |= 1;
    }
  }
  for (int y = 0; y < TU_H; y++) {
    for (int x = 0; x < TU_W; x++) {
      TuTile& t = tu_map[y][x];
      if (tu_wetter == 1 && (t.g == TU_G_PFLUG || t.g == TU_G_NASS)) {
        t.flags |= 1;
        t.g = TU_G_NASS;
      }
      if (t.crop) {
        if (!(TU_SAISON[t.crop] & saisonmaske)) {
          t.crop = 0; t.grow = 0; t.flags &= (uint8_t)~1;
        } else if ((t.flags & 1) && t.grow < 250) t.grow++;
        if ((t.flags & 32) && t.grow < 250) { t.grow++; t.flags &= (uint8_t)~32; }
      }
      if (t.obj == TU_O_BAUM && (t.flags & 2)) {
        int art = (t.flags >> 2) & 3;
        if (t.grow < TU_FRUCHT_TAGE[art]) t.grow++;
        if (t.grow >= TU_FRUCHT_TAGE[art] && (TU_FRUCHT_SAISON[art] & saisonmaske)) t.flags |= 16;
        else t.flags &= (uint8_t)~16;
      }
      t.flags &= (uint8_t)~1;
      if (t.g == TU_G_NASS) t.g = TU_G_PFLUG;
      if (t.obj == TU_O_UNKRAUT && random(100) < 20) t.obj = 0;
    }
  }
  for (int i = 0; i < TU_TIER_N; i++) {
    if (!tu_tiere[i].art) continue;
    if (tu_tiere[i].alter < 65535) tu_tiere[i].alter++;
    if (tu_tiere[i].gef) {
      if (tu_tiere[i].zufrieden < 10) tu_tiere[i].zufrieden++;
      if (tu_tiere[i].art == 1 || tu_tiere[i].art == 4) tu_tiere[i].prod = 1;
      else {
        tu_tiere[i].extra++;
        uint8_t intervall = tu_tiere[i].art == 2 ? 3 : 2;
        if (tu_tiere[i].extra >= intervall) { tu_tiere[i].prod = 1; tu_tiere[i].extra = 0; }
      }
    } else if (tu_tiere[i].zufrieden > 0) tu_tiere[i].zufrieden--;
    tu_tiere[i].gef = 0;
    tu_tiere[i].gebuerstet = 0;
  }
  tu_tag++;
  if (tu_tag > 28) {
    tu_tag = 1;
    tu_saison++;
    if (tu_saison > 3) { tu_saison = 0; tu_jahr++; }
  }
  if (tu_saison == 3) tu_wetter = random(100) < 50 ? 0 : 2;
  else tu_wetter = random(100) < 30 ? 1 : 0;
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
static void tu_tag_beenden(bool crash) {
  int alteArt = tu_mapart, alteEtage = tu_hoehlen_etage;
  if (alteArt != 0) {
    tu_map_speichern();
    tu_mapart = 0;
    if (!tu_map_laden(0, alteEtage)) tu_welt_erzeugen();
  }
  tu_tag_beenden_aktuell(crash);
  tu_social_talk = 0;
  tu_social_gift = 0;
  for (int i = 0; i < 3; i++) {
    if (tu_orders[i].item && tu_orders[i].days > 0) tu_orders[i].days--;
    if (tu_orders[i].item && tu_orders[i].days == 0) tu_orders[i] = {};
  }
  tu_auftrag_fuellen();
  if (alteArt != 0) {
    tu_map_speichern();
    tu_mapart = alteArt;
    tu_hoehlen_etage = alteEtage;
    if (!tu_map_laden(alteArt, alteEtage)) tu_gebiet_erzeugen(alteArt, alteEtage);
  }
  tu_dirty = true;
}

static int tu_pfluegen(int x, int y) {
  TuTile& t = tu_map[y][x];
  if (t.obj || t.crop) return 2;
  if (t.g != TU_G_GRAS && t.g != TU_G_ERDE) return 2;
  if (!tu_energie_zahlen(2)) return 0;
  t.g = TU_G_PFLUG;
  t.flags = (uint8_t)(t.flags & ~1);
  tu_stat_gepfluegt++; tu_aktionen++;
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
  tu_stat_gegossen++; tu_aktionen++;
  tu_dirty = true;
  return 1;
}
static int tu_saeen(int x, int y) {
  TuTile& t = tu_map[y][x];
  if (tu_saat < 1 || tu_saat > TU_CROP_N || tu_inv[tu_saat] <= 0) {
    tu_hinweis_setzen("Keine Samen dieser Sorte.");
    return 0;
  }
  if (t.obj || t.crop) return 2;
  if (t.g != TU_G_PFLUG && t.g != TU_G_NASS) return 2;
  if (!(TU_SAISON[tu_saat] & (1 << (tu_saison & 3)))) {
    tu_hinweis_setzen("Diese Saat passt nicht zur Jahreszeit."); return 0;
  }
  if (!tu_energie_zahlen(1)) return 0;
  tu_inv[tu_saat]--;
  tu_stat_gesaet++; tu_aktionen++;
  t.crop = (uint8_t)tu_saat;
  t.grow = 0;
  if (t.g == TU_G_NASS) t.flags = (uint8_t)(t.flags | 1);
  else t.flags = (uint8_t)(t.flags & ~1);
  tu_dirty = true;
  return 1;
}
static int tu_sichel(int x, int y) {
  TuTile& t = tu_map[y][x];
  if (t.obj == TU_O_BAUM && (t.flags & 18) == 18) {
    int art = (t.flags >> 2) & 3;
    int item = 45 + art;
    int amount = art == 2 ? 3 + random(2) : 2 + random(2);
    if (tu_inv[item] + amount > tu_stapel()) { tu_hinweis_setzen("Lager voll."); return 0; }
    if (!tu_energie_zahlen(2)) return 0;
    tu_inv[item] += amount; t.flags &= (uint8_t)~16; t.grow = 0; tu_ernte += amount; tu_aktionen++;
    tu_hinweis_setzen("Obst geerntet."); tu_dirty = true; led_fx_success(); return 1;
  }
  if (t.crop) {
    int need = TU_TAGE[t.crop];
    if (t.grow < need) { tu_hinweis_setzen("Noch nicht reif."); return 0; }
    int id = t.crop + 11;
    if (tu_inv[id] >= tu_stapel()) { tu_hinweis_setzen("Lager voll."); return 0; }
    if (!tu_energie_zahlen(2)) return 0;
    tu_inv[id]++;
    tu_ernte++; tu_aktionen++;
    t.crop = 0;
    t.grow = 0;
    t.flags = (uint8_t)(t.flags & ~1);
    tu_dirty = true;
    led_fx_success();
    buzzer_kurz();
    return 1;
  }
  if (t.obj || t.g != TU_G_GRAS) return 2;
  if (tu_inv[19] >= tu_stapel()) { tu_hinweis_setzen("Lager voll."); return 0; }
  if (!tu_energie_zahlen(1)) return 0;
  t.g = TU_G_ERDE;
  tu_inv[19]++;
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

static void tu_ressource_werkzeug() {
  int dx, dy; tu_dir_delta(tu_dir, &dx, &dy);
  int x = tu_px + dx, y = tu_py + dy;
  if (!tu_im(x, y)) return;
  TuTile& t = tu_map[y][x];
  if (tu_tool == TU_TOOL_SICHEL && t.obj == TU_O_BAUM && (t.flags & 18) == 18) {
    int kind = (t.flags >> 2) & 3;
    int item = 45 + kind;
    int amount = kind == 2 ? 3 + random(2) : 2 + random(2);
    if (tu_inv[item] + amount > tu_stapel()) { tu_hinweis_setzen("Lager voll."); return; }
    if (!tu_energie_zahlen(2)) return;
    tu_inv[item] += amount; t.flags &= (uint8_t)~16; t.grow = 0; tu_ernte += amount; tu_aktionen++;
    tu_hinweis_setzen("Obst geerntet."); tu_dirty = true; led_fx_success(); return;
  }
  if (tu_tool == TU_TOOL_AXT && (t.obj == TU_O_BAUM || t.obj == TU_O_STUMPF)) {
    if (!tu_energie_zahlen(4)) return;
    int hits = tu_axt_lv >= 3 ? 1 : (tu_axt_lv == 2 ? 2 : 3);
    t.grow++;
    if (t.grow >= hits) {
      tu_inv[23] = min((int)tu_stapel(), (int)tu_inv[23] + (t.obj == TU_O_BAUM ? 2 : 1));
      t.obj = t.obj == TU_O_BAUM ? TU_O_STUMPF : 0;
      t.grow = 0;
      tu_aktionen++;
      tu_hinweis_setzen("Holz gesammelt.");
    } else tu_hinweis_setzen("Baum wird gefaellt...");
    tu_dirty = true; return;
  }
  if (tu_tool == TU_TOOL_SPITZ && (t.obj == TU_O_FELS || t.obj == TU_O_MINE)) {
    if (!tu_energie_zahlen(4)) return;
    int hits = tu_spitz_lv >= 3 ? 1 : (tu_spitz_lv == 2 ? 2 : 3);
    t.grow++;
    if (t.grow >= hits) {
      tu_inv[24] = min((int)tu_stapel(), (int)tu_inv[24] + 1);
      tu_stat_erz++;
      if (tu_mapart != 3 && random(100) < 20) tu_inv[52] = min((int)tu_stapel(), (int)tu_inv[52] + 1);
      if (tu_mapart == 3) {
        int roll = random(100), oreId = 52;
        if (tu_hoehlen_etage == 1) oreId = 52;
        else if (tu_hoehlen_etage == 2) oreId = roll < 80 ? 52 : 53;
        else if (tu_hoehlen_etage == 3) oreId = roll < 40 ? 52 : 53;
        else if (tu_hoehlen_etage == 4) oreId = roll < 60 ? 53 : 54;
        else if (tu_hoehlen_etage == 5) oreId = roll < 40 ? 53 : 54;
        else if (tu_hoehlen_etage == 6) oreId = roll < 30 ? 53 : (roll < 80 ? 54 : 55);
        else oreId = roll < 45 ? 54 : 55;
        tu_inv[oreId] = min((int)tu_stapel(), (int)tu_inv[oreId] + 1);
      }
      if (t.obj == TU_O_FELS) t.obj = 0;
      t.grow = 0; tu_aktionen++;
      tu_hinweis_setzen("Gestein abgebaut.");
    } else tu_hinweis_setzen("Stein wird bearbeitet...");
    tu_dirty = true; return;
  }
  if (tu_tool == TU_TOOL_ANGEL) {
    if (t.g != TU_G_WASSER && t.obj != TU_O_TEICH) { tu_hinweis_setzen("Angel nur am Wasser."); return; }
    if (!tu_energie_zahlen(1)) return;
    int roll = random(100);
    int id = roll < 35 ? 49 : (roll < 65 ? 50 : 51);
    if (tu_inv[id] < tu_stapel()) {
      tu_inv[id]++; tu_stat_fisch++; tu_aktionen++; tu_hinweis_setzen("Fisch gefangen!"); led_fx_success();
    } else tu_hinweis_setzen("Lager voll.");
    tu_dirty = true; return;
  }
  tu_hinweis_setzen("Werkzeug passt hier nicht.");
}

static void tu_werkzeug() {
  if (tu_tool >= TU_TOOL_AXT) { tu_ressource_werkzeug(); return; }
  int dx, dy; tu_dir_delta(tu_dir, &dx, &dy);
  int lv = tu_tool == TU_TOOL_HACKE ? tu_hacke : (tu_tool == TU_TOOL_KANNE ? tu_kanne_lv : tu_sichel_lv);
  if (lv < 1) lv = 1;
  if (lv > 5) lv = 5;
  static const uint8_t hoeRows[5] = { 1,2,3,2,3 };
  static const uint8_t hoeCols[5] = { 1,1,1,3,3 };
  static const uint8_t scyRows[5] = { 1,3,2,2,3 };
  static const uint8_t scyCols[5] = { 1,1,3,5,5 };
  int rows = tu_tool == TU_TOOL_SICHEL ? scyRows[lv - 1] : hoeRows[lv - 1];
  int cols = tu_tool == TU_TOOL_SICHEL ? scyCols[lv - 1] : hoeCols[lv - 1];
  if (tu_tool == TU_TOOL_SAAT) { rows = 1; cols = 1; }
  int px = -dy, py = dx, wirk = 0;
  int c0 = -(cols / 2), c1 = cols / 2;
  for (int r = 1; r <= rows; r++) {
    for (int c = c0; c <= c1; c++) {
      int x = tu_px + dx * r + px * c;
      int y = tu_py + dy * r + py * c;
      if (!tu_im(x, y)) continue;
      TuTile& t = tu_map[y][x];
      int code = 2;
      if (tu_tool == TU_TOOL_HACKE) code = tu_pfluegen(x, y);
      else if (tu_tool == TU_TOOL_KANNE) code = tu_giessen(x, y);
      else if (tu_tool == TU_TOOL_SAAT) code = tu_saeen(x, y);
      else if (t.obj == TU_O_UNKRAUT) {
        if (tu_energie_zahlen(1)) { t.obj = 0; tu_inv[23] = min((int)tu_stapel(), (int)tu_inv[23] + 1); tu_aktionen++; code = 1; }
        else code = 0;
      } else code = tu_sichel(x, y);
      if (code == 1) wirk++;
      if (code == 0) return;
    }
  }
  if (wirk == 0 && !tu_hinweis_an()) tu_hinweis_setzen("Hier gibt es nichts zu tun.");
}

static bool tu_interagieren() {
  int dx, dy; tu_dir_delta(tu_dir, &dx, &dy);
  int x = tu_px + dx, y = tu_py + dy;
  if (!tu_im(x, y)) return false;
  uint8_t o = tu_map[y][x].obj;
  if (o == TU_O_BRUNNEN) {
    tu_wasser = tu_kanne_max(); tu_hinweis_setzen("Kanne gefuellt."); led_fx_success(); tu_dirty = true; return true;
  }
  if (o == TU_O_KISTE) {
    tu_verk_scroll = 0; tu_verk_zurueck = TU_SCR_WELT; tu_scr = TU_SCR_SELL; tu_alles_zeichnen(); return true;
  }
  if (o == TU_O_SHOP) {
    tu_shop_seite = 0; tu_scr = TU_SCR_SHOP; tu_alles_zeichnen(); return true;
  }
  if (tu_mapart == 0 && x >= 10 && x <= 49 && y >= 15 && y <= 69) {
    int item = o == TU_O_SPRINKLER ? 36 : (o == TU_O_BLUME ? 37 : (o == TU_O_LATERNE ? 38 : (o == TU_O_BANK ? 39 : (o == TU_O_ZAUN ? 40 : 0))));
    if (item) {
      tu_map[y][x].obj = 0;
      tu_inv[item] = min((int)tu_stapel(), (int)tu_inv[item] + 1);
      tu_dirty = true; tu_hinweis_setzen("Dekoration abgebaut und in die Tasche gelegt.");
      return true;
    }
  }
  if (o == TU_O_HAUS) {
    tu_scr = TU_SCR_CRAFT; tu_alles_zeichnen(); return true;
  }
  if (o == TU_O_STALL || o == TU_O_SILO) {
    tu_tier_ansicht = -1; tu_scroll = 0; tu_scr = TU_SCR_STALL; tu_alles_zeichnen(); return true;
  }
  if (o == TU_O_KUECHE || o == TU_O_WEBSTUHL) { tu_scr = TU_SCR_CRAFT; tu_alles_zeichnen(); return true; }
  if (o == TU_O_BRETT) { tu_scroll = 0; tu_auftragsmodus = 0; tu_scr = TU_SCR_QUEST; tu_alles_zeichnen(); return true; }
  if (o == TU_O_SCHMIEDE) { tu_shop_seite = 4; tu_scr = TU_SCR_SHOP; tu_alles_zeichnen(); return true; }
  if (o == TU_O_HAENDLER) { tu_shop_seite = 3; tu_scr = TU_SCR_SHOP; tu_alles_zeichnen(); return true; }
  if (o == TU_O_SPRINKLER) { tu_hinweis_setzen("Sprinkler giesst nachts im Umkreis 3x3."); return true; }
  if (o == TU_O_PILZ) {
    if (tu_inv[56] >= tu_stapel()) tu_hinweis_setzen("Lager voll.");
    else { tu_inv[56]++; tu_map[y][x].obj = 0; tu_aktionen++; tu_hinweis_setzen("Pilz gesammelt."); tu_dirty = true; led_fx_success(); }
    return true;
  }
  if (o == TU_O_BRUECKE) {
    if (tu_mapart == 0) tu_reisen(1, tu_hoehlen_etage);
    else if (tu_mapart == 1) tu_reisen(x < 10 ? 0 : 2, tu_hoehlen_etage);
    else if (tu_mapart == 2) tu_reisen(1, tu_hoehlen_etage);
    return true;
  }
  if (o == TU_O_HOEHLE) { tu_reisen(3, 1); return true; }
  if (o == TU_O_TREPPE && tu_mapart == 3) {
    if (x > 40 && tu_hoehlen_etage < 7) tu_reisen(3, tu_hoehlen_etage + 1);
    else if (tu_hoehlen_etage > 1) tu_reisen(3, tu_hoehlen_etage - 1);
    else tu_reisen(2, 1);
    return true;
  }
  if (o == TU_O_NPC && tu_mapart == 1) {
    int who = x < 18 ? 0 : (x < 30 ? 1 : (x < 39 ? 2 : (x < 47 ? 3 : 4)));
    tu_npc_who = who; tu_npc_mode = 0; tu_scr = TU_SCR_NPC; tu_alles_zeichnen();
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

static void tu_platzieren(int x, int y) {
  if (!tu_platz_item || !tu_im(x, y)) return;
  if (tu_mapart != 0) { tu_hinweis_setzen("Nur auf dem Hof platzierbar."); return; }
  if (x < 10 || x > 49 || y < 15 || y > 69) { tu_hinweis_setzen("Nur auf der Hof-Flaeche platzierbar."); return; }
  TuTile& t = tu_map[y][x];
  if (tu_platz_item == 35) {
    if (!t.crop || (t.flags & 32)) { tu_hinweis_setzen("Duenger braucht eine ungeduengte Pflanze."); return; }
    if (!tu_inv[35]) { tu_platz_item = 0; return; }
    tu_inv[35]--; t.flags |= 32; tu_hinweis_setzen("Feld geduengt."); tu_aktionen++; tu_dirty = true; return;
  }
  if (t.obj || t.crop || t.g == TU_G_WASSER || tu_tier_an(x, y) >= 0) { tu_hinweis_setzen("Hier ist kein Platz."); return; }
  if (!tu_inv[tu_platz_item]) { tu_platz_item = 0; tu_hinweis_setzen("Kein Gegenstand mehr."); return; }
  uint8_t obj = 0;
  if (tu_platz_item == 36) obj = TU_O_SPRINKLER;
  else if (tu_platz_item == 37) obj = TU_O_BLUME;
  else if (tu_platz_item == 38) obj = TU_O_LATERNE;
  else if (tu_platz_item == 39) obj = TU_O_BANK;
  else if (tu_platz_item == 40) obj = TU_O_ZAUN;
  else if (tu_platz_item >= 41 && tu_platz_item <= 44) {
    obj = TU_O_BAUM; t.flags = (uint8_t)(2 | ((tu_platz_item - 41) << 2)); t.grow = 0;
  }
  if (!obj) return;
  t.obj = obj; tu_inv[tu_platz_item]--; tu_aktionen++; tu_dirty = true;
  tu_hinweis_setzen("Auf dem Hof platziert.");
  if (!tu_inv[tu_platz_item]) tu_platz_item = 0;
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
  tu_platz_item = 0;
  tu_tool = (tu_tool + 1) % (TU_TOOL_ANGEL + 1);
  if (tu_tool == TU_TOOL_SAAT && (tu_saat < 1 || tu_saat > TU_CROP_N || tu_inv[tu_saat] <= 0)) {
    tu_hinweis_setzen("Keine Samen. Tasche oder Laden.");
  }
  if (tu_scr == TU_SCR_WELT) tu_hud_zeichnen();
}

static void tu_shop_tipp(int idx) {
  int id = tu_shop_id(idx);
  if (id < 0) return;
  int preis = tu_preis_id(id);
  if (!tu_kauf_moeglich(id, true)) { led_fx_fail(); tu_alles_zeichnen(); return; }
  if (tu_geld < preis) { tu_hinweis_setzen("Zu wenig Geld."); led_fx_fail(); tu_alles_zeichnen(); return; }
  if (preis >= 500) {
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
  if (tu_npc_mode == 1) {
    if (r.kind == 3) tu_npc_geschenk(r.id);
    tu_alles_zeichnen();
    return;
  }
  if (r.kind == 0) tu_tool = TU_TOOL_HACKE;
  else if (r.kind == 1) tu_tool = TU_TOOL_KANNE;
  else if (r.kind == 2) tu_tool = TU_TOOL_SICHEL;
  else if (r.kind == 3 && r.id >= 1 && r.id <= TU_CROP_N) { tu_tool = TU_TOOL_SAAT; tu_saat = r.id; tu_platz_item = 0; }
  else if (r.kind == 3 && r.id >= 35 && r.id <= 44) { tu_platz_item = (uint8_t)r.id; tu_scr = TU_SCR_WELT; tu_hinweis_setzen("Tippe ein Feld zum Platzieren."); }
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
  tu_map_speichern();
  char savePath[32], tempPath[36], backupPath[36];
  snprintf(savePath, sizeof(savePath), "/turino/save%d.txt", tu_slot);
  snprintf(tempPath, sizeof(tempPath), "/turino/save%d.tmp", tu_slot);
  snprintf(backupPath, sizeof(backupPath), "/turino/save%d.bak", tu_slot);
  sd_bus_sichern();
  if (!SD.exists("/turino")) SD.mkdir("/turino");
  // FILE_WRITE haengt beim ESP32 an vorhandene Dateien an. Erst die
  // temporaere Datei neu anlegen, danach den fertigen Stand austauschen.
  SD.remove(tempPath);
  File f = SD.open(tempPath, FILE_WRITE);
  if (!f) { sd_bus_freigeben(); Serial.println("Turino: Speichern fehlgeschlagen"); return false; }
  f.println("TURINO1");
  f.print("money="); f.println(tu_geld);
  f.print("day="); f.println(tu_tag);
  f.print("year="); f.println(tu_jahr);
  f.print("season="); f.println(tu_saison);
  f.print("weather="); f.println(tu_wetter);
  f.print("map="); f.println(tu_mapart);
  f.print("cave="); f.println(tu_hoehlen_etage);
  f.print("minute="); f.println(tu_minute);
  f.print("energy="); f.println(tu_energie);
  f.print("canlv="); f.println(tu_kanne_lv);
  f.print("canw="); f.println(tu_wasser);
  f.print("hoelv="); f.println(tu_hacke);
  f.print("scylv="); f.println(tu_sichel_lv);
  f.print("axelv="); f.println(tu_axt_lv);
  f.print("picklv="); f.println(tu_spitz_lv);
  f.print("silolv="); f.println(tu_silo_stufe);
  f.print("brushlv="); f.println(tu_buerste_lv);
  f.print("tierlv="); f.print(tu_tier_level[0]); f.print(','); f.print(tu_tier_level[1]); f.print(','); f.println(tu_tier_level[2]);
  f.print("hay="); f.println(tu_heu);
  f.print("cheese="); f.println(tu_kuese);
  f.print("partner="); f.println(tu_partner ? 1 : 0);
  f.print("partnerwho="); f.println(tu_partner_who);
  f.print("harvest="); f.println(tu_ernte);
  f.print("actions="); f.println(tu_aktionen);
  f.print("tilled="); f.println(tu_stat_gepfluegt);
  f.print("sown="); f.println(tu_stat_gesaet);
  f.print("watered="); f.println(tu_stat_gegossen);
  f.print("sold="); f.println(tu_stat_verkauft);
  f.print("fish="); f.println(tu_stat_fisch);
  f.print("ores="); f.println(tu_stat_erz);
  f.print("orders="); f.println(tu_stat_orders);
  f.print("talks="); f.println(tu_stat_talks);
  f.print("gifts="); f.println(tu_stat_gifts);
  f.print("lovegifts="); f.println(tu_stat_love_gifts);
  f.print("bdaygifts="); f.println(tu_stat_bday_gifts);
  f.print("socialtalk="); f.println(tu_social_talk);
  f.print("socialgift="); f.println(tu_social_gift);
  f.print("ranks=");
  for (int i = 0; i < 5; i++) { if (i) f.print(','); f.print(tu_rank_flags[i]); }
  f.println();
  for (int i = 0; i < 3; i++) {
    f.print('o'); f.print(i); f.print('=');
    f.print(tu_orders[i].item); f.print(','); f.print(tu_orders[i].qty); f.print(',');
    f.print(tu_orders[i].days); f.print(','); f.print(tu_orders[i].who); f.print(',');
    f.println(tu_orders[i].reward);
  }
  f.print("quests="); f.println(tu_quests_done);
  f.print("qflags="); f.println(tu_quest_flags);
  f.print("friends=");
  for (int i = 0; i < 5; i++) { if (i) f.print(','); f.print(tu_freund[i]); }
  f.println();
  f.print("house="); f.println(tu_haus);
  f.print("px="); f.println(tu_px);
  f.print("py="); f.println(tu_py);
  f.print("dir="); f.println(tu_dir);
  f.print("tool="); f.println(tu_tool);
  f.print("seed="); f.println(tu_saat);
  f.print("inv=");
  for (int i = 0; i < TU_ITEM_N; i++) { if (i) f.print(','); f.print(tu_inv[i]); }
  f.println();
  for (int i = 0; i < TU_TIER_N; i++) {
    f.print('t'); f.print(i); f.print('=');
    f.print(tu_tiere[i].art); f.print(',');
    f.print(tu_tiere[i].gef); f.print(',');
    f.print(tu_tiere[i].prod); f.print(',');
    f.print(tu_tiere[i].extra); f.print(',');
    f.print(tu_tiere[i].x); f.print(',');
    f.print(tu_tiere[i].y); f.print(',');
    f.print(tu_tiere[i].alter); f.print(',');
    f.print(tu_tiere[i].zufrieden); f.print(',');
    f.print(tu_tiere[i].name); f.print(',');
    f.println(tu_tiere[i].gebuerstet);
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
  SD.remove(backupPath);
  bool hatte_alt = SD.exists(savePath);
  if (hatte_alt && !SD.rename(savePath, backupPath)) {
    SD.remove(tempPath);
    sd_bus_freigeben();
    Serial.println("Turino: alter Spielstand konnte nicht gesichert werden");
    return false;
  }
  if (!SD.rename(tempPath, savePath)) {
    SD.remove(tempPath);
    if (hatte_alt) SD.rename(backupPath, savePath);
    sd_bus_freigeben();
    Serial.println("Turino: Spielstand konnte nicht ersetzt werden");
    return false;
  }
  if (hatte_alt) SD.remove(backupPath);
  sd_bus_freigeben();
  tu_dirty = false;
  tu_save_ms = millis();
  Serial.println("Turino: gespeichert");
  return true;
}

static bool tu_laden() {
  if (!sd_stand.mount_ok) return false;
  char savePath[32];
  snprintf(savePath, sizeof(savePath), "/turino/save%d.txt", tu_slot);
  sd_bus_sichern();
  if (!SD.exists(savePath) && tu_slot == 1 && SD.exists("/turino/save.txt")) strcpy(savePath, "/turino/save.txt");
  if (!SD.exists(savePath)) { sd_bus_freigeben(); return false; }
  File f = SD.open(savePath, FILE_READ);
  if (!f) { sd_bus_freigeben(); return false; }
  char buf[720];
  if (!tu_lesezeile(f, buf, sizeof(buf)) || strcmp(buf, "TURINO1") != 0) {
    f.close(); sd_bus_freigeben(); return false;
  }
  tu_state_defaults();
  int rows = 0;
  bool legacyMap = false;
  while (tu_lesezeile(f, buf, sizeof(buf))) {
    if (strncmp(buf, "money=", 6) == 0) tu_geld = atoi(buf + 6);
    else if (strncmp(buf, "day=", 4) == 0) tu_tag = atoi(buf + 4);
    else if (strncmp(buf, "year=", 5) == 0) tu_jahr = atoi(buf + 5);
    else if (strncmp(buf, "season=", 7) == 0) tu_saison = atoi(buf + 7);
    else if (strncmp(buf, "weather=", 8) == 0) tu_wetter = atoi(buf + 8);
    else if (strncmp(buf, "map=", 4) == 0) tu_mapart = atoi(buf + 4);
    else if (strncmp(buf, "cave=", 5) == 0) tu_hoehlen_etage = atoi(buf + 5);
    else if (strncmp(buf, "minute=", 7) == 0) tu_minute = atoi(buf + 7);
    else if (strncmp(buf, "energy=", 7) == 0) tu_energie = atoi(buf + 7);
    else if (strncmp(buf, "canlv=", 6) == 0) tu_kanne_lv = atoi(buf + 6);
    else if (strncmp(buf, "canw=", 5) == 0) tu_wasser = atoi(buf + 5);
    else if (strncmp(buf, "hoelv=", 6) == 0) tu_hacke = atoi(buf + 6);
    else if (strncmp(buf, "scylv=", 6) == 0) tu_sichel_lv = atoi(buf + 6);
    else if (strncmp(buf, "axelv=", 6) == 0) tu_axt_lv = atoi(buf + 6);
    else if (strncmp(buf, "picklv=", 7) == 0) tu_spitz_lv = atoi(buf + 7);
    else if (strncmp(buf, "silolv=", 7) == 0) tu_silo_stufe = atoi(buf + 7);
    else if (strncmp(buf, "brushlv=", 8) == 0) tu_buerste_lv = atoi(buf + 8);
    else if (strncmp(buf, "tierlv=", 7) == 0) { int v[3]; if (tu_parse_ints(buf + 7, v, 3) >= 3) for (int i = 0; i < 3; i++) tu_tier_level[i] = constrain(v[i], 1, 3); }
    else if (strncmp(buf, "hay=", 4) == 0) tu_heu = atoi(buf + 4);
    else if (strncmp(buf, "cheese=", 7) == 0) tu_kuese = atoi(buf + 7);
    else if (strncmp(buf, "partner=", 8) == 0) tu_partner = atoi(buf + 8) != 0;
    else if (strncmp(buf, "partnerwho=", 11) == 0) tu_partner_who = constrain(atoi(buf + 11), -1, 4);
    else if (strncmp(buf, "harvest=", 8) == 0) tu_ernte = strtoul(buf + 8, nullptr, 10);
    else if (strncmp(buf, "actions=", 8) == 0) tu_aktionen = strtoul(buf + 8, nullptr, 10);
    else if (strncmp(buf, "tilled=", 7) == 0) tu_stat_gepfluegt = atoi(buf + 7);
    else if (strncmp(buf, "sown=", 5) == 0) tu_stat_gesaet = atoi(buf + 5);
    else if (strncmp(buf, "watered=", 8) == 0) tu_stat_gegossen = atoi(buf + 8);
    else if (strncmp(buf, "sold=", 5) == 0) tu_stat_verkauft = atoi(buf + 5);
    else if (strncmp(buf, "fish=", 5) == 0) tu_stat_fisch = atoi(buf + 5);
    else if (strncmp(buf, "ores=", 5) == 0) tu_stat_erz = atoi(buf + 5);
    else if (strncmp(buf, "orders=", 7) == 0) tu_stat_orders = atoi(buf + 7);
    else if (strncmp(buf, "talks=", 6) == 0) tu_stat_talks = atoi(buf + 6);
    else if (strncmp(buf, "gifts=", 6) == 0) tu_stat_gifts = atoi(buf + 6);
    else if (strncmp(buf, "lovegifts=", 10) == 0) tu_stat_love_gifts = atoi(buf + 10);
    else if (strncmp(buf, "bdaygifts=", 10) == 0) tu_stat_bday_gifts = atoi(buf + 10);
    else if (strncmp(buf, "socialtalk=", 11) == 0) tu_social_talk = (uint8_t)atoi(buf + 11);
    else if (strncmp(buf, "socialgift=", 11) == 0) tu_social_gift = (uint8_t)atoi(buf + 11);
    else if (strncmp(buf, "ranks=", 6) == 0) { int v[5]; int n = tu_parse_ints(buf + 6, v, 5); for (int i = 0; i < n; i++) tu_rank_flags[i] = (uint8_t)constrain(v[i], 0, 7); }
    else if (buf[0] == 'o' && buf[1] >= '0' && buf[1] <= '2' && buf[2] == '=') {
      int i = buf[1] - '0'; int v[5];
      if (tu_parse_ints(buf + 3, v, 5) >= 5) {
        tu_orders[i].item = (uint8_t)((v[0] > 0 && v[0] < TU_ITEM_N) ? v[0] : 0);
        tu_orders[i].qty = (uint8_t)constrain(v[1], 0, 99);
        tu_orders[i].days = (uint8_t)constrain(v[2], 0, 3);
        tu_orders[i].who = (uint8_t)constrain(v[3], 0, 4);
        tu_orders[i].reward = (uint16_t)constrain(v[4], 0, 65535);
      }
    }
    else if (strncmp(buf, "quests=", 7) == 0) tu_quests_done = (uint16_t)atoi(buf + 7);
    else if (strncmp(buf, "qflags=", 7) == 0) tu_quest_flags = (uint16_t)atoi(buf + 7);
    else if (strncmp(buf, "friends=", 8) == 0) { int v[5]; int n = tu_parse_ints(buf + 8, v, 5); for (int i = 0; i < n; i++) tu_freund[i] = v[i]; }
    else if (strncmp(buf, "house=", 6) == 0) tu_haus = atoi(buf + 6);
    else if (strncmp(buf, "px=", 3) == 0) tu_px = atoi(buf + 3);
    else if (strncmp(buf, "py=", 3) == 0) tu_py = atoi(buf + 3);
    else if (strncmp(buf, "dir=", 4) == 0) tu_dir = atoi(buf + 4);
    else if (strncmp(buf, "tool=", 5) == 0) tu_tool = atoi(buf + 5);
    else if (strncmp(buf, "seed=", 5) == 0) tu_saat = atoi(buf + 5);
    else if (strncmp(buf, "inv=", 4) == 0) {
      int v[TU_ITEM_N];
      int n = tu_parse_ints(buf + 4, v, TU_ITEM_N);
      for (int i = 0; i < n && i < TU_ITEM_N; i++) {
        if (v[i] < 0) v[i] = 0;
        if (v[i] > 99) v[i] = 99;
        tu_inv[i] = (uint8_t)v[i];
      }
    } else if (buf[0] == 't' && buf[1] >= '0' && buf[1] <= '9') {
      char* sep = strchr(buf, '=');
      int i = atoi(buf + 1);
      int v[10] = {};
      int n = sep ? tu_parse_ints(sep + 1, v, 10) : 0;
      if (sep && i >= 0 && i < TU_TIER_N && n >= 6) {
        tu_tiere[i].art = (uint8_t)((v[0] < 0 || v[0] > 4) ? 0 : v[0]);
        tu_tiere[i].gef = (uint8_t)(v[1] ? 1 : 0);
        tu_tiere[i].prod = (uint8_t)(v[2] ? 1 : 0);
        tu_tiere[i].extra = (uint8_t)((v[3] < 0) ? 0 : v[3]);
        tu_tiere[i].x = (int8_t)v[4];
        tu_tiere[i].y = (int8_t)v[5];
        tu_tiere[i].alter = n >= 7 ? (uint16_t)constrain(v[6], 0, 65535) : 0;
        tu_tiere[i].zufrieden = n >= 8 ? (uint8_t)constrain(v[7], 0, 10) : 8;
        tu_tiere[i].name = n >= 9 ? (uint8_t)constrain(v[8], 0, 11) : (uint8_t)(i % 12);
        tu_tiere[i].gebuerstet = n >= 10 && v[9] ? 1 : 0;
      }
    } else if (strlen(buf) >= 4 && buf[0] == 'r' && buf[3] == '=' &&
               buf[1] >= '0' && buf[1] <= '9' && buf[2] >= '0' && buf[2] <= '9') {
      int y = (buf[1] - '0') * 10 + (buf[2] - '0');
      int cols = (int)strlen(buf + 4) / 10;
      if (cols == 22) legacyMap = true;
      if (cols > TU_W) cols = TU_W;
      if (y >= 0 && y < TU_H && cols >= 22) {
        const char* p = buf + 4;
        for (int x = 0; x < cols; x++) {
          int g = tu_hbyte(p); p += 2;
          int crop = tu_hbyte(p); p += 2;
          int grow = tu_hbyte(p); p += 2;
          int fl = tu_hbyte(p); p += 2;
          int obj = tu_hbyte(p); p += 2;
          if (g < 0 || crop < 0 || grow < 0 || fl < 0 || obj < 0) break;
          if (legacyMap && crop > 0 && crop <= 6) {
            static const uint8_t mig[7] = { 0,4,3,1,6,2,7 };
            crop = mig[crop];
          }
          tu_map[y][x].g = (uint8_t)(g > 5 ? 0 : g);
          tu_map[y][x].crop = (uint8_t)(crop > TU_CROP_N ? 0 : crop);
          tu_map[y][x].grow = (uint8_t)grow;
          tu_map[y][x].flags = (uint8_t)fl;
          tu_map[y][x].obj = (uint8_t)(obj > TU_O_PILZ ? 0 : obj);
        }
        rows++;
      }
    }
  }
  f.close();
  sd_bus_freigeben();
  if (legacyMap) {
    uint8_t old[16];
    memcpy(old, tu_inv, sizeof(old));
    memset(tu_inv, 0, sizeof(tu_inv));
    static const uint8_t src[16] = { 0,4,3,1,6,2,7,15,14,12,17,13,18,25,26,19 };
    for (int i = 1; i < 16; i++) tu_inv[src[i]] = old[i];
    static const uint8_t seedMig[7] = { 0,4,3,1,6,2,7 };
    if (tu_saat >= 1 && tu_saat <= 6) tu_saat = seedMig[tu_saat];
  }
  if (rows != TU_H && rows != 16) return false;
  if (tu_haus < 1 || tu_haus > 3) tu_haus = 1;
  if (tu_kanne_lv < 1) tu_kanne_lv = 1;
  if (tu_kanne_lv > 5) tu_kanne_lv = 5;
  if (tu_hacke < 1) tu_hacke = 1;
  if (tu_hacke > 5) tu_hacke = 5;
  if (tu_wasser < 0) tu_wasser = 0;
  if (tu_wasser > tu_kanne_max()) tu_wasser = tu_kanne_max();
  if (tu_energie < 0) tu_energie = 0;
  if (tu_energie > tu_emax()) tu_energie = tu_emax();
  if (tu_tool < 0 || tu_tool > TU_TOOL_ANGEL) tu_tool = 0;
  if (tu_saat < 1 || tu_saat > TU_CROP_N) tu_saat = 1;
  if (tu_dir < 0 || tu_dir > 3) tu_dir = 2;
  if (tu_minute < 0 || tu_minute > 24 * 60) tu_minute = 6 * 60;
  if (tu_tag < 1) tu_tag = 1;
  if (tu_hacke < 1) tu_hacke = 1;
  if (tu_sichel_lv < 1) tu_sichel_lv = 1; if (tu_sichel_lv > 5) tu_sichel_lv = 5;
  if (tu_axt_lv < 1) tu_axt_lv = 1; if (tu_axt_lv > 3) tu_axt_lv = 3;
  if (tu_spitz_lv < 1) tu_spitz_lv = 1; if (tu_spitz_lv > 3) tu_spitz_lv = 3;
  if (tu_saison < 0 || tu_saison > 3) tu_saison = 0;
  if (tu_jahr < 1) tu_jahr = 1;
  if (tu_wetter < 0 || tu_wetter > 2) tu_wetter = 0;
  if (tu_mapart < 0 || tu_mapart > 3) tu_mapart = 0;
  if (tu_hoehlen_etage < 1 || tu_hoehlen_etage > 7) tu_hoehlen_etage = 1;
  if (tu_silo_stufe < 1 || tu_silo_stufe > 3) tu_silo_stufe = 1;
  if (tu_buerste_lv < 1 || tu_buerste_lv > 3) tu_buerste_lv = 1;
  tu_tier_ansicht = -1;
  int heucap = tu_silo_stufe == 1 ? 100 : (tu_silo_stufe == 2 ? 200 : 400);
  if (tu_heu < 0) tu_heu = 0;
  if (tu_heu > heucap) tu_heu = heucap;
  for (int i = 0; i < 5; i++) tu_freund[i] = constrain(tu_freund[i], 0, 500);
  if (tu_geld < 0) tu_geld = 0;
  if (!tu_partner) tu_partner_who = -1;
  if (tu_social_talk > 31) tu_social_talk = 0;
  if (tu_social_gift > 31) tu_social_gift = 0;
  tu_auftrag_fuellen();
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
    grafik_cache_leeren();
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
  tu_cache_frei();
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
  for (int i = 0; i < TU_TIER_N; i++) if (tu_tiere[i].art) tiere = true;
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
    if (tu_platz_item) { tu_platzieren(tx, ty); tu_alles_zeichnen(); return; }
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
  if (id == TU_B_MAP) { tu_scroll = 0; tu_scr = TU_SCR_MAP; tu_alles_zeichnen(); return; }
  if (id == TU_B_QUEST) { tu_scroll = 0; tu_auftragsmodus = 0; tu_scr = TU_SCR_QUEST; tu_alles_zeichnen(); return; }
  if (id == TU_B_SLEEP) { tu_dialog_oeffnen(TU_DLG_SCHLAF, 0, "Schlafen und Tag beenden?", "Felder und Tiere entwickeln sich ueber Nacht."); return; }
  if (id == TU_B_HAY) { tu_heu_einlagern(); tu_alles_zeichnen(); return; }
  if (id == TU_B_SLOT_PREV) { tu_slot_wechslen(-1); return; }
  if (id == TU_B_SLOT_NEXT) { tu_slot_wechslen(1); return; }
  if (id == TU_B_CLOSE) {
    if (tu_scr == TU_SCR_SELL) tu_scr = tu_verk_zurueck;
    else if (tu_scr == TU_SCR_INV && tu_npc_mode == 1) { tu_npc_mode = 0; tu_scr = TU_SCR_NPC; }
    else if (tu_scr == TU_SCR_NPC) { tu_npc_mode = 0; tu_scr = TU_SCR_WELT; }
    else { tu_scr = TU_SCR_WELT; tu_tier_ansicht = -1; }
    tu_alles_zeichnen();
    return;
  }
  if (id == TU_B_PAGE) { tu_shop_seite = (tu_shop_seite + 1) % 5; tu_alles_zeichnen(); return; }
  if (id == TU_B_SELL) { tu_verk_zurueck = TU_SCR_SHOP; tu_scr = TU_SCR_SELL; tu_alles_zeichnen(); return; }
  if (id == TU_B_FEED) { tu_fuettern(); tu_alles_zeichnen(); return; }
  if (id == TU_B_PICK) { tu_sammeln(); tu_alles_zeichnen(); return; }
  if (id == TU_B_NEW) {
    tu_dialog_oeffnen(TU_DLG_NEU, 0, "Neues Spiel?", "Der Speicherstand wird geloescht.");
    return;
  }
  if (id == TU_B_UP) {
    if (tu_scr == TU_SCR_SELL) { if (tu_verk_scroll > 0) tu_verk_scroll--; }
    else if (tu_scr == TU_SCR_STALL && tu_tier_ansicht < 0) { if (tu_scroll > 0) tu_scroll--; }
    else if (tu_scroll > 0) tu_scroll--;
    tu_alles_zeichnen(); return;
  }
  if (id == TU_B_DN) {
    if (tu_scr == TU_SCR_SELL) { if (tu_verk_scroll + 8 < tu_sell_gesamt) tu_verk_scroll++; }
    else if (tu_scr == TU_SCR_STALL && tu_tier_ansicht < 0) {
      int count = 0; for (int i = 0; i < TU_TIER_N; i++) if (tu_tiere[i].art) count++;
      int pages = (count + 2) / 3; if (pages > 0 && tu_scroll + 1 < pages) tu_scroll++;
    }
    else if (tu_scroll < 4) tu_scroll++;
    tu_alles_zeichnen(); return;
  }
  if (id == TU_B_YES) { tu_dialog_ja(); return; }
  if (id == TU_B_NO) { tu_dialog_nein(); return; }
  if (id >= 200 && id < 204) { tu_reisen(id - 200, tu_hoehlen_etage); return; }
  if (id >= 300 && id < 307) { tu_craft_machen(id - 300); tu_alles_zeichnen(); return; }
  if (id >= 400 && id < 412) { tu_quest_abholen(id - 400); tu_alles_zeichnen(); return; }
  if (id == 423) { tu_auftragsmodus = !tu_auftragsmodus; tu_alles_zeichnen(); return; }
  if (id >= 420 && id < 423) { tu_auftrag_liefern(id - 420); tu_alles_zeichnen(); return; }
  if (id >= 503 && id < 503 + TU_TIER_N) {
    int i = id - 503;
    if (i >= 0 && i < TU_TIER_N && tu_tiere[i].art) tu_tier_ansicht = i;
    tu_alles_zeichnen(); return;
  }
  if (id == 536) { tu_tier_buersten(tu_tier_ansicht); tu_alles_zeichnen(); return; }
  if (id == 537) { tu_tier_produkt(tu_tier_ansicht); tu_alles_zeichnen(); return; }
  if (id == 538) { tu_tier_verkaufen(tu_tier_ansicht); tu_alles_zeichnen(); return; }
  if (id == 539) { tu_tier_ansicht = -1; tu_alles_zeichnen(); return; }
  if (id == 500) { tu_npc_talk(); tu_alles_zeichnen(); return; }
  if (id == 501) {
    if (tu_npc_who >= 0 && (tu_social_gift & (1U << tu_npc_who))) tu_hinweis_setzen("Diese Person hat heute schon ein Geschenk bekommen.");
    else { tu_npc_mode = 1; tu_scr = TU_SCR_INV; tu_scroll = 0; tu_sel = 0; }
    tu_alles_zeichnen(); return;
  }
  if (id == 502) {
    if (tu_partner) tu_hinweis_setzen("Du hast bereits eine Partnerschaft.");
    else if (tu_npc_who >= 0 && tu_freund[tu_npc_who] >= 500) {
      tu_partner = true; tu_partner_who = tu_npc_who; tu_quest_flags |= 16; tu_dirty = true; tu_hinweis_setzen("Partnerschaft geschlossen! Glueckwunsch."); led_fx_success();
    } else tu_hinweis_setzen("Dafuer braucht ihr zehn Herzen Freundschaft.");
    tu_alles_zeichnen(); return;
  }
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
