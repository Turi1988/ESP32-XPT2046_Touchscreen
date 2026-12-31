#pragma GCC optimize ("Os")
// ============================================================================
//  WLED-Steuerung (V2.3)
//  - Liste gespeicherter WLED-Boards (SD: /wled_devices.txt)
//  - Hinzufügen (IP + Name), Löschen, Ambient-Sync-Checkbox
//  - Steuer-UI: An/Aus, Helligkeit, Farben, Effekte via JSON-API
//  WLED JSON: POST http://IP/json/state
// ============================================================================

#include <HTTPClient.h>
#include <WiFi.h>

#ifndef PROG_WLED
#define PROG_WLED 10
#endif

#define WLED_MAX 8
#define WLED_NAME_LEN 24
#define WLED_IP_LEN 16

struct WledDevice {
  char name[WLED_NAME_LEN];
  char ip[WLED_IP_LEN];
  bool ambient_sync;
  bool belegt;
};

static WledDevice wled_list[WLED_MAX];
static int wled_count = 0;
static int wled_sel = -1;          // Index in Liste für Steuerung
static int wled_ui_mode = 0;       // 0=Liste, 1=Steuern, 2=Hinzufügen
static int wled_add_step = 0;      // 0=IP, 1=Name
static char wled_edit_buf[WLED_NAME_LEN];
static int wled_edit_len = 0;
static bool wled_on = true;
static int wled_bri = 128;
static int wled_fx = 0;
static uint8_t wled_col_r = 0, wled_col_g = 120, wled_col_b = 255;
static String wled_info_line = "";
static unsigned long wled_last_sync_ms = 0;
static char wled_pending_ip[WLED_IP_LEN] = {0};

// Button-Hitboxen (einfach)
#define WLED_BTN_MAX 40  // Name-Tastatur: 27 Zeichen + BS/OK/Abbruch
static int wled_bx[WLED_BTN_MAX], wled_by[WLED_BTN_MAX], wled_bw[WLED_BTN_MAX], wled_bh[WLED_BTN_MAX], wled_bid[WLED_BTN_MAX];
static int wled_bn = 0;

static void wled_btn_clear() { wled_bn = 0; }
static void wled_btn_add(int x, int y, int w, int h, int id) {
  if (wled_bn >= WLED_BTN_MAX) return;
  wled_bx[wled_bn] = x; wled_by[wled_bn] = y; wled_bw[wled_bn] = w; wled_bh[wled_bn] = h; wled_bid[wled_bn] = id;
  wled_bn++;
}
static int wled_btn_hit() {
  for (int i = 0; i < wled_bn; i++) {
    if (touch_x >= wled_bx[i] && touch_x < wled_bx[i] + wled_bw[i] &&
        touch_y >= wled_by[i] && touch_y < wled_by[i] + wled_bh[i])
      return wled_bid[i];
  }
  return -1;
}

// ----------------------------------------------------------------------------
//  SD Persistenz: /wled_devices.txt
//  Format: name|ip|sync   (eine Zeile pro Gerät)
// ----------------------------------------------------------------------------
void wled_laden() {
  wled_count = 0;
  for (int i = 0; i < WLED_MAX; i++) {
    wled_list[i].belegt = false;
    wled_list[i].name[0] = 0;
    wled_list[i].ip[0] = 0;
    wled_list[i].ambient_sync = false;
  }
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  File f = SD.open("/wled_devices.txt", FILE_READ);
  if (!f) { sd_bus_freigeben(); return; }
  while (f.available() && wled_count < WLED_MAX) {
    String z = f.readStringUntil('\n');
    z.trim();
    if (z.length() < 5) continue;
    int p1 = z.indexOf('|');
    int p2 = z.indexOf('|', p1 + 1);
    if (p1 <= 0 || p2 <= p1) continue;
    String n = z.substring(0, p1);
    String ip = z.substring(p1 + 1, p2);
    String sy = z.substring(p2 + 1);
    n.trim(); ip.trim(); sy.trim();
    if (n.length() < 1 || ip.length() < 7) continue;
    n.toCharArray(wled_list[wled_count].name, WLED_NAME_LEN);
    ip.toCharArray(wled_list[wled_count].ip, WLED_IP_LEN);
    wled_list[wled_count].ambient_sync = (sy.toInt() != 0);
    wled_list[wled_count].belegt = true;
    wled_count++;
  }
  f.close();
  sd_bus_freigeben();
}

