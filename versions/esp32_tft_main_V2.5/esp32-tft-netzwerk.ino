// ============================================================================
//  NETZWERK-DIENSTE V2.4: Web-UI, SD-Browser, Einstellungen, Web-OTA
//  USE_ARDUINO_OTA 1 = zusaetzlich IDE-Netzwerk-Port
// ============================================================================

#ifndef USE_ARDUINO_OTA
#define USE_ARDUINO_OTA  0
#endif

#if USE_ARDUINO_OTA
#include <ArduinoOTA.h>
#endif
#include <ESPmDNS.h>
#include <WebServer.h>
#include <Update.h>

WebServer netz_server(80);
static const char* NETZ_HOSTNAME = "esp32-tft";
static const char* OTA_PASSWORT = "1234";

extern int standby_minuten;
extern int bildschirm_rotation;
extern bool boot_screen_aktiv;
extern bool led_aktiv;
extern bool led_ambient;
extern bool led_status_modus;
extern bool led_statusleiste_ambient;
extern uint8_t led_helligkeit;
extern uint8_t led_ambient_r, led_ambient_g, led_ambient_b, led_ambient_w;
extern uint8_t led_ambient_anim;
extern uint8_t led_ambient_gradient;
extern void config_speichern();
extern void led_aktualisieren();
extern void wled_ambient_sync();
extern int boot_mode;
extern int boot_idx;
extern int status_akku_prozent;
extern bool ota_web_aktiv;

// sd_stand: Struktur in esp32-tft-sd.ino – wir nutzen nur mount_ok
// (Arduino-Mehrdatei: Typ ist sichtbar wenn sd.ino geladen)

static String netz_html_head(const char* title) {
  String s;
  s.reserve(900);
  s += F("<!DOCTYPE html><html><head><meta charset='utf-8'>"
         "<meta name='viewport' content='width=device-width,initial-scale=1'>"
         "<title>");
  s += title;
  s += F("</title><style>"
         "body{margin:0;background:#0b1220;color:#e8eef7;font-family:system-ui,sans-serif}"
         "header{background:linear-gradient(90deg,#12263f,#1a3a5c);padding:14px 18px;border-bottom:1px solid #2a4a6e}"
         "header h1{margin:0;font-size:1.25rem}header p{margin:4px 0 0;color:#9bb3cc;font-size:.9rem}"
         "nav{display:flex;flex-wrap:wrap;gap:8px;padding:12px 18px;background:#0f1a2c;border-bottom:1px solid #243554}"
         "nav a{color:#7ec8ff;text-decoration:none;padding:6px 12px;border:1px solid #2a4a6e;border-radius:6px;background:#152238}"
         "nav a:hover{background:#1c3350}"
         "main{padding:16px 18px;max-width:900px;margin:0 auto}"
         ".card{background:#132033;border:1px solid #2a4a6e;border-radius:10px;padding:14px 16px;margin:0 0 14px}"
         ".card h2{margin:0 0 10px;font-size:1.05rem;color:#9fd0ff}"
         ".grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));gap:10px}"
         ".kv{display:flex;justify-content:space-between;gap:8px;padding:6px 0;border-bottom:1px solid #1e3048;align-items:center}"
         ".kv:last-child{border-bottom:none}.k{color:#9bb3cc}.v{font-weight:600}"
         "table{width:100%;border-collapse:collapse;font-size:.92rem}"
         "th,td{text-align:left;padding:8px 6px;border-bottom:1px solid #1e3048}"
         "th{color:#9bb3cc;font-weight:600}"
         "a.file{color:#7ec8ff}button,input[type=submit]{background:#2a6fb0;color:#fff;border:0;border-radius:6px;padding:8px 14px;cursor:pointer}"
         "select,input[type=number],input[type=file]{background:#0f1a2c;color:#e8eef7;border:1px solid #2a4a6e;border-radius:6px;padding:6px 8px}"
         ".ok{color:#6ddea0}.err{color:#f08080}.muted{color:#8aa0b8;font-size:.85rem}"
         "</style></head><body>");
  return s;
}

static String netz_nav() {
  return String(F(
    "<nav>"
    "<a href='/'>Uebersicht</a>"
    "<a href='/settings'>Einstellungen</a>"
    "<a href='/sd'>SD-Karte</a>"
    "<a href='/update'>OTA Update</a>"
    "</nav>"
  ));
}

