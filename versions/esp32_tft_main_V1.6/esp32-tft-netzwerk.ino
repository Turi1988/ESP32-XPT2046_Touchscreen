// ============================================================================
//  NETZWERK-DIENSTE: OTA + SD-KARTEN-ZUGRIFF UEBER WLAN
//  Datei: esp32-tft-netzwerk.ino
//
//  Enthalten:
//  1) ArduinoOTA  -> Firmware-Update aus der Arduino-IDE (Netzwerk-Port)
//  2) Web-OTA     -> Firmware-Update per Browser (http://<ip>/update)
//  3) SD-Webserver -> Dateien der SD-Karte im Browser anzeigen / herunterladen
//                    (http://<ip>/sd)
//
//  Voraussetzung: WLAN ist bereits verbunden (wlan_und_zeit_einrichten()).
//  Wird aus setup() und loop() des Hauptdateis aufgerufen.
// ============================================================================

#include <ArduinoOTA.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>

// Webserver auf Port 80 (Standard-HTTP)
WebServer netz_server(80);

// Hostname im lokalen Netz (http://esp32-tft.local)
static const char* NETZ_HOSTNAME = "esp32-tft";

// OTA-Passwort (leer = kein Passwort, fuer den Anfang ok)
static const char* OTA_PASSWORT = "1234";

// --------------------------------------------------------------------------
//  HILFSFUNKTIONEN SD-BUS (gleiche Logik wie in esp32-tft-sd.ino)
// --------------------------------------------------------------------------
static void netz_sd_bus_sichern() {
  digitalWrite(TOUCH_CS_PIN, HIGH);
  digitalWrite(SD_CS_PIN, HIGH);
#ifdef TFT_CS
  digitalWrite(TFT_CS, HIGH);
#endif
}

// --------------------------------------------------------------------------
//  WEB: STARTSEITE
// --------------------------------------------------------------------------
static void netz_handle_root() {
  String html = F(
    "<!DOCTYPE html><html><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>ESP32-TFT</title>"
    "<style>"
    "body{font-family:system-ui,sans-serif;background:#0a1a33;color:#eee;margin:0;padding:16px;}"
    "h1{font-size:1.4rem;margin:0 0 12px;}"
    "a{color:#7ec8ff;text-decoration:none;}"
    ".card{background:#1a2a44;border-radius:8px;padding:14px;margin:10px 0;}"
    ".btn{display:inline-block;background:#2a6;color:#fff;padding:10px 16px;"
    "border-radius:6px;margin:6px 6px 0 0;}"
    ".btn2{background:#368;}"
    ".info{font-size:0.9rem;opacity:0.85;}"
    "</style></head><body>"
    "<h1>ESP32 TFT Steuerzentrale</h1>"
  );

  html += "<div class='card info'>";
  html += "IP: " + WiFi.localIP().toString() + "<br>";
  html += "SSID: " + WiFi.SSID() + "<br>";
  html += "Hostname: " + String(NETZ_HOSTNAME) + ".local<br>";
  html += "Free Heap: " + String(ESP.getFreeHeap()) + " Byte";
  html += "</div>";

  html += F(
    "<div class='card'>"
    "<a class='btn' href='/sd'>SD-Karte durchsuchen</a>"
    "<a class='btn btn2' href='/update'>Firmware OTA</a>"
    "</div>"
    "</body></html>"
  );

  netz_server.send(200, "text/html", html);
}

// --------------------------------------------------------------------------
//  WEB: SD-DATEILISTE (mit Ordner-Navigation via ?p=/pfad)
// --------------------------------------------------------------------------
static String netz_url_encode(const String& s) {
  String out;
  out.reserve(s.length() * 2);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '/') {
      out += c;
    } else if (c == ' ') {
      out += "%20";
    } else {
      char buf[5];
      snprintf(buf, sizeof(buf), "%%%02X", (unsigned char)c);
      out += buf;
    }
  }
  return out;
}

static bool netz_pfad_erlaubt(const String& p) {
  if (p.indexOf("..") >= 0) return false;
  if (p.length() == 0) return false;
  if (p[0] != '/') return false;
  return true;
}

// Normalisiert Pfad: immer mit / beginnen, kein trailing slash (ausser Root)
static String netz_pfad_normalisieren(String p) {
  if (p.length() == 0) p = "/";
  if (!p.startsWith("/")) p = "/" + p;
  while (p.length() > 1 && p.endsWith("/")) p.remove(p.length() - 1);
  // Doppelte Slashes entfernen
  while (p.indexOf("//") >= 0) p.replace("//", "/");
  return p;
}

