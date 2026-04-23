#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>

// ESP32-C3 Super Mini listener (no display): receives POST /notify and prints to serial.
const char* WIFI_SSID = "Dialog";
const char* WIFI_PASS = "1B3BB4e1";

const uint16_t LISTEN_PORT = 8081;
const char* LISTEN_PATH = "/notify";

const char* SERVER_HOSTNAME = "MacBookAir.local";
const char* SERVER_FALLBACK_IP = "192.168.8.134";
const uint16_t SERVER_API_PORT = 5050;
const char* REGISTER_PATH = "/register_receiver";

WebServer server(LISTEN_PORT);
IPAddress serverIp;
bool hasServerIp = false;
unsigned long lastRegisterAttemptMs = 0;
unsigned long lastHeartbeatMs = 0;

String extractJsonString(const String& body, const String& key) {
  String token = "\"" + key + "\"";
  int keyPos = body.indexOf(token);
  if (keyPos < 0) return "";

  int colonPos = body.indexOf(':', keyPos);
  if (colonPos < 0) return "";

  int firstQuote = body.indexOf('"', colonPos + 1);
  if (firstQuote < 0) return "";

  int secondQuote = body.indexOf('"', firstQuote + 1);
  if (secondQuote < 0) return "";

  return body.substring(firstQuote + 1, secondQuote);
}

bool resolveServerIp() {
  IPAddress ip;

  if (WiFi.hostByName(SERVER_HOSTNAME, ip)) {
    serverIp = ip;
    hasServerIp = true;
    Serial.print("Mac server via hostname: ");
    Serial.println(serverIp);
    return true;
  }

  if (WiFi.hostByName(SERVER_FALLBACK_IP, ip)) {
    serverIp = ip;
    hasServerIp = true;
    Serial.print("Mac server via fallback: ");
    Serial.println(serverIp);
    return true;
  }

  hasServerIp = false;
  Serial.println("Mac server resolve failed");
  return false;
}

void registerToMacServer() {
  lastRegisterAttemptMs = millis();

  if (!hasServerIp && !resolveServerIp()) {
    return;
  }

  WiFiClient client;
  HTTPClient http;
  String url = "http://" + serverIp.toString() + ":" + String(SERVER_API_PORT) + REGISTER_PATH;
  if (!http.begin(client, url)) {
    Serial.println("Register begin failed");
    hasServerIp = false;
    return;
  }

  http.addHeader("Content-Type", "application/json");
  String payload = "{\"port\":" + String(LISTEN_PORT) + ",\"path\":\"" + String(LISTEN_PATH) + "\",\"name\":\"receiver_c3_console\"}";
  int code = http.POST(payload);
  Serial.print("Register HTTP code: ");
  Serial.println(code);
  http.end();

  if (code < 200 || code >= 300) {
    hasServerIp = false;
  }
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("ESP32-C3 IP: ");
  Serial.println(WiFi.localIP());
}

void handleNotify() {
  if (server.method() != HTTP_POST) {
    server.send(405, "application/json", "{\"error\":\"Use POST\"}");
    return;
  }

  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Missing JSON body\"}");
    return;
  }

  String body = server.arg("plain");
  String message = extractJsonString(body, "message");
  String status = extractJsonString(body, "status");
  String trcode = extractJsonString(body, "trcode");
  if (message.length() == 0) {
    server.send(400, "application/json", "{\"error\":\"Expected JSON key: message\"}");
    return;
  }

  Serial.println("--- notify ---");
  Serial.print("message: ");
  Serial.println(message);
  Serial.print("status : ");
  Serial.println(status.length() ? status : "-");
  Serial.print("trcode : ");
  Serial.println(trcode.length() ? trcode : "-");

  String response = "{\"status\":\"ok\",\"shown\":\"" + message + "\"}";
  server.send(200, "application/json", response);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  Serial.println();
  Serial.println("ESP32-C3 listener booting...");
  connectWiFi();

  registerToMacServer();

  server.on(LISTEN_PATH, HTTP_POST, handleNotify);
  server.begin();

  Serial.print("Listening on http://");
  Serial.print(WiFi.localIP());
  Serial.print(":");
  Serial.print(LISTEN_PORT);
  Serial.println(LISTEN_PATH);
}

void loop() {
  server.handleClient();

  if (WiFi.status() == WL_CONNECTED && millis() - lastRegisterAttemptMs > 60000UL) {
    registerToMacServer();
  }

  if (millis() - lastHeartbeatMs > 10000UL) {
    lastHeartbeatMs = millis();
    Serial.print("heartbeat ip=");
    Serial.println(WiFi.localIP());
  }
}