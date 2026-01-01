#include <driver/i2s.h>

#define I2S_WS   15   // LRCLK
#define I2S_SCK  14   // BCLK
#define I2S_SD   13   // DOUT

const int SAMPLE_RATE     = 16000;   // 16 kHz mono
const int RECORD_SECONDS  = 5;       // 5 sn kayıt
const int BAUDRATE        = 921600;  // hızlı UART

void setupI2S() {
  i2s_config_t i2s_config = {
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

  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK,
    .ws_io_num = I2S_WS,
    .data_out_num = -1,
    .data_in_num = I2S_SD
  };

  esp_err_t err = i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  if (err != ESP_OK) {
    while (1); // hata varsa burada takıl
  }

  err = i2s_set_pin(I2S_NUM_0, &pin_config);
  if (err != ESP_OK) {
    while (1);
  }

  i2s_zero_dma_buffer(I2S_NUM_0);
}

void recordAndSendOnce() {
  uint32_t totalSamples = SAMPLE_RATE * RECORD_SECONDS;
  uint32_t sentSamples  = 0;

  int32_t i2sBuffer[256];
  size_t bytesRead;

  while (sentSamples < totalSamples) {
    esp_err_t res = i2s_read(I2S_NUM_0, (void*)i2sBuffer, sizeof(i2sBuffer), &bytesRead, portMAX_DELAY);
    if (res != ESP_OK || bytesRead == 0) {
      continue;
    }

    int samplesInBuffer = bytesRead / 4; // 32-bit -> 4 byte

    for (int i = 0; i < samplesInBuffer && sentSamples < totalSamples; i++) {
      int32_t sample32 = i2sBuffer[i];
      int16_t sample16 = sample32 >> 14;   // 32 bit -> 16 bit (gain ayarı)
      Serial.write((uint8_t*)&sample16, sizeof(sample16));
      sentSamples++;
    }
  }

  Serial.flush();
}

void setup() {
  Serial.begin(BAUDRATE);   // COM14 üzerinden
  setupI2S();
  // Başlangıçta PC'ye "READY\n" diyebiliriz ama audioyu karıştırmasın diye susuyoruz.
}

void loop() {
  // PC'den 'R' gelince 1 defa kayıt gönder
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'R') {
      recordAndSendOnce();
    }
  }
}
