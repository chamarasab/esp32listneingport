// ============================================================
// ESP32 Listener Module — Bluetooth Speaker (A2DP Chimes)
// Board  : ESP32 WROOM / WROVER  (D0WD-V3 confirmed)
// Role   : WiFi HTTP listener — on notification, plays local alert
//          chimes to the "Baseus AeQur VO20" BT speaker via A2DP.
// Library: ESP32-A2DP by Phil Schatzmann (sole dependency)
//          → git clone https://github.com/pschatzmann/ESP32-A2DP
//            into ~/Documents/Arduino/libraries/
// ============================================================

#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClient.h>
#include "BluetoothA2DPSource.h"

// ---------- Config ----------
const char*    WIFI_SSID        = "Dialog";
const char*    WIFI_PASS        = "1B3BB4e1";
const char*    BT_SPEAKER       = "Baseus AeQur VO20";

const int      SERVER_PORT      = 8081;
const char*    ENDPOINT         = "/notify";
const char*    SERVER_HOSTNAME  = "MacBookAir.local";
const char*    SERVER_FALLBACK_IP = "192.168.8.134";
const uint16_t SERVER_API_PORT  = 5050;
const char*    REGISTER_PATH    = "/register_receiver";

// A2DP output format: 44100 Hz, 2 ch, signed 16-bit.
// We generate a local 7350 Hz mono chime, duplicate to both channels, and
// repeat each sample six times to reach 44100 Hz.
const int SAMPLE_RATE  = 44100;
const int NUM_CHANNELS = 2;

// ---------- Audio state ----------
BluetoothA2DPSource a2dp;
const size_t PCM_BUFFER_BYTES = 8192;  // Small fixed buffer for local chimes (BT-safe)

// PCM buffer — filled once from Mac server as 7350 Hz mono int16 PCM,
// then expanded on the fly by the A2DP callback.
static int16_t   pcmBuffer[PCM_BUFFER_BYTES / sizeof(int16_t)];
static size_t    pcmSamples    = 0;   // total mono int16 samples in buffer
static volatile size_t pcmPos  = 0;   // read cursor (int16 index)
static volatile uint8_t upsamplePhase = 0;
static volatile bool   playing = false;

enum AlertType {
  ALERT_SUCCESS,
  ALERT_TRANSACTION_FAILED,
  ALERT_CONNECTION_FAILED,
  ALERT_WARNING
};

const unsigned long ALERT_DEDUP_MS = 1400UL;

void playNotifyChime() {
  const size_t maxSamples = PCM_BUFFER_BYTES / sizeof(int16_t);
  size_t toneSamples = ((size_t)7350 * 420) / 1000;  // ~420 ms total
  if (toneSamples > maxSamples) toneSamples = maxSamples;
  if (toneSamples < 32) toneSamples = 32;

  // Two-note chime with a short fade out to avoid clicks.
  for (size_t i = 0; i < toneSamples; i++) {
    float t = (float)i / 7350.0f;
    float hz = (i < (toneSamples / 2)) ? 880.0f : 1318.5f;
    float env = 1.0f;
    if (i > (toneSamples * 8) / 10) {
      size_t fadeLen = toneSamples - (toneSamples * 8) / 10;
      size_t fadePos = i - (toneSamples * 8) / 10;
      env = 1.0f - ((float)fadePos / (float)fadeLen);
    }
    float s = sinf(2.0f * PI * hz * t) * env;
    pcmBuffer[i] = (int16_t)(s * 13000.0f);
  }

  pcmSamples = toneSamples;
  pcmPos = 0;
  upsamplePhase = 0;
  playing = true;
  Serial.println("[BEEP] Notify chime started");
}

