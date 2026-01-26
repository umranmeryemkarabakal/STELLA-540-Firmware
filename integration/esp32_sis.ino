/* * DOSYA: esp32_audio_main.ino
 * GÖREV: Mikrofon, Hoparlör, LCD ve RGB yönetimi. OLED YOK.
 */
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_NeoPixel.h>
#include <driver/i2s.h>

// --- PIN TANIMLARI ---
#define LCD_SDA 8
#define LCD_SCL 9
#define RGB_PIN 48
#define MIC_WS   15
#define MIC_SCK  14
#define MIC_SD   13
#define SPK_DIN  16
#define SPK_BCLK 17
#define SPK_LRC  18

// --- AYARLAR ---
#define SAMPLE_RATE 16000
#define RECORD_SECONDS 6
#define RECORD_BYTES (SAMPLE_RATE * RECORD_SECONDS * 2)
#define CHUNK_BYTES 1024

LiquidCrystal_I2C lcd(0x27, 16, 2);
Adafruit_NeoPixel rgb(1, RGB_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(921600); // Yüksek hız (Ses aktarımı için)
  Serial.setTimeout(15000);

  // LCD Başlat
  Wire.begin(LCD_SDA, LCD_SCL);
  lcd.init();
  lcd.backlight();
  
  // RGB Başlat
  rgb.begin();
  rgb.setBrightness(30);
  rgb.setPixelColor(0, rgb.Color(0, 0, 255)); 
  rgb.show();

  setupMicI2S();
  setupSpeakerI2S();

  testSound();

  lcd.clear();
  lcd.print("Stella Hazir");
}

void loop() {
  if (Serial.available()) {
    char cmd = (char)Serial.read();
    
    if (cmd == 'R') {       // Kayıt İsteği
      kayitVeGonder_Streamed();
      
    } else if (cmd == 'A') { // Ses Çalma Modu
      sesCal();
      
    } else if (cmd == 'T') { // Metin Yazdırma
      String text = Serial.readStringUntil('\n');
      text.trim();
      text = trToAscii(text);
      uzunMetinYazdir(text);
    }
  }
}

// --- YARDIMCI FONKSİYONLAR (Aynen korundu) ---

String trToAscii(String s) {
  s.replace("ç", "c"); s.replace("Ç", "C");
  s.replace("ğ", "g"); s.replace("Ğ", "G");
  s.replace("ı", "i"); s.replace("İ", "I");
  s.replace("ö", "o"); s.replace("Ö", "O");
  s.replace("ş", "s"); s.replace("Ş", "S");
  s.replace("ü", "u"); s.replace("Ü", "U");
  return s;
}

// 2. Dikey Kaydıran Yazdırma Fonksiyonu
void uzunMetinYazdir(String text) {
  // Önce gelen metni Türkçe karakterlerden arındır
  text = trToAscii(text); 

  lcd.clear();
  int len = text.length();

  // Metni 16 karakterlik bloklar halinde aşağı doğru ötele
  for (int i = 0; i < len; i += 16) {
    lcd.clear();

    // Üst satır (Mevcut parça)
    lcd.setCursor(0, 0);
    lcd.print(text.substring(i, i + 16));

    // Alt satır (Gelecek parça - varsa)
    if (i + 16 < len) {
      lcd.setCursor(0, 1);
      lcd.print(text.substring(i + 16, i + 32));
    }

    // Okuma hızı (1.5 saniye bekle)
    delay(1500); 
  }
}

// --- I2S ve SES İŞLEME (Önceki kodunuzdan aynen alınmıştır) ---
void setupMicI2S() {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8, .dma_buf_len = 256,
    .use_apll = false, .tx_desc_auto_clear = false, .fixed_mclk = 0
  };
  i2s_pin_config_t pins = {
    .bck_io_num = MIC_SCK, .ws_io_num = MIC_WS,
    .data_out_num = I2S_PIN_NO_CHANGE, .data_in_num = MIC_SD
  };
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pins);
}

void setupSpeakerI2S() {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8, .dma_buf_len = 64,
    .use_apll = false, .tx_desc_auto_clear = true, .fixed_mclk = 0
  };
  i2s_pin_config_t pins = {
    .bck_io_num = SPK_BCLK, .ws_io_num = SPK_LRC,
    .data_out_num = SPK_DIN, .data_in_num = I2S_PIN_NO_CHANGE
  };
  i2s_driver_install(I2S_NUM_1, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_1, &pins);
}

