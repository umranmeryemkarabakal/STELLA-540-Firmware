#include <Adafruit_NeoPixel.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- RGB LED AYARLARI ---
#define RGB_PIN       48 // ESP32-S3 WROOM için dahili LED pini
#define NUMPIXELS      1 
Adafruit_NeoPixel pixels(NUMPIXELS, RGB_PIN, NEO_GRB + NEO_KHZ800);

// --- OLED EKRAN AYARLARI ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define I2C_SDA        1 // Senin boşta olan pinlerin
#define I2C_SCL        2 

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
  Serial.begin(115200);

  // 1. RGB LED Başlatma
  pixels.begin();
  pixels.setBrightness(20); 

  // 2. I2C ve OLED Başlatma
  Wire.begin(I2C_SDA, I2C_SCL);
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED baslatilamadi"));
    for(;;);
  }

  // 3. Parlaklığı Düşür (0-255 arası, 1 çok kısıktır)
  parlaklikAyarla(1); 
  
  display.clearDisplay();
}

void loop() {
  // --- 1. KISIM: GÖZ KAPALI (3 Saniye) ---
  pixels.setPixelColor(0, pixels.Color(255, 0, 0)); // LED Kırmızı
  pixels.show();
  yuzCiz(true);  // Gözü kapat
  delay(3000);

  // --- 2. KISIM: GÖZ AÇIK (3 Saniye) ---
  pixels.setPixelColor(0, pixels.Color(0, 255, 0)); // LED Yeşil
  pixels.show();
  yuzCiz(false); // Gözü aç
  delay(3000);
}

// OLED Parlaklık Ayar Fonksiyonu
void parlaklikAyarla(uint8_t seviye) {
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(seviye); 
}

// Yüz Çizim Fonksiyonu
void yuzCiz(bool kirp) {
  display.clearDisplay(); 
  display.drawRoundRect(24, 7, 80, 50, 18, WHITE); // Kafa
  display.fillCircle(45, 25, 5, WHITE);           // Sol Göz
  
  if (kirp) {
    display.fillRect(78, 24, 10, 3, WHITE);       // Sağ Göz Kapalı
  } else {
    display.fillCircle(83, 25, 5, WHITE);         // Sağ Göz Açık
  }

  display.fillRect(59, 40, 10, 3, WHITE);         // Ağız
  display.display(); 
}