void wled_speichern() {
  if (!sd_stand.mount_ok) return;
  sd_bus_sichern();
  SD.remove("/wled_devices.txt");
  File f = SD.open("/wled_devices.txt", FILE_WRITE);
  if (!f) { sd_bus_freigeben(); return; }
  for (int i = 0; i < WLED_MAX; i++) {
    if (!wled_list[i].belegt) continue;
    f.print(wled_list[i].name);
    f.print('|');
    f.print(wled_list[i].ip);
    f.print('|');
    f.println(wled_list[i].ambient_sync ? 1 : 0);
  }
  f.close();
  sd_bus_freigeben();
}

// ----------------------------------------------------------------------------
//  HTTP → WLED JSON
// ----------------------------------------------------------------------------
static bool wled_http_post(const char* ip, const String& body) {
  if (WiFi.status() != WL_CONNECTED) {
    wled_info_line = "WLAN getrennt";
    return false;
  }
  HTTPClient http;
  String url = String("http://") + ip + "/json/state";
  http.setTimeout(2500);
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(body);
  http.end();
  bool ok = (code >= 200 && code < 300);
  wled_info_line = ok ? (String("Gesendet: HTTP ") + code)
                      : (String("HTTP Fehler: ") + code);
  return ok;
}

static bool wled_http_get_info(const char* ip, String& out) {
  out = "";
  if (WiFi.status() != WL_CONNECTED) return false;
  HTTPClient http;
  String url = String("http://") + ip + "/json/info";
  http.setTimeout(2500);
  http.begin(url);
  int code = http.GET();
  if (code >= 200 && code < 300) {
    String payload = http.getString();
    // name + ver grob extrahieren
    int n0 = payload.indexOf("\"name\"");
    int v0 = payload.indexOf("\"ver\"");
    String name = "WLED", ver = "?";
    if (n0 >= 0) {
      int q1 = payload.indexOf('"', n0 + 6);
      int q2 = payload.indexOf('"', q1 + 1);
      if (q1 >= 0 && q2 > q1) name = payload.substring(q1 + 1, q2);
    }
    if (v0 >= 0) {
      int q1 = payload.indexOf('"', v0 + 5);
      int q2 = payload.indexOf('"', q1 + 1);
      if (q1 >= 0 && q2 > q1) ver = payload.substring(q1 + 1, q2);
    }
    out = name + " · v" + ver;
    http.end();
    return true;
  }
  http.end();
  return false;
}

static String wled_state_json(bool on, int bri, uint8_t r, uint8_t g, uint8_t b, int fx) {
  // Solid: fx=0, Farbe in seg[0].col[0]
  String s = "{";
  s += "\"on\":"; s += on ? "true" : "false";
  s += ",\"bri\":"; s += String(constrain(bri, 1, 255));
  s += ",\"seg\":[{";
  s += "\"fx\":"; s += String(fx);
  s += ",\"col\":[[";
  s += String(r); s += ","; s += String(g); s += ","; s += String(b);
  s += "]]";
  s += "}]";
  s += "}";
  return s;
}

bool wled_senden(int idx) {
  if (idx < 0 || idx >= WLED_MAX || !wled_list[idx].belegt) return false;
  String body = wled_state_json(wled_on, wled_bri, wled_col_r, wled_col_g, wled_col_b, wled_fx);
  return wled_http_post(wled_list[idx].ip, body);
}

