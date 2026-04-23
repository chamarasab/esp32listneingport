#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ESP32-C3 Super Mini + 16x2 I2C LCD listener.
// Receives POST /notify payloads and prints message on LCD + serial.

const char* WIFI_SSID = "Dialog";
const char* WIFI_PASS = "1B3BB4e1";

const uint16_t LISTEN_PORT = 8081;
const char* LISTEN_PATH = "/notify";

const char* SERVER_HOSTNAME = "MacBookAir.local";
const char* SERVER_FALLBACK_IP = "192.168.8.134";
const uint16_t SERVER_API_PORT = 5050;
const char* REGISTER_PATH = "/register_receiver";

// Most ESP32-C3 Super Mini boards expose I2C on these pins by default.
const uint8_t LCD_SDA_PIN = 8;
const uint8_t LCD_SCL_PIN = 9;

// Common 16x2 I2C addresses are 0x27 and 0x3F. Change if needed.
const uint8_t LCD_ADDR_CANDIDATES[] = {0x27, 0x3F};

WebServer server(LISTEN_PORT);
LiquidCrystal_I2C* lcd = nullptr;
bool lcdReady = false;

IPAddress serverIp;
bool hasServerIp = false;
unsigned long lastRegisterAttemptMs = 0;

String trimTo(const String& text, size_t maxChars) {
  if (text.length() <= maxChars) {
    return text;
  }
  if (maxChars <= 3) {
    return text.substring(0, maxChars);
  }
  return text.substring(0, maxChars - 3) + "...";
}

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

void showLcd(const String& line1, const String& line2) {
  if (!lcdReady || lcd == nullptr) {
    return;
  }
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print(trimTo(line1, 16));
  lcd->setCursor(0, 1);
  lcd->print(trimTo(line2, 16));
}

uint8_t findLcdAddress() {
  // Prefer the two common backpack addresses first.
  for (uint8_t i = 0; i < sizeof(LCD_ADDR_CANDIDATES); i++) {
    uint8_t addr = LCD_ADDR_CANDIDATES[i];
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      return addr;
    }
  }

  // Fallback scan in case the module uses a nonstandard address.
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      return addr;
    }
  }
  return 0;
}

void initLcd() {
  uint8_t detected = findLcdAddress();
  if (detected == 0) {
    Serial.println("LCD not found on I2C bus");
    lcdReady = false;
    return;
  }

  Serial.print("LCD I2C address: 0x");
  Serial.println(detected, HEX);

  lcd = new LiquidCrystal_I2C(detected, 16, 2);
  lcd->init();
  lcd->backlight();
  lcdReady = true;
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
  String payload = "{\"port\":" + String(LISTEN_PORT) + ",\"path\":\"" + String(LISTEN_PATH) + "\",\"name\":\"receiver_c3_lcd\"}";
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

  Serial.print("Connecting Wi-Fi");
  showLcd("Connecting WiFi", "Please wait...");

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

  String line1 = message;
  String line2 = "S:" + (status.length() ? status : "-");
  if (trcode.length() > 0) {
    line2 += " T:" + trcode;
  }
  showLcd(line1, line2);

  String response = "{\"status\":\"ok\",\"shown\":\"" + message + "\"}";
  server.send(200, "application/json", response);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  Wire.begin(LCD_SDA_PIN, LCD_SCL_PIN);
  initLcd();
  showLcd("ESP32-C3 LCD", "Booting...");

  connectWiFi();
  registerToMacServer();

  showLcd("Ready", WiFi.localIP().toString());
  delay(1500);
  showLcd("Waiting...", "POST /notify");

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
}