static void netz_handle_sd() {
  if (!sd_stand.mount_ok) {
    netz_sd_bus_sichern();
    if (!SD.begin(SD_CS_PIN, tft.getSPIinstance(), 4000000)) {
      netz_server.send(500, "text/plain", "SD-Karte nicht gemountet");
      return;
    }
    sd_stand.mount_ok = true;
  }

  // Aktueller Ordner aus Query ?p=/ordner/unter
  String pfad = "/";
  if (netz_server.hasArg("p")) {
    pfad = netz_pfad_normalisieren(netz_server.arg("p"));
    if (!netz_pfad_erlaubt(pfad)) {
      netz_server.send(400, "text/plain", "Ungueltiger Pfad");
      return;
    }
  }

  netz_sd_bus_sichern();

  String html = F(
    "<!DOCTYPE html><html><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>SD-Karte</title>"
    "<style>"
    "body{font-family:system-ui,sans-serif;background:#0a1a33;color:#eee;margin:0;padding:16px;}"
    "h1{font-size:1.3rem;margin:8px 0;}"
    "a{color:#7ec8ff;text-decoration:none;}"
    "a:hover{text-decoration:underline;}"
    "table{width:100%;border-collapse:collapse;margin-top:12px;}"
    "th,td{text-align:left;padding:8px 6px;border-bottom:1px solid #334;}"
    "th{opacity:0.7;font-size:0.85rem;}"
    ".back{display:inline-block;margin-bottom:6px;margin-right:12px;}"
    ".dir a{color:#9fd;font-weight:600;}"
    ".crumb{font-size:0.9rem;opacity:0.85;margin:6px 0 4px;word-break:break-all;}"
    ".crumb a{color:#9cf;}"
    "</style></head><body>"
  );

  html += "<a class='back' href='/'>← Start</a>";

  // Parent-Ordner Link
  if (pfad != "/") {
    String parent = pfad;
    int slash = parent.lastIndexOf('/');
    if (slash <= 0) parent = "/";
    else parent = parent.substring(0, slash);
    if (parent.length() == 0) parent = "/";
    html += "<a class='back' href='/sd?p=" + netz_url_encode(parent) + "'>← Überordner</a>";
  }

  html += "<h1>SD-Karte</h1>";

  // Breadcrumb
  html += "<div class='crumb'><a href='/sd?p=/'>/</a>";
  if (pfad != "/") {
    String acc = "";
    int start = 1;
    while (start < (int)pfad.length()) {
      int slash = pfad.indexOf('/', start);
      String teil;
      if (slash < 0) {
        teil = pfad.substring(start);
        start = pfad.length();
      } else {
        teil = pfad.substring(start, slash);
        start = slash + 1;
      }
      if (teil.length() == 0) continue;
      acc += "/" + teil;
      html += " <a href='/sd?p=" + netz_url_encode(acc) + "'>" + teil + "</a> /";
    }
  }
  html += "</div>";

  html += "<table><tr><th>Name</th><th>Größe</th><th></th></tr>";

  File ordner = SD.open(pfad);
  if (!ordner || !ordner.isDirectory()) {
    if (ordner) ordner.close();
    html += "<tr><td colspan='3'>Ordner nicht lesbar: " + pfad + "</td></tr>";
  } else {
    File eintrag = ordner.openNextFile();
    while (eintrag) {
      const char* name = eintrag.name();
      if (name && name[0] != '.') {
        String n = String(name);
        // ESP32 SD liefert manchmal den vollen Pfad – nur den letzten Teil anzeigen
        int ls = n.lastIndexOf('/');
        if (ls >= 0) n = n.substring(ls + 1);

        String voll = (pfad == "/") ? ("/" + n) : (pfad + "/" + n);

        html += "<tr><td class='";
        html += eintrag.isDirectory() ? "dir" : "file";
        html += "'>";
        if (eintrag.isDirectory()) {
          html += "<a href='/sd?p=" + netz_url_encode(voll) + "'>📁 " + n + "/</a>";
        } else {
          html += "📄 " + n;
        }
        html += "</td><td>";
        if (eintrag.isDirectory()) {
          html += "-";
        } else {
          html += String(eintrag.size()) + " B";
        }
        html += "</td><td>";
        if (!eintrag.isDirectory()) {
          html += "<a href='/sd/download?f=" + netz_url_encode(voll) + "'>Download</a>";
        }
        html += "</td></tr>";
      }
      eintrag.close();
      eintrag = ordner.openNextFile();
    }
    ordner.close();
  }

  html += F("</table></body></html>");
  netz_server.send(200, "text/html", html);
}

// --------------------------------------------------------------------------
//  WEB: SD-DATEI HERUNTERLADEN (Pfade erlaubt, ".." verboten)
// --------------------------------------------------------------------------
static void netz_handle_sd_download() {
  if (!netz_server.hasArg("f")) {
    netz_server.send(400, "text/plain", "Parameter f fehlt");
    return;
  }

  String dateiname = netz_server.arg("f");
  // URL-Decode einfache %XX (WebServer gibt oft schon dekodiert)
  dateiname = netz_pfad_normalisieren(dateiname);
  if (!netz_pfad_erlaubt(dateiname)) {
    netz_server.send(400, "text/plain", "Ungueltiger Dateiname");
    return;
  }

  netz_sd_bus_sichern();

  String pfad = dateiname;
  File datei = SD.open(pfad, FILE_READ);
  if (!datei || datei.isDirectory()) {
    if (datei) datei.close();
    netz_server.send(404, "text/plain", "Datei nicht gefunden");
    return;
  }

  netz_server.streamFile(datei, "application/octet-stream");
  datei.close();
}