static void netz_handle_root() {
  String s = netz_html_head("ESP32 TFT");
  s += F("<header><h1>ESP32 TFT – Turios Panel</h1><p>");
  s += FIRMWARE_VERSION;
  s += F(" · ");
  s += WiFi.localIP().toString();
  s += F("</p></header>");
  s += netz_nav();
  s += F("<main>");

  s += F("<div class='card'><h2>System</h2><div class='grid'>");
  s += F("<div class='kv'><span class='k'>Firmware</span><span class='v'>");
  s += FIRMWARE_VERSION;
  s += F("</span></div>");
  s += F("<div class='kv'><span class='k'>Hostname</span><span class='v'>esp32-tft.local</span></div>");
  s += F("<div class='kv'><span class='k'>IP</span><span class='v'>");
  s += WiFi.localIP().toString();
  s += F("</span></div>");
  s += F("<div class='kv'><span class='k'>SSID</span><span class='v'>");
  s += WiFi.SSID();
  s += F("</span></div>");
  s += F("<div class='kv'><span class='k'>RSSI</span><span class='v'>");
  s += String(WiFi.RSSI());
  s += F(" dBm</span></div>");
  s += F("<div class='kv'><span class='k'>Free Heap</span><span class='v'>");
  s += String(ESP.getFreeHeap());
  s += F(" B</span></div>");
  s += F("<div class='kv'><span class='k'>Uptime</span><span class='v'>");
  s += String(millis() / 1000);
  s += F(" s</span></div>");
  s += F("<div class='kv'><span class='k'>SD</span><span class='v ");
  s += sd_stand.mount_ok ? F("ok'>OK") : F("err'>fehlt");
  s += F("</span></div>");
  s += F("<div class='kv'><span class='k'>Akku</span><span class='v'>");
  s += String(status_akku_prozent);
  s += F(" %</span></div>");
  s += F("</div></div>");

  s += F("<div class='card'><h2>Schnellzugriff</h2>"
         "<p><a class='file' href='/sd'>SD-Dateibrowser</a> · "
         "<a class='file' href='/settings'>Einstellungen aendern</a> · "
         "<a class='file' href='/update'>Firmware OTA</a></p>"
         "<p class='muted'>Display 2,8&quot; 320×240 ILI9341 · Touch XPT2046 · LED SK6812 ×6</p>"
         "</div>");

  s += F("<div class='card'><h2>Aktuelle Einstellungen</h2><div class='grid'>");
  s += F("<div class='kv'><span class='k'>Standby</span><span class='v'>");
  s += (standby_minuten == 0) ? String("aus") : (String(standby_minuten) + " min");
  s += F("</span></div>");
  s += F("<div class='kv'><span class='k'>Rotation</span><span class='v'>");
  s += (bildschirm_rotation == 1) ? "0°" : "180°";
  s += F("</span></div>");
  s += F("<div class='kv'><span class='k'>Boot-Screen</span><span class='v'>");
  s += boot_screen_aktiv ? "An" : "Aus";
  s += F("</span></div>");
  s += F("<div class='kv'><span class='k'>LED Aktiv</span><span class='v'>");
  s += led_aktiv ? "An" : "Aus";
  s += F("</span></div>");
  s += F("<div class='kv'><span class='k'>Ambient</span><span class='v'>");
  s += led_ambient ? "An" : "Aus";
  s += F("</span></div>");
  s += F("<div class='kv'><span class='k'>LED Helligkeit</span><span class='v'>");
  s += String((led_helligkeit * 100) / 255);
  s += F(" %</span></div>");
  s += F("</div></div>");

  s += F("</main></body></html>");
  netz_server.send(200, "text/html", s);
}

