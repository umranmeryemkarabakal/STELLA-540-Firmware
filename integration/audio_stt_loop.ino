#include <driver/i2s.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_NeoPixel.h>

/* ================= RGB LED ================= */
#define RGB_PIN 48
#define LED_BRIGHTNESS 5
Adafruit_NeoPixel rgb(1, RGB_PIN, NEO_GRB + NEO_KHZ800);

void setColor(uint8_t r, uint8_t g, uint8_t b){
  rgb.setPixelColor(0, rgb.Color(r,g,b));
  rgb.show();
}
void blue()  { setColor(0,0,255); }
void red()   { setColor(255,0,0); }
void green() { setColor(0,255,0); }

/* ================= LCD ================= */
#define SDA_PIN 8
#define SCL_PIN 9
LiquidCrystal_I2C lcd(0x27, 16, 2);

String text = "";
int scrollPos = 0;
unsigned long lastScroll = 0;
const unsigned long SCROLL_MS = 800;

String trToAscii(String s) {
  s.replace("ç","c"); s.replace("Ç","C");
  s.replace("ğ","g"); s.replace("Ğ","G");
  s.replace("ı","i"); s.replace("İ","I");
  s.replace("ö","o"); s.replace("Ö","O");
  s.replace("ş","s"); s.replace("Ş","S");
  s.replace("ü","u"); s.replace("Ü","U");
  return s;
}

void showFrame() {
  String padded = text;
  while (padded.length() < 32) padded += " ";
  int start = scrollPos;
  if (start < 0) start = 0;
  if (start > (int)padded.length() - 32) start = padded.length() - 32;
  String w = padded.substring(start, start + 32);

  lcd.setCursor(0,0); lcd.print(w.substring(0,16));
  lcd.setCursor(0,1); lcd.print(w.substring(16,32));
}

void setText(String s){
  s = trToAscii(s);
  text = s.length() ? s : " ";
  if (text.length() > 200) text = text.substring(0,200);
  scrollPos = 0;
  lcd.clear();
  showFrame();
}

/* ================= MIC (INMP441) ================= */
#define MIC_WS   15
#define MIC_BCLK 14
#define MIC_DOUT 13

/* ================= SPEAKER (MAX98357A) ================= */
#define SPK_DIN  16
#define SPK_BCLK 17
#define SPK_LRC  18

const int SAMPLE_RATE = 16000;
const int RECORD_SECONDS = 5;
const int TOTAL_SAMPLES = SAMPLE_RATE * RECORD_SECONDS;
const int SHIFT_GAIN = 14;   // kısık/boşsa 13, distorsiyon varsa 15

int16_t* rec = nullptr;

/* tekrar çalmayı engellemek için */
bool hasRecording = false;
bool playedForThisText = false;

/* tekrar tetiklemeyi engellemek için */
bool busy = false;         // kayıt/gönderme sırasında
bool waitingText = false;  // 'T' sonrası satır bekleniyor

/* ================= I2S SETUP ================= */
void setupMic() {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };

  i2s_pin_config_t pins = {
    .bck_io_num = MIC_BCLK,
    .ws_io_num = MIC_WS,
    .data_out_num = -1,
    .data_in_num = MIC_DOUT
  };

  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pins);
  i2s_zero_dma_buffer(I2S_NUM_0);
}

void setupSpeaker() {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 512,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };

  i2s_pin_config_t pins = {
    .bck_io_num = SPK_BCLK,
    .ws_io_num = SPK_LRC,
    .data_out_num = SPK_DIN,
    .data_in_num = -1
  };

  i2s_driver_install(I2S_NUM_1, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_1, &pins);
  i2s_zero_dma_buffer(I2S_NUM_1);
}

