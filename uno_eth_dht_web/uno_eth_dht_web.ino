#include <SPI.h>
#include <Ethernet.h>
#include <DHT.h>

#define DHTPIN 2
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);
EthernetServer server(80);

byte mac[] = {0x02, 0xAB, 0xCD, 0xEF, 0x12, 0x34};
IPAddress macServerIp(192, 168, 8, 134);
const uint16_t macServerPort = 8090;
const char pushKey[] = "uno_dht_push_v1";
const unsigned long pushIntervalMs = 3000;

float lastTempC = NAN;
float lastHumidity = NAN;
unsigned long lastReadMs = 0;
unsigned long lastEthCheckMs = 0;
unsigned long lastPushMs = 0;

void readSensor() {
  if (millis() - lastReadMs < 1000 && !isnan(lastTempC) && !isnan(lastHumidity)) {
    return;
  }

  lastReadMs = millis();
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (!isnan(h) && !isnan(t)) {
    lastHumidity = h;
    lastTempC = t;
  }
}

void printNetStatus() {
  Serial.print(F("HW: "));
  EthernetHardwareStatus hs = Ethernet.hardwareStatus();
  if (hs == EthernetNoHardware) Serial.println(F("NO_HARDWARE"));
  else if (hs == EthernetW5100) Serial.println(F("W5100"));
  else if (hs == EthernetW5200) Serial.println(F("W5200"));
  else if (hs == EthernetW5500) Serial.println(F("W5500"));
  else Serial.println(F("UNKNOWN"));

  Serial.print(F("LINK: "));
  EthernetLinkStatus ls = Ethernet.linkStatus();
  if (ls == LinkON) Serial.println(F("ON"));
  else if (ls == LinkOFF) Serial.println(F("OFF"));
  else Serial.println(F("UNKNOWN"));

  Serial.print(F("IP: "));
  Serial.println(Ethernet.localIP());
}

void beginEthernet() {
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);

  Ethernet.init(10);
  int dhcp = Ethernet.begin(mac, 8000, 2000);
  if (dhcp == 0) {
    Serial.println(F("DHCP failed, fallback 192.168.8.177"));
    IPAddress ip(192, 168, 8, 177);
    IPAddress dns(8, 8, 8, 8);
    IPAddress gw(192, 168, 8, 1);
    IPAddress sn(255, 255, 255, 0);
    Ethernet.begin(mac, ip, dns, gw, sn);
  }
}

void sendNotFound(EthernetClient &client) {
  const char msg[] = "Use /data for JSON\n";
  client.println(F("HTTP/1.1 404 Not Found"));
  client.println(F("Content-Type: text/plain"));
  client.println(F("Cache-Control: no-store"));
  client.print(F("Content-Length: "));
  client.println(strlen(msg));
  client.println(F("Connection: close"));
  client.println();
  client.print(msg);
}

void sendData(EthernetClient &client) {
  readSensor();

  char payload[96];
  char tempBuf[12];
  char humBuf[12];
  if (isnan(lastTempC)) strcpy(tempBuf, "null");
  else dtostrf(lastTempC, 0, 1, tempBuf);
  if (isnan(lastHumidity)) strcpy(humBuf, "null");
  else dtostrf(lastHumidity, 0, 1, humBuf);

  const char* link = "UNKNOWN";
  EthernetLinkStatus ls = Ethernet.linkStatus();
  if (ls == LinkON) link = "ON";
  else if (ls == LinkOFF) link = "OFF";

  int n = snprintf(payload, sizeof(payload),
                   "{\"temperature_c\":%s,\"humidity\":%s,\"link\":\"%s\"}",
                   tempBuf, humBuf, link);
  if (n < 0) return;
  if (n >= (int)sizeof(payload)) n = sizeof(payload) - 1;

  client.println(F("HTTP/1.1 200 OK"));
  client.println(F("Content-Type: application/json"));
  client.println(F("Cache-Control: no-store"));
  client.print(F("Content-Length: "));
  client.println(n);
  client.println(F("Connection: close"));
  client.println();
  client.print(payload);
}

