#include <Adafruit_NeoPixel.h>

// ESP32-S3-WROOM-1 DevKit'lerde RGB LED genelde 48. pindedir.
// Eğer çalışmazsa 38'i deneyin.
#define PIN        48 
#define NUMPIXELS  1 

Adafruit_NeoPixel pixels(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  pixels.begin(); // Kütüphaneyi başlat
  pixels.setBrightness(1); // Parlaklığı kıs (Çok parlak yanabilir)
}

void loop() {
  // --- KIRMIZI YAK ---
  pixels.setPixelColor(0, pixels.Color(255, 0, 0)); 
  pixels.show();
  delay(1000);

  // --- YEŞİL YAK ---
  pixels.setPixelColor(0, pixels.Color(0, 255, 0)); 
  pixels.show();
  delay(1000);

  // --- MAVİ YAK ---
  pixels.setPixelColor(0, pixels.Color(0, 0, 255)); 
  pixels.show();
  delay(1000);

  // --- SÖNDÜR (Siyah renk) ---
  pixels.setPixelColor(0, pixels.Color(0, 0, 0)); 
  pixels.show();
  delay(1000);
}