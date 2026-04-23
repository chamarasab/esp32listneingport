#include <WiFi.h>
#include <BluetoothSerial.h>

BluetoothSerial SerialBT;

void testWiFi() {
  Serial.println("[WiFi] Starting scan...");
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true, true);
  delay(250);

  int found = WiFi.scanNetworks(false, true);
  if (found < 0) {
    Serial.printf("[WiFi] Scan failed, code=%d\n", found);
    return;
  }

  Serial.printf("[WiFi] Scan complete. Networks found: %d\n", found);
  int limit = found < 5 ? found : 5;
  for (int i = 0; i < limit; i++) {
    String ssid = WiFi.SSID(i);
    int rssi = WiFi.RSSI(i);
    wifi_auth_mode_t enc = WiFi.encryptionType(i);
    Serial.printf("  #%d SSID='%s' RSSI=%d dBm ENC=%d\n", i + 1, ssid.c_str(), rssi, (int)enc);
  }

  WiFi.scanDelete();
}

void testBluetoothClassic() {
  Serial.println("[BT Classic] Initializing...");
  bool ok = SerialBT.begin("ESP32-DIAG");
  if (ok) {
    Serial.println("[BT Classic] OK: Device started as 'ESP32-DIAG'");
    SerialBT.end();
  } else {
    Serial.println("[BT Classic] FAILED: begin() returned false");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println();
  Serial.println("=== ESP32 Wi-Fi + Bluetooth Diagnostic ===");
  Serial.printf("[Chip] MAC: %s\n", WiFi.macAddress().c_str());

  testWiFi();
  testBluetoothClassic();

  Serial.println("=== Diagnostic complete ===");
}

void loop() {
  delay(10000);
}