// Von LED-Einstellungen aufgerufen: Ambient-Farbe/Helligkeit an Sync-Geräte
void wled_ambient_sync() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (millis() - wled_last_sync_ms < 400) return;  // Debounce
  wled_last_sync_ms = millis();
  // Mappe lokale Ambient-Helligkeit 0..255 → WLED bri
  int bri = led_helligkeit;
  if (bri < 1) bri = 1;
  uint8_t r = led_ambient_r, g = led_ambient_g, b = led_ambient_b;
  bool on = led_aktiv && led_ambient;
  String body = wled_state_json(on, bri, r, g, b, 0);
  for (int i = 0; i < WLED_MAX; i++) {
    if (!wled_list[i].belegt || !wled_list[i].ambient_sync) continue;
    wled_http_post(wled_list[i].ip, body);
  }
}

// ----------------------------------------------------------------------------
//  UI
// ----------------------------------------------------------------------------
static void wled_liste_zeichnen() {
  wled_btn_clear();
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString("WLED Boards", SCREEN_W / 2, HEADER_HOEHE + 4, 2);

  int y = HEADER_HOEHE + 24;
  int row_h = 28;
  for (int i = 0; i < WLED_MAX; i++) {
    if (!wled_list[i].belegt) continue;
    int x = 8;
    // Checkbox Ambient-Sync
    int cb = 18;
    uint16_t cbg = wled_list[i].ambient_sync ? tft.color565(40, 140, 90) : tft.color565(50, 55, 65);
    tft.fillRoundRect(x, y + 4, cb, cb, 3, cbg);
    if (wled_list[i].ambient_sync) {
      tft.drawLine(x + 4, y + 13, x + 7, y + 17, TFT_WHITE);
      tft.drawLine(x + 7, y + 17, x + 14, y + 8, TFT_WHITE);
    }
    wled_btn_add(x, y, cb + 4, row_h, 100 + i);  // toggle sync

    // Name + IP
    int nx = x + cb + 8;
    int nw = SCREEN_W - nx - 70;
    tft.fillRoundRect(nx, y, nw, row_h - 2, 5, tft.color565(45, 55, 75));
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(FARBE_TEXT, tft.color565(45, 55, 75));
    tft.drawString(wled_list[i].name, nx + 6, y + (row_h - 2) / 2, 1);
    tft.setTextColor(tft.color565(150, 160, 175), tft.color565(45, 55, 75));
    tft.drawString(wled_list[i].ip, nx + 6, y + (row_h - 2) / 2 + 10, 1);
    wled_btn_add(nx, y, nw, row_h - 2, 200 + i);  // open control

    // Löschen
    int dx = SCREEN_W - 58;
    tft.fillRoundRect(dx, y, 50, row_h - 2, 5, tft.color565(120, 50, 50));
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, tft.color565(120, 50, 50));
    tft.drawString("Del", dx + 25, y + (row_h - 2) / 2, 1);
    wled_btn_add(dx, y, 50, row_h - 2, 300 + i);

    y += row_h + 4;
    if (y > SCREEN_H - 50) break;
  }

  if (wled_count == 0) {
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(tft.color565(140, 150, 160), FARBE_HINTERGRUND);
    tft.drawString("Keine WLEDs gespeichert", SCREEN_W / 2, HEADER_HOEHE + 60, 2);
    tft.drawString("IP + Name hinzufuegen", SCREEN_W / 2, HEADER_HOEHE + 82, 1);
  }

  // + Hinzufügen
  int bw = 140, bh = 28;
  int bx = (SCREEN_W - bw) / 2;
  int by = SCREEN_H - 36;
  tft.fillRoundRect(bx, by, bw, bh, 6, tft.color565(40, 110, 160));
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(40, 110, 160));
  tft.drawString("+ Hinzufuegen", bx + bw / 2, by + bh / 2, 2);
  wled_btn_add(bx, by, bw, bh, 1);

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(tft.color565(120, 130, 140), FARBE_HINTERGRUND);
  tft.drawString("Sync-Box = Ambient", SCREEN_W / 2, by - 12, 1);
}