void kayitVeGonder_Streamed() {
  rgb.setPixelColor(0, rgb.Color(255, 0, 0)); rgb.show(); // Kırmızı (Kayıt)
  uint32_t totalOutBytes = RECORD_BYTES;
  Serial.write((uint8_t*)&totalOutBytes, 4);

  size_t br = 0; uint8_t inBuf[CHUNK_BYTES];
  int32_t in32[CHUNK_BYTES/4]; int16_t out16[CHUNK_BYTES/4];
  
  // Isındırma
  i2s_read(I2S_NUM_0, inBuf, 512, &br, 50);

  uint32_t sent = 0;
  while (sent < totalOutBytes) {
    size_t r = 0;
    i2s_read(I2S_NUM_0, inBuf, CHUNK_BYTES, &r, portMAX_DELAY);
    if(r==0) continue;
    int samples = r/4;
    memcpy(in32, inBuf, samples*4);
    
    int64_t mean = 0; for(int i=0; i<samples; i++) mean += in32[i];
    mean /= samples;
    
    for(int i=0; i<samples; i++) {
      int32_t s = (in32[i] - (int32_t)mean) >> 10;
      out16[i] = constrain(s, -12000, 12000);
    }
    uint32_t outBytes = samples * 2;
    if (outBytes > totalOutBytes - sent) outBytes = totalOutBytes - sent;
    Serial.write((uint8_t*)out16, outBytes);
    sent += outBytes;
  }
  rgb.setPixelColor(0, rgb.Color(255, 200, 0)); rgb.show(); // Sarı (İşleniyor)
}

// yapısına uygun, 1024 byte chunk okuyan ses fonksiyonu
//
void sesCal() {
  uint8_t sizeBuffer[4];
  
  // 1. Önce ses dosyasının toplam boyutunu (4 byte) oku
  if (Serial.readBytes((char*)sizeBuffer, 4) != 4) return;
  
  uint32_t audioSize;
  memcpy(&audioSize, sizeBuffer, 4);
  
  if (audioSize == 0) return;

  // LED: Konuşuyor (Yeşil)
  rgb.setPixelColor(0, rgb.Color(0, 255, 0)); 
  rgb.show();

  // 2. Veriyi 1024 byte'lık paketler halinde al ve I2S'e yaz
  // ESP32'nin donanım tamponu küçük olduğu için 1024 byte en kararlı boyuttur.
  uint8_t chunk[1024]; 
  size_t written;
  uint32_t received = 0;

  while (received < audioSize) {
    // Kalan veri 1024'ten az ise sadece kalanı oku, yoksa 1024 oku
    int toRead = (audioSize - received) > 1024 ? 1024 : (audioSize - received);
    
    // Seri porttan veriyi bekle
    // Eğer veri gelmezse (timeout) döngü kilitlenmesin diye break ekledik
    if (Serial.readBytes((char*)chunk, toRead) != toRead) {
      break; 
    }

    // Hoparlöre (I2S) gönder
    i2s_write(I2S_NUM_1, chunk, toRead, &written, portMAX_DELAY);
    
    received += toRead;
  }
  
  // Bittiğinde LED'i Mavi yap (veya eski rengine döndür)
  rgb.setPixelColor(0, rgb.Color(0, 0, 250)); 
  rgb.show();

  lcd.clear();
  lcd.print("Stella Hazir");
}

void cleanSpeaker() {
  uint8_t silence[1024] = {0};
  size_t written = 0;
  // Hoparlördeki cızırtıyı önlemek için sessizlik gönder
  for (int i = 0; i < 4; i++) {
    i2s_write(I2S_NUM_1, silence, sizeof(silence), &written, portMAX_DELAY);
  }
}

void testSound() {
  uint8_t buffer[512];
  size_t written = 0;
  
  // Basit bir kare dalga (bip sesi) oluştur
  for (int i = 0; i < 512; i++) buffer[i] = (i % 32 < 16) ? 0x60 : 0x00;

  // 3 Kere Bip Yap
  for (int k = 0; k < 3; k++) {
    // LED Beyaz Yanar
    rgb.setPixelColor(0, rgb.Color(255, 255, 255));
    rgb.show();

    // Sesi I2S'e gönder (kısa süre)
    for (int j = 0; j < 12; j++) {
      i2s_write(I2S_NUM_1, buffer, sizeof(buffer), &written, portMAX_DELAY);
    }

    cleanSpeaker(); // Sesi kes
    
    // LED Söner
    rgb.setPixelColor(0, rgb.Color(0, 0, 0));
    rgb.show();
    delay(120); // İki bip arası bekleme
  }

  // Test bitince bekleme rengine (Mavi) dön
  rgb.setPixelColor(0, rgb.Color(0, 0, 255));
  rgb.show();
}