void playSuccessChime() {
  const size_t maxSamples = PCM_BUFFER_BYTES / sizeof(int16_t);
  size_t toneSamples = ((size_t)7350 * 480) / 1000;  // ~480 ms total
  if (toneSamples > maxSamples) toneSamples = maxSamples;
  if (toneSamples < 32) toneSamples = 32;

  for (size_t i = 0; i < toneSamples; i++) {
    float t = (float)i / 7350.0f;
    float hz;
    if (i < toneSamples / 3) {
      hz = 784.0f;
    } else if (i < (2 * toneSamples) / 3) {
      hz = 988.0f;
    } else {
      hz = 1318.5f;
    }
    float env = 1.0f;
    if (i > (toneSamples * 8) / 10) {
      size_t fadeLen = toneSamples - (toneSamples * 8) / 10;
      size_t fadePos = i - (toneSamples * 8) / 10;
      env = 1.0f - ((float)fadePos / (float)fadeLen);
    }
    float s = sinf(2.0f * PI * hz * t) * env;
    pcmBuffer[i] = (int16_t)(s * 13000.0f);
  }

  pcmSamples = toneSamples;
  pcmPos = 0;
  upsamplePhase = 0;
  playing = true;
  Serial.println("[BEEP] Success chime started");
}

void playTransactionFailedChime() {
  const size_t maxSamples = PCM_BUFFER_BYTES / sizeof(int16_t);
  size_t toneSamples = ((size_t)7350 * 420) / 1000;  // ~420 ms total
  if (toneSamples > maxSamples) toneSamples = maxSamples;
  if (toneSamples < 32) toneSamples = 32;

  for (size_t i = 0; i < toneSamples; i++) {
    float t = (float)i / 7350.0f;
    float hz = (i < (toneSamples / 2)) ? 1046.5f : 698.5f;  // descending cue
    float env = 1.0f;
    if (i > (toneSamples * 8) / 10) {
      size_t fadeLen = toneSamples - (toneSamples * 8) / 10;
      size_t fadePos = i - (toneSamples * 8) / 10;
      env = 1.0f - ((float)fadePos / (float)fadeLen);
    }
    float s = sinf(2.0f * PI * hz * t) * env;
    pcmBuffer[i] = (int16_t)(s * 13000.0f);
  }

  pcmSamples = toneSamples;
  pcmPos = 0;
  upsamplePhase = 0;
  playing = true;
  Serial.println("[BEEP] Transaction failed chime started");
}

void playConnectionFailedChime() {
  const size_t maxSamples = PCM_BUFFER_BYTES / sizeof(int16_t);
  size_t toneSamples = ((size_t)7350 * 520) / 1000;  // ~520 ms total
  if (toneSamples > maxSamples) toneSamples = maxSamples;
  if (toneSamples < 32) toneSamples = 32;

  const size_t pulseLen = toneSamples / 5;
  const size_t gapLen = toneSamples / 10;

  for (size_t i = 0; i < toneSamples; i++) {
    bool pulse1 = i < pulseLen;
    bool pulse2 = i >= (pulseLen + gapLen) && i < (2 * pulseLen + gapLen);
    bool pulse3 = i >= (2 * pulseLen + 2 * gapLen) && i < (3 * pulseLen + 2 * gapLen);
    float amp = (pulse1 || pulse2 || pulse3) ? 1.0f : 0.0f;
    float t = (float)i / 7350.0f;
    float s = sinf(2.0f * PI * 523.25f * t) * amp;  // lower warning tone
    pcmBuffer[i] = (int16_t)(s * 13500.0f);
  }

  pcmSamples = toneSamples;
  pcmPos = 0;
  upsamplePhase = 0;
  playing = true;
  Serial.println("[BEEP] Connection failed chime started");
}

void playWarningChime() {
  const size_t maxSamples = PCM_BUFFER_BYTES / sizeof(int16_t);
  size_t toneSamples = ((size_t)7350 * 460) / 1000;  // ~460 ms total
  if (toneSamples > maxSamples) toneSamples = maxSamples;
  if (toneSamples < 32) toneSamples = 32;

  for (size_t i = 0; i < toneSamples; i++) {
    float t = (float)i / 7350.0f;
    float hz = (i < (toneSamples * 3) / 5) ? 740.0f : 988.0f;
    float env = 1.0f;
    if (i > (toneSamples * 8) / 10) {
      size_t fadeLen = toneSamples - (toneSamples * 8) / 10;
      size_t fadePos = i - (toneSamples * 8) / 10;
      env = 1.0f - ((float)fadePos / (float)fadeLen);
    }
    float s = sinf(2.0f * PI * hz * t) * env;
    pcmBuffer[i] = (int16_t)(s * 12000.0f);
  }

  pcmSamples = toneSamples;
  pcmPos = 0;
  upsamplePhase = 0;
  playing = true;
  Serial.println("[BEEP] Warning chime started");
}

