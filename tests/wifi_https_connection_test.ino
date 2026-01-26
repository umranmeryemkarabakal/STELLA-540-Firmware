#include <WiFi.h>

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("WiFi test basliyor...");

  WiFi.mode(WIFI_STA);
  WiFi.begin("YANLIS_SSID", "YANLIS_SIFRE"); // özellikle yanlış

  unsigned long t0 = millis();
  while (millis() - t0 < 15000) {
    Serial.print(".");
    delay(500);
  }

  Serial.println("\nTest bitti.");
}

void loop() {}