static void wled_steuern_zeichnen() {
  wled_btn_clear();
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);
  if (wled_sel < 0 || !wled_list[wled_sel].belegt) {
    wled_ui_mode = 0;
    wled_liste_zeichnen();
    return;
  }

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString(wled_list[wled_sel].name, SCREEN_W / 2, HEADER_HOEHE + 2, 2);
  tft.setTextColor(tft.color565(140, 150, 160), FARBE_HINTERGRUND);
  tft.drawString(wled_list[wled_sel].ip, SCREEN_W / 2, HEADER_HOEHE + 18, 1);
  if (wled_info_line.length() > 0) {
    tft.drawString(wled_info_line, SCREEN_W / 2, HEADER_HOEHE + 30, 1);
  }

  int y = HEADER_HOEHE + 42;
  int btn_h = 24;

  // An / Aus
  int x = 12;
  uint16_t bgOn = wled_on ? tft.color565(40, 140, 80) : tft.color565(50, 55, 65);
  tft.fillRoundRect(x, y, 70, btn_h, 5, bgOn);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, bgOn);
  tft.drawString("An", x + 35, y + btn_h / 2, 2);
  wled_btn_add(x, y, 70, btn_h, 10);

  x = 90;
  uint16_t bgOff = !wled_on ? tft.color565(140, 50, 50) : tft.color565(50, 55, 65);
  tft.fillRoundRect(x, y, 70, btn_h, 5, bgOff);
  tft.setTextColor(FARBE_TEXT, bgOff);
  tft.drawString("Aus", x + 35, y + btn_h / 2, 2);
  wled_btn_add(x, y, 70, btn_h, 11);

  // Helligkeit
  x = 170;
  tft.fillRoundRect(x, y, 36, btn_h, 5, tft.color565(50, 55, 65));
  tft.setTextColor(FARBE_TEXT, tft.color565(50, 55, 65));
  tft.drawString("-", x + 18, y + btn_h / 2, 2);
  wled_btn_add(x, y, 36, btn_h, 12);
  char hb[8];
  snprintf(hb, sizeof(hb), "%d", (wled_bri * 100) / 255);
  tft.fillRect(x + 40, y, 40, btn_h, tft.color565(30, 40, 55));
  tft.drawString(hb, x + 60, y + btn_h / 2, 2);
  tft.fillRoundRect(x + 84, y, 36, btn_h, 5, tft.color565(50, 55, 65));
  tft.drawString("+", x + 102, y + btn_h / 2, 2);
  wled_btn_add(x + 84, y, 36, btn_h, 13);

  // Farben
  y += 28;
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(tft.color565(170, 180, 190), FARBE_HINTERGRUND);
  tft.drawString("Farbe", SCREEN_W / 2, y, 1);
  y += 12;
  struct { uint8_t r,g,b; } cols[] = {
    {255,0,0},{0,255,0},{0,80,255},{255,180,0},{255,0,180},{0,220,200},
    {255,255,255},{255,100,40},{120,0,255},{180,180,40}
  };
  int n = 10;
  int sw = 26, gap = 5;
  int total = n * sw + (n - 1) * gap;
  int sx = (SCREEN_W - total) / 2;
  for (int i = 0; i < n; i++) {
    int px = sx + i * (sw + gap);
    uint16_t c = tft.color565(cols[i].r, cols[i].g, cols[i].b);
    tft.fillRoundRect(px, y, sw, sw, 4, c);
    if (wled_col_r == cols[i].r && wled_col_g == cols[i].g && wled_col_b == cols[i].b) {
      tft.drawRoundRect(px - 1, y - 1, sw + 2, sw + 2, 4, TFT_WHITE);
    }
    wled_btn_add(px, y, sw, sw, 20 + i);
  }

  // Effekte (WLED fx IDs)
  y += sw + 4;
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(tft.color565(170, 180, 190), FARBE_HINTERGRUND);
  tft.drawString("Effekt", SCREEN_W / 2, y, 1);
  y += 12;
  // id, name
  struct { int id; const char* name; } fxs[] = {
    {0, "Solid"}, {1, "Blink"}, {2, "Breathe"}, {9, "Rainbow"},
    {46, "Fire"}, {67, "Meteor"}, {88, "Plasma"}, {115, "Candle"}
  };
  int fxn = 8;
  int fw = 68, fh = 20;
  for (int i = 0; i < fxn; i++) {
    int col = i % 4;
    int row = i / 4;
    int fx = 8 + col * (fw + 8);
    int fy = y + row * (fh + 4);
    bool akt = (wled_fx == fxs[i].id);
    uint16_t bg = akt ? tft.color565(70, 100, 150) : tft.color565(50, 55, 65);
    tft.fillRoundRect(fx, fy, fw, fh, 4, bg);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, bg);
    tft.drawString(fxs[i].name, fx + fw / 2, fy + fh / 2, 1);
    wled_btn_add(fx, fy, fw, fh, 40 + i);
  }

  // Senden + Zurück
  y = SCREEN_H - 32;
  tft.fillRoundRect(12, y, 100, 24, 6, tft.color565(40, 140, 90));
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(40, 140, 90));
  tft.drawString("Senden", 62, y + 12, 2);
  wled_btn_add(12, y, 100, 24, 2);

  tft.fillRoundRect(SCREEN_W - 112, y, 100, 24, 6, tft.color565(60, 65, 80));
  tft.setTextColor(FARBE_TEXT, tft.color565(60, 65, 80));
  tft.drawString("Liste", SCREEN_W - 62, y + 12, 2);
  wled_btn_add(SCREEN_W - 112, y, 100, 24, 3);
}