// ---------- HTTP server ----------
WebServer httpServer(SERVER_PORT);

// ---------- Network state ----------
IPAddress   serverIp;
bool        hasServerIp    = false;
unsigned long lastRegMs    = 0;
const unsigned long REG_INTERVAL = 30000UL;

// Pending notify job
String        pendingMessage;
String        pendingTrcode;
String        pendingStatus;
String        lastAlertKey;
unsigned long lastAlertMs = 0;
volatile bool notifyJobReady = false;

String lowerCopy(const String& text) {
  String t = text;
  t.toLowerCase();
  return t;
}

AlertType classifyAlert(const String& message, const String& status) {
  String m = lowerCopy(message);
  String s = lowerCopy(status);
  String all = m + " " + s;

  bool hasConnectionFail =
    ((all.indexOf("connection") >= 0) &&
     (all.indexOf("fail") >= 0 || all.indexOf("lost") >= 0 || all.indexOf("disconnect") >= 0));

  bool hasTransactionFail =
    ((all.indexOf("transaction") >= 0) &&
     (all.indexOf("fail") >= 0 || all.indexOf("declin") >= 0 || all.indexOf("reject") >= 0)) ||
    (all.indexOf("declin") >= 0) ||
    (s == "402") || (s == "500") || (s == "failed");

  bool hasWarning =
    (all.indexOf("timeout") >= 0) ||
    (all.indexOf("pending") >= 0) ||
    (all.indexOf("retry") >= 0) ||
    (s == "408") || (s == "429");

  bool hasSuccess =
    (all.indexOf("success") >= 0) ||
    (all.indexOf("approved") >= 0) ||
    (all.indexOf("complete") >= 0) ||
    (s == "200") || (s == "ok") || (s == "success");

  if (hasConnectionFail) return ALERT_CONNECTION_FAILED;
  if (hasTransactionFail) return ALERT_TRANSACTION_FAILED;
  if (hasWarning) return ALERT_WARNING;
  if (hasSuccess) return ALERT_SUCCESS;
  return ALERT_SUCCESS;
}

// ============================================================
// A2DP data callback — called by Bluetooth stack for each frame
// Returns number of int16 samples written into *data
// ============================================================
int32_t provideAudio(Frame* frames, int32_t frameCount) {
  if (!playing) {
    // Silence
    memset(frames, 0, frameCount * sizeof(Frame));
    return frameCount;
  }

  for (int32_t i = 0; i < frameCount; i++) {
    if (pcmPos < pcmSamples) {
      int16_t sample = pcmBuffer[pcmPos];
      frames[i].channel1 = sample;
      frames[i].channel2 = sample;
      upsamplePhase++;
      if (upsamplePhase >= 6) {
        upsamplePhase = 0;
        pcmPos++;
      }
    } else {
      // End of clip — pad with silence and stop
      frames[i].channel1 = 0;
      frames[i].channel2 = 0;
      if (i == 0) {
        playing = false;
        Serial.println("[A2DP] Playback complete");
      }
    }
  }
  return frameCount;
}

// ============================================================
// Helpers
// ============================================================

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

// ============================================================
// Network / registration
// ============================================================

bool resolveServerIp() {
  IPAddress ip;
  if (WiFi.hostByName(SERVER_HOSTNAME, ip)) {
    serverIp = ip; hasServerIp = true;
    Serial.print("[REG] Resolved: "); Serial.println(serverIp); return true;
  }
  if (WiFi.hostByName(SERVER_FALLBACK_IP, ip)) {
    serverIp = ip; hasServerIp = true;
    Serial.print("[REG] Fallback: "); Serial.println(serverIp); return true;
  }
  hasServerIp = false;
  Serial.println("[REG] Resolve failed"); return false;
}

