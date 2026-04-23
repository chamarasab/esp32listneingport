#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// WiFi settings
const char* ssid = "Dialog 4G RnD";//"iPhone";
const char* password = "Digirnd@3757";//"CWjxuoc@6526560";

// OLED settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Web server on port 80
ESP8266WebServer server(80);

// Store received temperature and humidity
String receivedTemp = "--";
String receivedHum = "--";

// Variables for timing
unsigned long lastUpdate = 0;
const unsigned long updateInterval = 1000; // 1 second

void handleTemp() {
  if (server.hasArg("temp")) {
    receivedTemp = server.arg("temp");
  }
  if (server.hasArg("hum")) {
    receivedHum = server.arg("hum");
  }
  
  Serial.print("Received Temp: ");
  Serial.print(receivedTemp);
  Serial.print(" °C, Humidity: ");
  Serial.print(receivedHum);
  Serial.println(" %");

  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(9600);

  // Initialize OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 allocation failed");
    while (1);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  display.setCursor(0, 0);
  display.println("Connecting...");
  display.display();

  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");

  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);

  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.println("IP Address:");
  display.setTextSize(2);
  display.setCursor(0, 20);
  display.println(ip);
  display.display();

  delay(2000); // Show IP for 2 seconds

  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.println("Waiting...");
  display.display();

  // Setup server route
  server.on("/temp", handleTemp);
  server.begin();
  Serial.println("Server started");
}

void loop() {
  server.handleClient();

  unsigned long now = millis();
  if (now - lastUpdate >= updateInterval) {
    lastUpdate = now;

    // Update display every second
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(0, 0);
    display.print("T:");
    display.print(receivedTemp);
    display.println("C");

    display.setCursor(0, 30);
    display.print("H:");
    display.print(receivedHum);
    display.println("%");

    display.display();
  }
}

