/* * DOSYA: arduino_face_controller.ino
 * GÖREV: Sadece OLED ekranı yönetir (Göz kırpma ve Konuşma Animasyonu)
 * KAYNAK: led_oled.ino dosyasından uyarlanmıştır.
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1 
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- Yüz İfadesi Değişkenleri ---
enum Agiz { KAPALI, YARI, ACIK };
unsigned long lastBlinkTime = 0;
int blinkInterval = 3000;
bool isTalking = false; // Konuşma modu aktif mi?

void setup() {
  Serial.begin(9600); // Python ile haberleşme hızı
  
  // OLED Başlat
  if(!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    // Adres 0x3C genelde standarttır, çalışmazsa 0x3D deneyin
    for(;;);
  }
  
  // Parlaklık ve temizlik
  oled.ssd1306_command(SSD1306_SETCONTRAST);
  oled.ssd1306_command(1); // Düşük kontrast (Göz almasın)
  oled.clearDisplay();
  
  // Başlangıç yüzü
  yuzCiz(false, KAPALI);
}

void loop() {
  // --- Python'dan Komut Dinleme ---
  if (Serial.available() > 0) {
    char komut = Serial.read();
    
    if (komut == 'K') {       // 'K'onuş
      isTalking = true;
    } else if (komut == 'S') { // 'S'us (Idle moda geç)
      isTalking = false;
      yuzCiz(false, KAPALI); // Hemen sus ve gülümse
    }
  }

  // --- Mod Yönetimi ---
  if (isTalking) {
    konusmaAnimasyonu();
  } else {
    beklemeModu();
  }
}

// --- FONKSİYONLAR (led_oled.ino dosyasından uyarlandı) ---

void yuzCiz(bool kirp, Agiz agiz) {
  oled.clearDisplay();

  // 1. KAFA: Yuvarlak köşeli kare (Çerçeve)
  oled.drawRoundRect(24, 7, 80, 50, 18, SSD1306_WHITE);

  // 2. GÖZLER
  // Sol Göz (Sabit)
  oled.fillCircle(45, 25, 5, SSD1306_WHITE);
  
  // Sağ Göz (Göz kırpma kontrolü)
  if (kirp) {
    // Göz kapalıyken düz bir çizgi
    oled.fillRect(78, 24, 10, 3, SSD1306_WHITE);
  } else {
    // Göz açıkken yuvarlak
    oled.fillCircle(83, 25, 5, SSD1306_WHITE);
  }

  // 3. AĞIZ - İSTEDİĞİN GÜLÜMSEME BURAYA GELİYOR
  switch (agiz) {
    case KAPALI:
      // Hafif kavisli sevimli bir gülümseme (V şeklinde basit çizim)
      // oled.drawArc her kütüphanede olmayabilir, o yüzden en güvenli yol budur:
      oled.drawLine(60, 40, 64, 43, SSD1306_WHITE); // Sol yanak - alt orta
      oled.drawLine(64, 43, 68, 40, SSD1306_WHITE); // Alt orta - sağ yanak
      break; 
      
    case YARI:
      // Konuşurken orta boy ağız
      oled.drawCircle(64, 42, 3, SSD1306_WHITE);
      break;
      
    case ACIK:
      // Konuşurken tam açık ağız
      oled.fillCircle(64, 43, 5, SSD1306_WHITE);
      oled.fillRect(58, 38, 12, 5, SSD1306_BLACK); // D şekli vermek için üstü siler
      break;
  }
  
  oled.display(); // Çizimleri ekrana yansıt
}

// Bekleme Modu: Göz kırparken gülümsemeye devam eder
void beklemeModu() {
  unsigned long currentMillis = millis();
  
  if (currentMillis - lastBlinkTime > blinkInterval) {
    // yuzCiz(gözKırpmaDurumu, ağızDurumu)
    // true: Gözü kapat (kırp), KAPALI: Gülümseme çizgisi çiz
    yuzCiz(true, KAPALI); 
    delay(150);           // Kırpma süresi
    
    // Gözü tekrar aç, gülümsemeye devam et
    yuzCiz(false, KAPALI); 
    
    lastBlinkTime = currentMillis;
    blinkInterval = random(2000, 6000); // Rastgele sürelerle göz kırp
  }
}

// Konuşma Modu: Ağzı sürekli açıp kapatır
void konusmaAnimasyonu() {
  yuzCiz(false, ACIK);
  delay(150); // Konuşma hızı
  
  // Serial tamponunu kontrol et ki konuşurken "Sus" komutu gelirse hemen dursun
  if(Serial.available()) return; 

  yuzCiz(false, YARI);
  delay(100);
}