static void netz_handle_settings_get() {
  String s = netz_html_head("Einstellungen");
  s += F("<header><h1>Einstellungen</h1><p>Werte werden auf der SD in /config.txt gespeichert</p></header>");
  s += netz_nav();
  s += F("<main><form method='POST' action='/settings'>");

  s += F("<div class='card'><h2>Allgemein</h2>");
  s += F("<div class='kv'><span class='k'>Standby (Minuten, 0=aus)</span>"
         "<input type='number' name='standby' min='0' max='120' value='");
  s += String(standby_minuten);
  s += F("'></div>");
  s += F("<div class='kv'><span class='k'>Rotation</span><select name='rot'>");
  s += (bildschirm_rotation == 1) ? F("<option value='1' selected>0°</option>") : F("<option value='1'>0°</option>");
  s += (bildschirm_rotation == 3) ? F("<option value='3' selected>180°</option>") : F("<option value='3'>180°</option>");
  s += F("</select></div>");
  s += F("<div class='kv'><span class='k'>Boot-Screen</span><select name='boot'>");
  s += boot_screen_aktiv ? F("<option value='1' selected>An</option><option value='0'>Aus</option>")
                         : F("<option value='1'>An</option><option value='0' selected>Aus</option>");
  s += F("</select></div>");
  s += F("<div class='kv'><span class='k'>Web-OTA</span><select name='ota_web'>");
  s += ota_web_aktiv ? F("<option value='1' selected>An</option><option value='0'>Aus</option>")
                     : F("<option value='1'>An</option><option value='0' selected>Aus</option>");
  s += F("</select></div></div>");

  s += F("<div class='card'><h2>LED</h2>");
  s += F("<div class='kv'><span class='k'>Aktiv</span><select name='led_aktiv'>");
  s += led_aktiv ? F("<option value='1' selected>An</option><option value='0'>Aus</option>")
                 : F("<option value='1'>An</option><option value='0' selected>Aus</option>");
  s += F("</select></div>");
  s += F("<div class='kv'><span class='k'>Ambient</span><select name='led_ambient'>");
  s += led_ambient ? F("<option value='1' selected>An</option><option value='0'>Aus</option>")
                   : F("<option value='1'>An</option><option value='0' selected>Aus</option>");
  s += F("</select></div>");
  s += F("<div class='kv'><span class='k'>Status-LEDs</span><select name='led_status'>");
  s += led_status_modus ? F("<option value='1' selected>An</option><option value='0'>Aus</option>")
                        : F("<option value='1'>An</option><option value='0' selected>Aus</option>");
  s += F("</select></div>");
  s += F("<div class='kv'><span class='k'>Statusleiste Ambient</span><select name='led_header'>");
  s += led_statusleiste_ambient ? F("<option value='1' selected>An</option><option value='0'>Aus</option>")
                                : F("<option value='1'>An</option><option value='0' selected>Aus</option>");
  s += F("</select></div>");
  s += F("<div class='kv'><span class='k'>Helligkeit 0–255</span>"
         "<input type='number' name='led_bri' min='0' max='255' value='");
  s += String(led_helligkeit);
  s += F("'></div>");
  s += F("<div class='kv'><span class='k'>Ambient RGB</span>"
         "<span><input type='number' name='led_r' min='0' max='255' value='");
  s += String(led_ambient_r);
  s += F("' style='width:4.5em'> "
         "<input type='number' name='led_g' min='0' max='255' value='");
  s += String(led_ambient_g);
  s += F("' style='width:4.5em'> "
         "<input type='number' name='led_b' min='0' max='255' value='");
  s += String(led_ambient_b);
  s += F("' style='width:4.5em'></span></div>");
  s += F("<div class='kv'><span class='k'>Animation</span><select name='led_anim'>");
  {
    const char* anames[] = { "Fest", "Atem", "Lauf" };
    for (int i = 0; i < 3; i++) {
      s += F("<option value='");
      s += String(i);
      s += (led_ambient_anim == (uint8_t)i) ? F("' selected>") : F("'>");
      s += anames[i];
      s += F("</option>");
    }
  }
  s += F("</select></div>");
  s += F("<div class='kv'><span class='k'>Verlauf</span><select name='led_grad'>");
  {
    const char* gnames[] = { "Aus", "Regenbogen", "Sonne", "Ozean" };
    for (int i = 0; i < 4; i++) {
      s += F("<option value='");
      s += String(i);
      s += (led_ambient_gradient == (uint8_t)i) ? F("' selected>") : F("'>");
      s += gnames[i];
      s += F("</option>");
    }
  }
  s += F("</select></div></div>");

  s += F("<p><input type='submit' value='Speichern'></p>");
  s += F("<p class='muted'>Rotation greift nach Neustart oder Display-Wechsel vollstaendig.</p>");
  s += F("</form></main></body></html>");
  netz_server.send(200, "text/html", s);
}