static void wled_add_zeichnen() {
  wled_btn_clear();
  tft.fillRect(0, HEADER_HOEHE, SCREEN_W, SCREEN_H - HEADER_HOEHE, FARBE_HINTERGRUND);

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(FARBE_TEXT, FARBE_HINTERGRUND);
  tft.drawString(wled_add_step == 0 ? "IP-Adresse" : "Name vergeben", SCREEN_W / 2, HEADER_HOEHE + 6, 2);

  // Anzeige Eingabe
  tft.fillRoundRect(20, HEADER_HOEHE + 30, SCREEN_W - 40, 28, 5, tft.color565(30, 40, 55));
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(30, 40, 55));
  if (wled_edit_len > 0) tft.drawString(wled_edit_buf, SCREEN_W / 2, HEADER_HOEHE + 44, 2);
  else tft.drawString(wled_add_step == 0 ? "z.B. 192.168.1.50" : "z.B. Wohnzimmer", SCREEN_W / 2, HEADER_HOEHE + 44, 1);

  // Tastatur: Ziffern + Punkt für IP; für Name A-Z kompakt
  int y = HEADER_HOEHE + 68;
  if (wled_add_step == 0) {
    const char* keys = "1234567890.";
    int kw = 28, kh = 28, gap = 4;
    for (int i = 0; i < 11; i++) {
      int col = i % 6;
      int row = i / 6;
      int kx = 12 + col * (kw + gap);
      int ky = y + row * (kh + gap);
      tft.fillRoundRect(kx, ky, kw, kh, 4, tft.color565(50, 55, 70));
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(FARBE_TEXT, tft.color565(50, 55, 70));
      char s[2] = { keys[i], 0 };
      tft.drawString(s, kx + kw / 2, ky + kh / 2, 2);
      wled_btn_add(kx, ky, kw, kh, 500 + i);
    }
  } else {
    const char* keys = "ABCDEFGHIJKLMNOPQRSTUVWXYZ ";
    int kw = 28, kh = 24, gap = 3;
    for (int i = 0; i < 27; i++) {
      int col = i % 9;
      int row = i / 9;
      int kx = 8 + col * (kw + gap);
      int ky = y + row * (kh + gap);
      tft.fillRoundRect(kx, ky, kw, kh, 3, tft.color565(50, 55, 70));
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(FARBE_TEXT, tft.color565(50, 55, 70));
      char s[2] = { keys[i], 0 };
      if (keys[i] == ' ') tft.drawString("_", kx + kw / 2, ky + kh / 2, 1);
      else tft.drawString(s, kx + kw / 2, ky + kh / 2, 1);
      wled_btn_add(kx, ky, kw, kh, 500 + i);
    }
  }

  // BS / OK / Abbruch
  int by = SCREEN_H - 36;
  tft.fillRoundRect(8, by, 70, 28, 5, tft.color565(100, 60, 50));
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(FARBE_TEXT, tft.color565(100, 60, 50));
  tft.drawString("BS", 43, by + 14, 2);
  wled_btn_add(8, by, 70, 28, 4);

  tft.fillRoundRect(90, by, 90, 28, 5, tft.color565(40, 130, 80));
  tft.setTextColor(FARBE_TEXT, tft.color565(40, 130, 80));
  tft.drawString(wled_add_step == 0 ? "Weiter" : "OK", 135, by + 14, 2);
  wled_btn_add(90, by, 90, 28, 5);

  tft.fillRoundRect(SCREEN_W - 98, by, 90, 28, 5, tft.color565(60, 65, 80));
  tft.setTextColor(FARBE_TEXT, tft.color565(60, 65, 80));
  tft.drawString("Abbruch", SCREEN_W - 53, by + 14, 2);
  wled_btn_add(SCREEN_W - 98, by, 90, 28, 6);
}

