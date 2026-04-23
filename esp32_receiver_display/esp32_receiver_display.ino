#if defined(ESP32)
#include <WiFi.h>
#include <WebServer.h>
using HttpServer = WebServer;
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
using HttpServer = ESP8266WebServer;
#else
#error "This sketch supports only ESP32 or ESP8266 boards."
#endif

// Optional OLED support (SSD1306 128x64 over I2C)
#define USE_OLED 1

#if USE_OLED
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

const uint8_t OLED_ADDR_PRIMARY = 0x3C;
const uint8_t OLED_ADDR_SECONDARY = 0x3D;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
#define OLED_TEXT_COLOR SSD1306_WHITE
#endif

// Wi-Fi credentials
const char *WIFI_SSID = "iPhone";
const char *WIFI_PASS = "CWjxuoc@6526560";

// HTTP server settings
const int SERVER_PORT = 8080;
const char *ENDPOINT = "/notify";

HttpServer server(SERVER_PORT);

String lastReceivedMessage = "--";
String messageHistory[3] = {"--", "--", "--"};
unsigned long lastScreenUpdate = 0;
const unsigned long screenUpdateIntervalMs = 320;
const size_t latestVisibleChars = 20;
size_t latestScrollOffset = 0;

String extractMessageFromJson(const String &body) {
  // Minimal parser for expected payload: {"message":"..."}
  int keyPos = body.indexOf("\"message\"");
  if (keyPos < 0) {
    return "";
  }

  int colonPos = body.indexOf(':', keyPos);
  if (colonPos < 0) {
    return "";
  }

  int firstQuote = body.indexOf('"', colonPos + 1);
  if (firstQuote < 0) {
    return "";
  }

  int secondQuote = body.indexOf('"', firstQuote + 1);
  if (secondQuote < 0) {
    return "";
  }

  return body.substring(firstQuote + 1, secondQuote);
}

String escapeJson(const String &input) {
  String out = "";
  for (size_t i = 0; i < input.length(); i++) {
    char c = input[i];
    if (c == '"' || c == '\\') {
      out += '\\';
    }
    out += c;
  }
  return out;
}

String fitLine(const String &text, size_t maxChars = 20) {
  String clean = text;
  clean.replace("\n", " ");
  clean.replace("\r", " ");

  if (clean.length() <= maxChars) {
    return clean;
  }
  if (maxChars <= 3) {
    return clean.substring(0, maxChars);
  }
  return clean.substring(0, maxChars - 3) + "...";
}

String latestMarqueeWindow() {
  String msg = messageHistory[0];
  msg.replace("\n", " ");
  msg.replace("\r", " ");

  if (msg.length() <= latestVisibleChars) {
    return msg;
  }

  String padded = msg + "   ";
  String out = "";
  for (size_t i = 0; i < latestVisibleChars; i++) {
    out += padded[(latestScrollOffset + i) % padded.length()];
  }
  return out;
}

void showOnDisplay(const String &message) {
  Serial.println("Received message: " + message);
  lastReceivedMessage = message;
  messageHistory[2] = messageHistory[1];
  messageHistory[1] = messageHistory[0];
  messageHistory[0] = message;
  latestScrollOffset = 0;

#if USE_OLED
  drawWaitingScreen();
#endif
}

#if USE_OLED
void drawWaitingScreen() {
  display.clearDisplay();
  display.setTextWrap(false);
  display.setTextSize(1);
  display.setTextColor(OLED_TEXT_COLOR);
  display.setCursor(0, 0);
  display.println("Now:");
  // Keep latest line fully inside the yellow top band for sharper readability.
  display.setCursor(0, 8);
  display.println(latestMarqueeWindow());

  display.drawLine(0, 18, 127, 18, OLED_TEXT_COLOR);
  display.setCursor(0, 22);
  display.println("Prev:");
  display.setCursor(0, 32);
  display.println("1 " + fitLine(messageHistory[1], 20));
  display.setCursor(0, 42);
  display.println("2 " + fitLine(messageHistory[2], 20));
  display.display();

  if (messageHistory[0].length() > latestVisibleChars) {
    latestScrollOffset++;
    String padded = messageHistory[0] + "   ";
    if (latestScrollOffset >= padded.length()) {
      latestScrollOffset = 0;
    }
  }
}
#endif

#if USE_OLED
bool initOled() {
  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR_PRIMARY)) {
    Serial.print("OLED found at 0x");
    Serial.println(OLED_ADDR_PRIMARY, HEX);
    return true;
  }

  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR_SECONDARY)) {
    Serial.print("OLED found at 0x");
    Serial.println(OLED_ADDR_SECONDARY, HEX);
    return true;
  }

  return false;
}
#endif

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
  String message = extractMessageFromJson(body);

  if (message.length() == 0) {
    server.send(400, "application/json", "{\"error\":\"Expected JSON key: message\"}");
    return;
  }

  showOnDisplay(message);

  String response = "{\"status\":\"ok\",\"displayed\":\"" + escapeJson(message) + "\"}";
  server.send(200, "application/json", response);
}

void handleNotFound() {
  server.send(404, "application/json", "{\"error\":\"Not found\"}");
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
  Serial.println("Wi-Fi connected");
  Serial.print("Device IP address: ");
  Serial.println(WiFi.localIP());
}

#if USE_OLED
void showIpOnDisplayOnce() {
  display.clearDisplay();
  display.setTextWrap(false);
  display.setTextSize(1);
  display.setTextColor(OLED_TEXT_COLOR);
  display.setCursor(0, 0);
  display.println("Wi-Fi connected");
  display.setCursor(0, 12);
  display.println("IP:");
  display.setCursor(0, 24);
  display.println(WiFi.localIP().toString());
  display.display();
  delay(2000);
}
#endif

void setup() {
  Serial.begin(9600);
  delay(500);

#if USE_OLED
  // Match your old working behavior on ESP8266: default I2C pins (D2 SDA, D1 SCL)
  Wire.begin();

  if (!initOled()) {
    Serial.println("OLED init failed");
  } else {
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(OLED_TEXT_COLOR);
    display.setCursor(0, 0);
    display.println("Booting...");
    display.display();
    delay(1200);
    drawWaitingScreen();
  }
#endif

  connectWiFi();

#if USE_OLED
  showIpOnDisplayOnce();
  drawWaitingScreen();
#endif

  server.on(ENDPOINT, HTTP_POST, handleNotify);
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.print("Listening on http://");
  Serial.print(WiFi.localIP());
  Serial.print(":");
  Serial.print(SERVER_PORT);
  Serial.println(ENDPOINT);
}

void loop() {
  server.handleClient();

#if USE_OLED
  unsigned long now = millis();
  if (now - lastScreenUpdate >= screenUpdateIntervalMs) {
    lastScreenUpdate = now;
    drawWaitingScreen();
  }
#endif
}