static void netz_handle_settings_post() {
  if (netz_server.hasArg("standby")) {
    standby_minuten = constrain(netz_server.arg("standby").toInt(), 0, 120);
  }
  if (netz_server.hasArg("rot")) {
    int r = netz_server.arg("rot").toInt();
    if (r == 1 || r == 3) bildschirm_rotation = r;
  }
  if (netz_server.hasArg("boot")) {
    boot_screen_aktiv = (netz_server.arg("boot").toInt() != 0);
  }
  if (netz_server.hasArg("ota_web")) {
    ota_web_aktiv = (netz_server.arg("ota_web").toInt() != 0);
  }
  if (netz_server.hasArg("led_aktiv")) led_aktiv = (netz_server.arg("led_aktiv").toInt() != 0);
  if (netz_server.hasArg("led_ambient")) led_ambient = (netz_server.arg("led_ambient").toInt() != 0);
  if (netz_server.hasArg("led_status")) led_status_modus = (netz_server.arg("led_status").toInt() != 0);
  if (netz_server.hasArg("led_header")) led_statusleiste_ambient = (netz_server.arg("led_header").toInt() != 0);
  if (netz_server.hasArg("led_bri")) {
    int v = netz_server.arg("led_bri").toInt();
    led_helligkeit = (uint8_t)constrain(v, 0, 255);
  }
  if (netz_server.hasArg("led_r")) led_ambient_r = (uint8_t)constrain(netz_server.arg("led_r").toInt(), 0, 255);
  if (netz_server.hasArg("led_g")) led_ambient_g = (uint8_t)constrain(netz_server.arg("led_g").toInt(), 0, 255);
  if (netz_server.hasArg("led_b")) led_ambient_b = (uint8_t)constrain(netz_server.arg("led_b").toInt(), 0, 255);
  if (netz_server.hasArg("led_anim")) led_ambient_anim = (uint8_t)constrain(netz_server.arg("led_anim").toInt(), 0, 2);
  if (netz_server.hasArg("led_grad")) led_ambient_gradient = (uint8_t)constrain(netz_server.arg("led_grad").toInt(), 0, 3);

  config_speichern();
  led_aktualisieren();
  wled_ambient_sync();

  netz_server.sendHeader("Location", "/settings");
  netz_server.send(303, "text/plain", "OK");
}

static String netz_sd_path_arg() {
  String path = netz_server.hasArg("path") ? netz_server.arg("path") : "/";
  if (path.length() == 0) path = "/";
  if (!path.startsWith("/")) path = "/" + path;
  if (path.indexOf("..") >= 0) path = "/";
  return path;
}

static void netz_handle_sd() {
  if (!sd_stand.mount_ok) {
    String s = netz_html_head("SD");
    s += F("<header><h1>SD-Karte</h1></header>");
    s += netz_nav();
    s += F("<main><div class='card'><p class='err'>SD nicht gemountet.</p></div></main></body></html>");
    netz_server.send(200, "text/html", s);
    return;
  }

  String path = netz_sd_path_arg();
  String s = netz_html_head("SD");
  s += F("<header><h1>SD-Karte</h1><p>");
  s += path;
  s += F("</p></header>");
  s += netz_nav();
  s += F("<main><div class='card'>");

  if (path != "/") {
    String parent = path;
    if (parent.endsWith("/") && parent.length() > 1) parent.remove(parent.length() - 1);
    int slash = parent.lastIndexOf('/');
    String up = (slash <= 0) ? "/" : parent.substring(0, slash);
    if (up.length() == 0) up = "/";
    s += F("<p><a class='file' href='/sd?path=");
    s += up;
    s += F("'>.. (hoch)</a></p>");
  }

  s += F("<table><tr><th>Name</th><th>Groesse</th><th></th></tr>");

  sd_bus_sichern();
  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) {
    sd_bus_freigeben();
    s += F("</table><p class='err'>Ordner nicht lesbar</p></div></main></body></html>");
    netz_server.send(200, "text/html", s);
    return;
  }

  File f = dir.openNextFile();
  int n = 0;
  while (f && n < 80) {
    String name = f.name();
    int sl = name.lastIndexOf('/');
    if (sl >= 0) name = name.substring(sl + 1);
    if (name.length() == 0) { f = dir.openNextFile(); continue; }

    String full = path;
    if (!full.endsWith("/")) full += "/";
    full += name;

    s += F("<tr><td>");
    if (f.isDirectory()) {
      s += F("[DIR] <a class='file' href='/sd?path=");
      s += full;
      s += F("'>");
      s += name;
      s += F("/</a>");
    } else {
      s += name;
    }
    s += F("</td><td>");
    if (!f.isDirectory()) s += String((uint32_t)f.size());
    else s += F("-");
    s += F("</td><td>");
    if (!f.isDirectory()) {
      s += F("<a class='file' href='/sd/download?path=");
      s += full;
      s += F("'>Download</a>");
    }
    s += F("</td></tr>");
    f.close();
    f = dir.openNextFile();
    n++;
  }
  dir.close();
  sd_bus_freigeben();

  s += F("</table>");
  if (n == 0) s += F("<p class='muted'>Ordner leer oder keine Eintraege.</p>");
  s += F("</div></main></body></html>");
  netz_server.send(200, "text/html", s);
}

