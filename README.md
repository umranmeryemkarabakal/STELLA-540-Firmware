# STELLA-540-Firmware

<p>
  <img src="https://img.shields.io/badge/ESP32--S3-E7352C?style=for-the-badge&logo=espressif&logoColor=white" alt="ESP32-S3" />
  <img src="https://img.shields.io/badge/Arduino-00979D?style=for-the-badge&logo=arduino&logoColor=white" alt="Arduino" />
  <img src="https://img.shields.io/badge/Python-3776AB?style=for-the-badge&logo=python&logoColor=white" alt="Python" />
  <img src="https://img.shields.io/badge/Whisper-20232A?style=for-the-badge" alt="Whisper" />
  <img src="https://img.shields.io/badge/OpenAI%20API-412991?style=for-the-badge" alt="OpenAI API" />
</p>

## 🇬🇧 Overview

Firmware and PC scripts for STELLA-540, a desk voice assistant. An ESP32-S3 records speech from an I2S microphone and streams it to a PC over serial; the PC transcribes it with Whisper, generates a reply with the OpenAI API, turns it into speech and streams the audio back to the ESP32 for playback. An LCD shows the reply and an Arduino-driven OLED animates a face while it talks.

**Quick start:** `pip install -r requirements.txt && python python_scripts/main.py`

## 🇹🇷 Proje hakkında

Masaüstü sesli asistan STELLA-540 için firmware ve bilgisayar tarafı betikleri. ESP32-S3, I2S mikrofondan sesi kaydedip seri port üzerinden bilgisayara gönderir. Bilgisayar sesi Whisper ile metne çevirir, OpenAI API ile yanıt üretir, yanıtı sese dönüştürüp ESP32'ye geri yollar ve ses I2S üzerinden çalınır. Yanıt metni LCD'de görünür; Arduino'ya bağlı OLED ekranda konuşurken hareket eden bir yüz animasyonu oynar.

## ✨ Özellikler

- 16 kHz mono I2S ses kaydı ve seri port üzerinden aktarım
- Whisper ile konuşmadan metne, `gpt-4o-mini` ile yanıt, `tts-1` ile metinden sese
- NeoPixel LED ile durum göstergesi
- 16x2 I2C LCD'de yanıt metni, SSD1306 OLED'de yüz animasyonu
- Her donanım parçası için ayrı test çizimleri

## ⚙️ Kurulum ve çalıştırma

**Firmware (Arduino IDE, ESP32 kart paketi):**

- `integration/esp32_sis.ino` dosyasını ESP32-S3'e yükleyin.
- `integration/arduino_oled.ino` dosyasını OLED'i süren Arduino'ya yükleyin.
- Kütüphaneler: Adafruit NeoPixel, Adafruit GFX, Adafruit SSD1306, LiquidCrystal_I2C.

**Bilgisayar tarafı:**

```bash
python -m venv .venv
source .venv/bin/activate        # Windows: .venv\Scripts\activate
pip install -r requirements.txt
```

```bash
export OPENAI_API_KEY="..."      # anahtar koda yazılmaz, ortam değişkeninden okunur
python python_scripts/main.py
```

`main.py` içindeki `PORT_ESP` ve `PORT_ARD` değerlerini kendi seri portlarınıza göre değiştirin.

## 📁 Dosya yapısı

```text
STELLA-540-Firmware/
├── integration/
│   ├── arduino_oled.ino
│   ├── audio_stt_loop.ino
│   └── esp32_sis.ino
├── python_scripts/
│   ├── audio_receiver.py.py
│   ├── main.py
│   ├── wav_header_control.py
│   └── whisper_stt.py
└── tests/
    ├── esp32_temperature_test.ino
    ├── lcd_test.ino
    ├── led_status_test.ino
    ├── mic_i2s_test.ino
    ├── oled_test.ino
    └── wifi_https_connection_test.ino
```

## 📝 Notlar

- Whisper `medium` modeli ilk çalıştırmada indirilir ve CPU'da yavaş çalışabilir; `small` ya da `tiny` daha hızlıdır.
- `pydub` için sistemde FFmpeg kurulu olmalıdır.
