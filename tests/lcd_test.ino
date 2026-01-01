#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define SDA_PIN 8
#define SCL_PIN 9

LiquidCrystal_I2C lcd(0x27, 16, 2);
String line;

void showText(String s) {
  if (s.length() > 32) s = s.substring(0, 32);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(s.substring(0, min(16, (int)s.length())));

  if (s.length() > 16) {
    lcd.setCursor(0, 1);
    lcd.print(s.substring(16, min(32, (int)s.length())));
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  lcd.init();
  lcd.backlight();
  lcd.print("Metin bekliyor");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      showText(line);
      line = "";
    } else if (c != '\r') {
      line += c;
    }
  }
}