/* ================= RECORD (RAM) ================= */
void record5s() {
  red();
  setText("Kayit aliniyor...");

  int32_t buf[256];
  size_t bytesRead = 0;
  int idx = 0;

  while (idx < TOTAL_SAMPLES) {
    if (i2s_read(I2S_NUM_0, buf, sizeof(buf), &bytesRead, portMAX_DELAY) == ESP_OK && bytesRead > 0) {
      int samples = bytesRead / 4;
      for (int i=0; i<samples && idx<TOTAL_SAMPLES; i++) {
        rec[idx++] = (int16_t)(buf[i] >> SHIFT_GAIN);
      }
    }
  }

  hasRecording = true;
  playedForThisText = false;
}

/* ================= SEND PCM ================= */
void sendPCM() {
  uint32_t bytes = (uint32_t)TOTAL_SAMPLES * 2;
  Serial.write((uint8_t*)&bytes, 4);
  Serial.write((uint8_t*)rec, bytes);
  Serial.flush();
}

/* ================= PLAYBACK (tek sefer) ================= */
void playBackOnce() {
  if (!hasRecording || playedForThisText) return;

  green();
  i2s_zero_dma_buffer(I2S_NUM_1);

  int idx = 0;
  while (idx < TOTAL_SAMPLES) {
    int chunkSamples = 1024;
    if (idx + chunkSamples > TOTAL_SAMPLES) chunkSamples = TOTAL_SAMPLES - idx;

    const uint8_t* p = (const uint8_t*)(rec + idx);
    size_t bytesToWrite = (size_t)chunkSamples * 2;
    size_t bytesWrittenTotal = 0;

    while (bytesWrittenTotal < bytesToWrite) {
      size_t written = 0;
      esp_err_t err = i2s_write(I2S_NUM_1,
                                p + bytesWrittenTotal,
                                bytesToWrite - bytesWrittenTotal,
                                &written,
                                portMAX_DELAY);
      if (err != ESP_OK) break;
      bytesWrittenTotal += written;
    }

    idx += chunkSamples;
  }

  playedForThisText = true;
}

/* ================= SERIAL ================= */
String line = "";

void setup() {
  Serial.begin(115200);

  rgb.begin();
  rgb.setBrightness(LED_BRIGHTNESS);

  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init();
  lcd.backlight();

  setupMic();
  setupSpeaker();

  rec = (int16_t*)malloc((size_t)TOTAL_SAMPLES * sizeof(int16_t));
  if (!rec) {
    setText("RAM yok!");
    while (1) { setColor(0,0,255); delay(200); setColor(0,0,0); delay(200); }
  }

  blue();
  setText("STT bekliyor...");
}

void loop() {
  // LCD scroll
  if (text.length() > 32) {
    unsigned long now = millis();
    if (now - lastScroll >= SCROLL_MS) {
      lastScroll = now;
      scrollPos++;
      int maxStart = (int)text.length() - 32;
      if (maxStart < 0) maxStart = 0;
      if (scrollPos > maxStart) scrollPos = 0;
      showFrame();
    }
  }

  // Serial read (TEK BLOK!)
  while (Serial.available()) {
    char c = Serial.read();

    // kayıt/gönderme sırasında yeni komutları yut (tekrar tetiklemeyi keser)
    if (busy && c != '\n' && c != '\r') {
      continue;
    }

    if (!waitingText) {
      if (c == 'R') {
        busy = true;

        record5s();
        sendPCM();

        busy = false;

        blue();
        setText("STT bekliyor...");
      }
      else if (c == 'T') {
        waitingText = true;
        line = "";
      }
    } else {
      // 'T' sonrası satır topla
      if (c == '\n') {
        line.trim();

        // boş satırsa hiçbir şey yapma
        if (line.length() > 0) {
          setText(line);
          delay(300);
          playBackOnce();     // sadece 1 kere
        }

        waitingText = false;
        line = "";
      } else if (c != '\r') {
        // LCD bozulmasın diye sadece ASCII kabul et
        uint8_t uc = (uint8_t)c;
        if (uc >= 32 && uc <= 126) line += c;
        else line += ' ';
      }
    }
  }
}
