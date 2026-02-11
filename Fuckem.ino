// TRK — Captive Portal using LittleFS (XIAO ESP32-C6 / Arduino-ESP32 3.x)
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <LittleFS.h>

static const char* AP_SSID     = "TRUMP RAPED KIDS";  // change if you like
static const char* AP_PASSWORD = "";            // "" = open; set 8+ chars for WPA2

static const IPAddress AP_IP(10,0,0,1);
static const IPAddress AP_GW(10,0,0,1);
static const IPAddress AP_MASK(255,255,255,0);
static const byte DNS_PORT = 53;

WebServer web(80);
DNSServer dns;

// ---------- MIME & file streaming ----------
static String mimeFor(const String& p){
  String t=p; t.toLowerCase();
  if (t.endsWith(".html")||t.endsWith(".htm")||t=="/") return "text/html; charset=utf-8";
  if (t.endsWith(".css"))   return "text/css";
  if (t.endsWith(".js"))    return "application/javascript";
  if (t.endsWith(".png"))   return "image/png";
  if (t.endsWith(".jpg")||t.endsWith(".jpeg")) return "image/jpeg";
  if (t.endsWith(".gif"))   return "image/gif";
  if (t.endsWith(".svg"))   return "image/svg+xml";
  if (t.endsWith(".ico"))   return "image/x-icon";
  if (t.endsWith(".webp"))  return "image/webp";
  return "application/octet-stream";
}

// serve a path from LittleFS; "/" maps to "/index.html"
static bool streamFile(const String& pathIn){
  String path = pathIn;
  if (path == "/") path = "/index.html";     // root → your main page

  if (!LittleFS.exists(path)) return false;
  File f = LittleFS.open(path, "r");
  if (!f) return false;

  // Cache policy: no-cache for index, long cache for static assets
  const bool isIndex = (path == "/index.html");
  if (isIndex) web.sendHeader("Cache-Control","no-cache");
  else         web.sendHeader("Cache-Control","public, max-age=31536000, immutable");

  web.streamFile(f, mimeFor(path));
  f.close();
  return true;
}

// handle any request: serve exact path from FS or fall back to index.html
static void handleAny(){
  if (!streamFile(web.uri())) {
    // Captive feel: unknown paths still show your main page
    streamFile("/index.html");
  }
}

// ---------- Routes ----------
static void setupRoutes(){
  // Your page at "/" and "/index.html"
  web.on("/",           HTTP_GET, handleAny);
  web.on("/index.html", HTTP_GET, handleAny);

  // Your CSS at /index_html.css (as your HTML already references)
  web.on("/index_html.css", HTTP_GET, handleAny);

  // Images under /images/... — no explicit mapping needed;
  // web.onNotFound(handleAny) will serve them from LittleFS.

  // OS captive portal probes → index
  web.on("/generate_204",        HTTP_GET, [](){ streamFile("/index.html"); }); // Android
  web.on("/hotspot-detect.html", HTTP_GET, [](){ streamFile("/index.html"); }); // Apple
  web.on("/canonical.html",      HTTP_GET, [](){ streamFile("/index.html"); }); // Windows

  // Everything else: try FS, else fall back to index.html
  web.onNotFound(handleAny);
}

// ---------- AP & DNS ----------
static void startAP(){
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(AP_IP, AP_GW, AP_MASK);
  (AP_PASSWORD && AP_PASSWORD[0]) ? WiFi.softAP(AP_SSID, AP_PASSWORD)
                                  : WiFi.softAP(AP_SSID);
  dns.start(DNS_PORT, "*", AP_IP);  // wildcard DNS
  web.begin();
}

void setup(){
  Serial.begin(115200);
  delay(50);
  Serial.println("\n[TRK] Booting LittleFS captive portal…");

  if (!LittleFS.begin(true)){  // true: format if needed
    Serial.println("[ERR] LittleFS mount failed"); while(true) delay(1000);
  }

  startAP();
  setupRoutes();

  Serial.printf("[TRK] AP: %s  IP: %s\n", AP_SSID, AP_IP.toString().c_str());
  Serial.println("[TRK] Connect and open any http:// URL (or http://10.0.0.1)");
}

void loop(){
  dns.processNextRequest();
  web.handleClient();
}
