#include <SPI.h>
#include <Ethernet.h>

// Use a locally administered test MAC address.
byte mac[] = { 0x02, 0xAB, 0xCD, 0xEF, 0x12, 0x34 };

void printHardwareStatus() {
  EthernetHardwareStatus hs = Ethernet.hardwareStatus();
  Serial.print("HW: ");
  if (hs == EthernetNoHardware) {
    Serial.println("NO_HARDWARE");
  } else if (hs == EthernetW5100) {
    Serial.println("W5100");
  } else if (hs == EthernetW5200) {
    Serial.println("W5200");
  } else if (hs == EthernetW5500) {
    Serial.println("W5500");
  } else {
    Serial.println("UNKNOWN");
  }
}

void printLinkStatus() {
  EthernetLinkStatus ls = Ethernet.linkStatus();
  Serial.print("LINK: ");
  if (ls == Unknown) {
    Serial.println("UNKNOWN");
  } else if (ls == LinkON) {
    Serial.println("ON");
  } else if (ls == LinkOFF) {
    Serial.println("OFF");
  }
}

void printIP() {
  IPAddress ip = Ethernet.localIP();
  Serial.print("IP: ");
  Serial.println(ip);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("ETH_DIAG_START");

  // W5x00 Ethernet CS.
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);

  // Disable SD CS on many shields to avoid SPI bus conflict.
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);

  Ethernet.init(10);

  int dhcp = Ethernet.begin(mac, 8000, 2000);
  printHardwareStatus();
  printLinkStatus();

  if (dhcp == 0) {
    Serial.println("DHCP: FAIL, using static 192.168.1.177");
    IPAddress ip(192, 168, 1, 177);
    IPAddress dns(8, 8, 8, 8);
    IPAddress gw(192, 168, 1, 1);
    IPAddress sn(255, 255, 255, 0);
    Ethernet.begin(mac, ip, dns, gw, sn);
  } else {
    Serial.println("DHCP: OK");
  }

  printIP();
}

void loop() {
  static unsigned long last = 0;
  if (millis() - last > 2000) {
    last = millis();
    printHardwareStatus();
    printLinkStatus();
    printIP();
  }
}
