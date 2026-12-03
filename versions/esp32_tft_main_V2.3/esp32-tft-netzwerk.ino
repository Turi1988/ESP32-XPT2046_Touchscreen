// ============================================================================
//  NETZWERK-DIENSTE: Web-OTA (kompakt fuer Flash)
//  USE_ARDUINO_OTA 1 = zusaetzlich IDE-Netzwerk-Port
// ============================================================================

// ArduinoOTA kostet Flash – Web-OTA (/update) bleibt. Bei Bedarf USE_ARDUINO_OTA 1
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

static void netz_handle_root() {
  String s = F("<html><body style='background:#0a1a33;color:#eee;font-family:sans-serif;padding:12px'>");
  s += F("<h2>ESP32 TFT</h2>IP: ");
  s += WiFi.localIP().toString();
  s += F("<br><a href='/update' style='color:#7ec8ff'>OTA Update</a></body></html>");
  netz_server.send(200, "text/html", s);
}

static void netz_handle_update() {
  netz_server.send(200, "text/html", F(
    "<html><body style='background:#0a1a33;color:#eee;padding:12px'>"
    "<a href='/' style='color:#7ec8ff'>Zurueck</a><h2>OTA</h2>"
    "<form method='POST' action='/update' enctype='multipart/form-data'>"
    "<input type='file' name='update' accept='.bin' required>"
    "<button type='submit'>Flashen</button></form></body></html>"
  ));
}

static void netz_handle_update_post() {
  HTTPUpload& u = netz_server.upload();
  if (u.status == UPLOAD_FILE_START) Update.begin(UPDATE_SIZE_UNKNOWN);
  else if (u.status == UPLOAD_FILE_WRITE) Update.write(u.buf, u.currentSize);
  else if (u.status == UPLOAD_FILE_END) Update.end(true);
}

static void netz_handle_update_finish() {
  if (Update.hasError()) {
    netz_server.send(500, "text/plain", "Fehler");
  } else {
    netz_server.send(200, "text/plain", "OK - Neustart");
    delay(400);
    ESP.restart();
  }
}

void netzwerk_dienste_einrichten() {
  if (WiFi.status() != WL_CONNECTED) return;

  // mDNS: esp32-tft.local erreichbar machen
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
  netz_server.on("/update", HTTP_GET, netz_handle_update);
  netz_server.on("/update", HTTP_POST, netz_handle_update_finish, netz_handle_update_post);
  netz_server.onNotFound([]() { netz_server.send(404, "text/plain", "404"); });
  netz_server.begin();
}

void netzwerk_dienste_tick() {
  if (WiFi.status() != WL_CONNECTED) return;
#if USE_ARDUINO_OTA
  ArduinoOTA.handle();
#endif
  netz_server.handleClient();
}