void pushDataToMac() {
  readSensor();
  if (isnan(lastTempC) || isnan(lastHumidity)) return;

  char tempBuf[12];
  char humBuf[12];
  dtostrf(lastTempC, 0, 1, tempBuf);
  dtostrf(lastHumidity, 0, 1, humBuf);

  const char* link = "UNKNOWN";
  EthernetLinkStatus ls = Ethernet.linkStatus();
  if (ls == LinkON) link = "ON";
  else if (ls == LinkOFF) link = "OFF";

  EthernetClient out;
  if (!out.connect(macServerIp, macServerPort)) {
    Serial.println(F("Push FAIL: connect"));
    out.stop();
    return;
  }

  char request[220];
  int n = snprintf(request, sizeof(request),
                   "GET /push_data.php?key=%s&temperature_c=%s&humidity=%s&link=%s HTTP/1.1\r\n"
                   "Host: 192.168.8.134:8090\r\n"
                   "Connection: close\r\n"
                   "User-Agent: UNO-W5500\r\n\r\n",
                   pushKey, tempBuf, humBuf, link);
  if (n <= 0 || n >= (int)sizeof(request)) {
    Serial.println(F("Push FAIL: build"));
    out.stop();
    return;
  }

  out.write((const uint8_t*)request, n);

  char statusLine[32];
  uint8_t idx = 0;
  bool firstLineDone = false;
  bool ok = false;
  unsigned long start = millis();

  while (millis() - start < 1500) {
    while (out.available()) {
      char c = out.read();
      if (!firstLineDone) {
        if (c == '\n') {
          statusLine[idx] = '\0';
          firstLineDone = true;
          if (strstr(statusLine, "200") != NULL) ok = true;
        } else if (c != '\r' && idx < sizeof(statusLine) - 1) {
          statusLine[idx++] = c;
        }
      }
      start = millis();
    }

    if (!out.connected() && !out.available()) break;
  }

  out.stop();
  if (ok) Serial.println(F("Push OK"));
  else Serial.println(F("Push FAIL: response"));
}

void handleClient() {
  EthernetClient client = server.available();
  if (!client) return;

  char line[64];
  uint8_t idx = 0;
  bool gotFirstLine = false;
  unsigned long start = millis();

  while (client.connected() && millis() - start < 1000) {
    if (!client.available()) continue;
    char c = client.read();

    if (!gotFirstLine) {
      if (c == '\n') {
        line[idx] = '\0';
        gotFirstLine = true;
      } else if (c != '\r' && idx < sizeof(line) - 1) {
        line[idx++] = c;
      }
    }

    if (gotFirstLine) {
      if (strstr(line, "GET /data") == line) {
        sendData(client);
      } else {
        sendNotFound(client);
      }
      break;
    }
  }

  delay(1);
  client.stop();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println(F("UNO_ETH_DHT_WEB_START"));

  dht.begin();
  beginEthernet();
  server.begin();
  printNetStatus();
}

void loop() {
  static unsigned long lastLog = 0;
  readSensor();

  // Recover Ethernet if link/IP is lost after boot.
  if (millis() - lastEthCheckMs > 15000) {
    lastEthCheckMs = millis();
    bool needRecover = false;
    if (Ethernet.linkStatus() == LinkOFF) needRecover = true;
    if (Ethernet.localIP()[0] == 0) needRecover = true;

    if (needRecover) {
      Serial.println(F("ETH recover..."));
      beginEthernet();
      server.begin();
      printNetStatus();
    }
  }

  if (millis() - lastPushMs >= pushIntervalMs) {
    lastPushMs = millis();
    pushDataToMac();
  }

  handleClient();

  if (millis() - lastLog > 5000) {
    lastLog = millis();
    Serial.print(F("Temp C: "));
    if (isnan(lastTempC)) Serial.print(F("nan"));
    else Serial.print(lastTempC, 1);

    Serial.print(F(" Humidity: "));
    if (isnan(lastHumidity)) Serial.println(F("nan"));
    else Serial.println(lastHumidity, 1);
  }
}