void wled_zeichnen() {
  if (wled_ui_mode == 1) wled_steuern_zeichnen();
  else if (wled_ui_mode == 2) wled_add_zeichnen();
  else wled_liste_zeichnen();
}

void wled_starten() {
  wled_laden();
  wled_ui_mode = 0;
  wled_sel = -1;
  wled_info_line = "";
  wled_zeichnen();
}

void wled_touch_behandeln() {
  int id = wled_btn_hit();
  if (id < 0) return;

  if (wled_ui_mode == 0) {
    if (id == 1) {
      if (wled_count >= WLED_MAX) return;
      wled_ui_mode = 2;
      wled_add_step = 0;
      wled_edit_len = 0;
      wled_edit_buf[0] = 0;
      wled_pending_ip[0] = 0;
      wled_zeichnen();
      return;
    }
    if (id >= 100 && id < 100 + WLED_MAX) {
      int i = id - 100;
      if (wled_list[i].belegt) {
        wled_list[i].ambient_sync = !wled_list[i].ambient_sync;
        wled_speichern();
        wled_zeichnen();
      }
      return;
    }
    if (id >= 200 && id < 200 + WLED_MAX) {
      int i = id - 200;
      if (wled_list[i].belegt) {
        wled_sel = i;
        wled_ui_mode = 1;
        wled_info_line = "";
        String info;
        if (wled_http_get_info(wled_list[i].ip, info)) wled_info_line = info;
        else wled_info_line = "nicht erreichbar";
        wled_zeichnen();
      }
      return;
    }
    if (id >= 300 && id < 300 + WLED_MAX) {
      int i = id - 300;
      if (wled_list[i].belegt) {
        wled_list[i].belegt = false;
        wled_list[i].name[0] = 0;
        wled_list[i].ip[0] = 0;
        wled_count = 0;
        for (int k = 0; k < WLED_MAX; k++) if (wled_list[k].belegt) wled_count++;
        wled_speichern();
        wled_zeichnen();
      }
      return;
    }
  } else if (wled_ui_mode == 1) {
    if (id == 3) { wled_ui_mode = 0; wled_sel = -1; wled_zeichnen(); return; }
    if (id == 10) { wled_on = true; wled_senden(wled_sel); wled_zeichnen(); return; }
    if (id == 11) { wled_on = false; wled_senden(wled_sel); wled_zeichnen(); return; }
    if (id == 12) {
      if (wled_bri >= 15) wled_bri -= 15; else wled_bri = 1;
      wled_senden(wled_sel); wled_zeichnen(); return;
    }
    if (id == 13) {
      if (wled_bri <= 240) wled_bri += 15; else wled_bri = 255;
      wled_senden(wled_sel); wled_zeichnen(); return;
    }
    if (id == 2) { wled_senden(wled_sel); return; }
    if (id >= 20 && id < 30) {
      struct { uint8_t r,g,b; } cols[] = {
        {255,0,0},{0,255,0},{0,80,255},{255,180,0},{255,0,180},{0,220,200},
        {255,255,255},{255,100,40},{120,0,255},{180,180,40}
      };
      int i = id - 20;
      wled_col_r = cols[i].r; wled_col_g = cols[i].g; wled_col_b = cols[i].b;
      wled_fx = 0;
      wled_senden(wled_sel);
      wled_zeichnen();
      return;
    }
    if (id >= 40 && id < 48) {
      int fxs[] = {0, 1, 2, 9, 46, 67, 88, 115};
      wled_fx = fxs[id - 40];
      wled_senden(wled_sel);
      wled_zeichnen();
      return;
    }
  } else if (wled_ui_mode == 2) {
    if (id == 6) { wled_ui_mode = 0; wled_zeichnen(); return; }
    if (id == 4) {
      if (wled_edit_len > 0) {
        wled_edit_len--;
        wled_edit_buf[wled_edit_len] = 0;
        wled_zeichnen();
      }
      return;
    }
    if (id == 5) {
      if (wled_add_step == 0) {
        if (wled_edit_len < 7) return;
        strncpy(wled_pending_ip, wled_edit_buf, WLED_IP_LEN - 1);
        wled_pending_ip[WLED_IP_LEN - 1] = 0;
        wled_add_step = 1;
        wled_edit_len = 0;
        wled_edit_buf[0] = 0;
        wled_zeichnen();
        return;
      }
      // Name speichern
      if (wled_edit_len < 1) return;
      int slot = -1;
      for (int i = 0; i < WLED_MAX; i++) {
        if (!wled_list[i].belegt) { slot = i; break; }
      }
      if (slot < 0) { wled_ui_mode = 0; wled_zeichnen(); return; }
      strncpy(wled_list[slot].name, wled_edit_buf, WLED_NAME_LEN - 1);
      wled_list[slot].name[WLED_NAME_LEN - 1] = 0;
      strncpy(wled_list[slot].ip, wled_pending_ip, WLED_IP_LEN - 1);
      wled_list[slot].ip[WLED_IP_LEN - 1] = 0;
      wled_list[slot].ambient_sync = false;
      wled_list[slot].belegt = true;
      wled_count++;
      wled_speichern();
      wled_ui_mode = 0;
      wled_zeichnen();
      return;
    }
    if (id >= 500 && id < 540) {
      int maxl = (wled_add_step == 0) ? (WLED_IP_LEN - 1) : (WLED_NAME_LEN - 1);
      if (wled_edit_len >= maxl) return;
      char ch = 0;
      if (wled_add_step == 0) {
        const char* keys = "1234567890.";
        int ki = id - 500;
        if (ki >= 0 && ki < 11) ch = keys[ki];
      } else {
        const char* keys = "ABCDEFGHIJKLMNOPQRSTUVWXYZ ";
        int ki = id - 500;
        if (ki >= 0 && ki < 27) ch = keys[ki];
      }
      if (ch) {
        wled_edit_buf[wled_edit_len++] = ch;
        wled_edit_buf[wled_edit_len] = 0;
        wled_zeichnen();
      }
      return;
    }
  }
}