void registerToMacServer() {
  lastRegMs = millis();
  if (!hasServerIp && !resolveServerIp()) return;

  WiFiClient wc; HTTPClient http;
  String url = "http://" + serverIp.toString() + ":" + String(SERVER_API_PORT) + REGISTER_PATH;
  if (!http.begin(wc, url)) { hasServerIp = false; return; }
  http.addHeader("Content-Type", "application/json");
  String body = "{\"port\":" + String(SERVER_PORT) +
                ",\"path\":\"" + String(ENDPOINT) +
                "\",\"name\":\"bt_speaker_listener\"}";
  int code = http.POST(body);
  Serial.print("[REG] Code: "); Serial.println(code);
  http.end();
  if (code < 200 || code >= 300) hasServerIp = false;
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("[WiFi] Connecting");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println();
  Serial.print("[WiFi] IP: "); Serial.println(WiFi.localIP());
}

// ============================================================
// HTTP handlers
// ============================================================

void handleNotify() {
  if (httpServer.method() != HTTP_POST) {
    httpServer.send(405, "application/json", "{\"error\":\"Use POST\"}"); return;
  }
  if (!httpServer.hasArg("plain")) {
    httpServer.send(400, "application/json", "{\"error\":\"Missing body\"}"); return;
  }

  String reqBody = httpServer.arg("plain");
  String message = extractJsonString(reqBody, "message");
  String trcode  = extractJsonString(reqBody, "trcode");
  String status  = extractJsonString(reqBody, "status");

  Serial.print("[NOTIFY] msg="); Serial.print(message);
  Serial.print(" tr=");          Serial.print(trcode);
  Serial.print(" st=");          Serial.println(status);

  httpServer.send(200, "application/json", "{\"ok\":true}");

  // Queue notify job — processed in loop() so HTTP response goes out first
  pendingMessage = message.length() > 0 ? message : status;
  pendingTrcode  = trcode;
  pendingStatus  = status;
  notifyJobReady = true;
}

void handleRoot() {
  httpServer.send(200, "text/plain", "BT Speaker Listener OK — port 8081");
}

// ============================================================
// setup / loop
// ============================================================

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("[BOOT] ESP32 BT Speaker Listener (D0WD-V3)");

  // 1. WiFi
  connectWiFi();

  // 2. A2DP — source mode, connect to speaker
  Serial.print("[BT] Connecting to: "); Serial.println(BT_SPEAKER);
  // Avoid a known reconnect-related crash path seen on some ESP32 + core builds.
  a2dp.set_auto_reconnect(false);
  a2dp.start(BT_SPEAKER, provideAudio);
  Serial.println("[BT] A2DP started");

  // 3. HTTP listener
  httpServer.on("/",      HTTP_GET,  handleRoot);
  httpServer.on(ENDPOINT, HTTP_POST, handleNotify);
  httpServer.begin();
  Serial.print("[HTTP] Listening on port "); Serial.println(SERVER_PORT);

  // 4. Register with Mac server
  registerToMacServer();

  Serial.println("[BOOT] Ready");
}

void loop() {
  httpServer.handleClient();

  // Re-register periodically
  if (millis() - lastRegMs > REG_INTERVAL) registerToMacServer();

  // Process queued notification (after HTTP response was sent)
  if (notifyJobReady && !playing) {
    notifyJobReady = false;

    String eventKey = pendingMessage + "|" + pendingStatus + "|" + pendingTrcode;
    if (eventKey == lastAlertKey && (millis() - lastAlertMs) < ALERT_DEDUP_MS) {
      Serial.println("[BEEP] Duplicate event suppressed");
      return;
    }
    lastAlertKey = eventKey;
    lastAlertMs = millis();

    AlertType alert = classifyAlert(pendingMessage, pendingStatus);
    if (alert == ALERT_CONNECTION_FAILED) {
      playConnectionFailedChime();
    } else if (alert == ALERT_TRANSACTION_FAILED) {
      playTransactionFailedChime();
    } else if (alert == ALERT_WARNING) {
      playWarningChime();
    } else if (alert == ALERT_SUCCESS) {
      playSuccessChime();
    } else {
      playNotifyChime();
    }
  }
}