static void netz_handle_sd_download() {
  if (!sd_stand.mount_ok) {
    netz_server.send(503, "text/plain", "SD fehlt");
    return;
  }
  String path = netz_sd_path_arg();
  if (path.indexOf("..") >= 0) {
    netz_server.send(400, "text/plain", "bad path");
    return;
  }
  sd_bus_sichern();
  File f = SD.open(path, FILE_READ);
  if (!f || f.isDirectory()) {
    if (f) f.close();
    sd_bus_freigeben();
    netz_server.send(404, "text/plain", "not found");
    return;
  }
  String fname = path;
  int sl = fname.lastIndexOf('/');
  if (sl >= 0) fname = fname.substring(sl + 1);
  netz_server.sendHeader("Content-Disposition", "attachment; filename=\"" + fname + "\"");
  netz_server.streamFile(f, "application/octet-stream");
  f.close();
  sd_bus_freigeben();
}

static void netz_handle_update() {
  String s = netz_html_head("OTA");
  s += F("<header><h1>OTA Update</h1><p>Firmware-.bin hochladen</p></header>");
  s += netz_nav();
  if (!ota_web_aktiv) {
    s += F("<main><div class='card'><p class='err'>Web-OTA ist in den Einstellungen "
           "deaktiviert.</p><p class='muted'>Am Geraet: Einstellungen → OTA → An</p>"
           "</div></main></body></html>");
    netz_server.send(200, "text/html", s);
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    s += F("<main><div class='card'><p class='err'>Kein WLAN.</p></div></main></body></html>");
    netz_server.send(200, "text/html", s);
    return;
  }
  s += F("<main><div class='card'>"
         "<form method='POST' action='/update' enctype='multipart/form-data'>"
         "<p><input type='file' name='update' accept='.bin' required></p>"
         "<p><input type='submit' value='Flashen'></p>"
         "<p class='muted'>Nach Erfolg startet das Geraet neu.</p>"
         "</form></div></main></body></html>");
  netz_server.send(200, "text/html", s);
}

static void netz_handle_update_post() {
  if (!ota_web_aktiv) return;
  HTTPUpload& u = netz_server.upload();
  if (u.status == UPLOAD_FILE_START) {
    Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (u.status == UPLOAD_FILE_WRITE) {
    Update.write(u.buf, u.currentSize);
  } else if (u.status == UPLOAD_FILE_END) {
    Update.end(true);
  }
}

static void netz_handle_update_finish() {
  if (!ota_web_aktiv) {
    netz_server.send(403, "text/plain", "OTA deaktiviert");
    return;
  }
  if (Update.hasError()) {
    netz_server.send(500, "text/plain", "Fehler");
  } else {
    netz_server.send(200, "text/plain", "OK - Neustart");
    delay(400);
    ESP.restart();
  }
}

static bool netz_server_gestartet = false;

void netzwerk_dienste_einrichten() {
  if (WiFi.status() != WL_CONNECTED) return;

  // mDNS + Routen: auch erneut aufrufbar (Settings „Dienste neu starten“)
  if (MDNS.begin(NETZ_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
#if USE_ARDUINO_OTA
    MDNS.addService("arduino", "tcp", 3232);
#endif
  }

#if USE_ARDUINO_OTA
  ArduinoOTA.setHostname(NETZ_HOSTNAME);
  if (strlen(OTA_PASSWORT) > 0) ArduinoOTA.setPassword(OTA_PASSWORT);
  ArduinoOTA.begin();
#endif

  netz_server.on("/", HTTP_GET, netz_handle_root);
  netz_server.on("/settings", HTTP_GET, netz_handle_settings_get);
  netz_server.on("/settings", HTTP_POST, netz_handle_settings_post);
  netz_server.on("/sd", HTTP_GET, netz_handle_sd);
  netz_server.on("/sd/download", HTTP_GET, netz_handle_sd_download);
  netz_server.on("/update", HTTP_GET, netz_handle_update);
  netz_server.on("/update", HTTP_POST, netz_handle_update_finish, netz_handle_update_post);
  netz_server.onNotFound([]() {
    netz_server.send(404, "text/plain", "404 – siehe / /settings /sd /update");
  });
  netz_server.begin();
  netz_server_gestartet = true;
}

void netzwerk_dienste_tick() {
  if (WiFi.status() != WL_CONNECTED) return;
  // Spaetes WLAN: Server nachziehen (verhindert „OTA tot“ nach Timeout beim Boot)
  if (!netz_server_gestartet) {
    netzwerk_dienste_einrichten();
    if (!netz_server_gestartet) return;
  }
#if USE_ARDUINO_OTA
  if (ota_web_aktiv) ArduinoOTA.handle();
#endif
  netz_server.handleClient();
}