// --------------------------------------------------------------------------
//  WEB: OTA-UPDATE SEITE
// --------------------------------------------------------------------------
static void netz_handle_update() {
  String html = F(
    "<!DOCTYPE html><html><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>OTA Update</title>"
    "<style>"
    "body{font-family:system-ui,sans-serif;background:#0a1a33;color:#eee;margin:0;padding:16px;}"
    "h1{font-size:1.3rem;}"
    ".card{background:#1a2a44;border-radius:8px;padding:16px;margin:12px 0;}"
    "input[type=file]{margin:10px 0;}"
    "button{background:#2a6;color:#fff;border:0;padding:10px 18px;border-radius:6px;font-size:1rem;}"
    ".back{color:#7ec8ff;}"
    "</style></head><body>"
    "<a class='back' href='/'>← Zurück</a>"
    "<h1>Firmware OTA Update</h1>"
    "<div class='card'>"
    "<p>Wähle eine <b>.bin</b>-Datei (Sketch → Export compiled Binary)</p>"
    "<form method='POST' action='/update' enctype='multipart/form-data'>"
    "<input type='file' name='update' accept='.bin' required><br>"
    "<button type='submit'>Hochladen &amp; flashen</button>"
    "</form>"
    "</div>"
    "<p style='opacity:0.7;font-size:0.85rem'>Nach dem Update startet der ESP32 neu.</p>"
    "</body></html>"
  );
  netz_server.send(200, "text/html", html);
}

// --------------------------------------------------------------------------
//  WEB: OTA UPLOAD VERARBEITEN
// --------------------------------------------------------------------------
static void netz_handle_update_post() {
  HTTPUpload& upload = netz_server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    Serial.printf("OTA: Start %s\n", upload.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (Update.end(true)) {
      Serial.printf("OTA: Erfolg, %u Bytes\n", upload.totalSize);
    } else {
      Update.printError(Serial);
    }
  }
}

static void netz_handle_update_finish() {
  if (Update.hasError()) {
    netz_server.send(500, "text/plain", "Update fehlgeschlagen – siehe Serial");
  } else {
    netz_server.sendHeader("Connection", "close");
    netz_server.send(200, "text/plain", "Update OK – ESP32 startet neu ...");
    delay(500);
    ESP.restart();
  }
}

// --------------------------------------------------------------------------
//  OTA + WEBSERVER EINRICHTEN (einmalig nach WLAN-Verbindung)
// --------------------------------------------------------------------------
void netzwerk_dienste_einrichten() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Netzwerk-Dienste: kein WLAN, übersprungen.");
    return;
  }

  // ---- mDNS ----
  if (MDNS.begin(NETZ_HOSTNAME)) {
    Serial.print("mDNS: http://");
    Serial.print(NETZ_HOSTNAME);
    Serial.println(".local");
  }

  // ---- ArduinoOTA (IDE-Netzwerkport) ----
  ArduinoOTA.setHostname(NETZ_HOSTNAME);
  if (strlen(OTA_PASSWORT) > 0) {
    ArduinoOTA.setPassword(OTA_PASSWORT);
  }

  ArduinoOTA.onStart([]() {
    Serial.println("ArduinoOTA: Start");
    // Display kurz informieren
    tft.fillRect(0, 0, SCREEN_W, HEADER_HOEHE, tft.color565(120, 60, 20));
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(FARBE_TEXT, tft.color565(120, 60, 20));
    tft.drawString("OTA läuft ...", SCREEN_W / 2, HEADER_HOEHE / 2, 2);
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\nArduinoOTA: Ende");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("OTA Progress: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("ArduinoOTA Fehler[%u]\n", error);
  });
  ArduinoOTA.begin();
  Serial.println("ArduinoOTA bereit (IDE Netzwerk-Port).");

  // ---- Webserver Routen ----
  netz_server.on("/", HTTP_GET, netz_handle_root);
  netz_server.on("/sd", HTTP_GET, netz_handle_sd);
  netz_server.on("/sd/download", HTTP_GET, netz_handle_sd_download);
  netz_server.on("/update", HTTP_GET, netz_handle_update);
  netz_server.on("/update", HTTP_POST,
                 netz_handle_update_finish,
                 netz_handle_update_post);

  netz_server.onNotFound([]() {
    netz_server.send(404, "text/plain", "Nicht gefunden");
  });

  netz_server.begin();
  Serial.print("Webserver gestartet: http://");
  Serial.println(WiFi.localIP());
  Serial.println("  /          Status");
  Serial.println("  /sd        SD-Dateiliste");
  Serial.println("  /update    Web-OTA");
}

// --------------------------------------------------------------------------
//  IN LOOP() AUFRUFEN
// --------------------------------------------------------------------------
void netzwerk_dienste_tick() {
  if (WiFi.status() == WL_CONNECTED) {
    ArduinoOTA.handle();
    netz_server.handleClient();
  }
}
