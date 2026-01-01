import serial
import wave
import time

PORT = "COM5"       # <-- ESP32'nin COM portu
BAUD = 921600        # Arduino koduyla aynı
SAMPLE_RATE = 16000
SECONDS = 5

NUM_SAMPLES = SAMPLE_RATE * SECONDS
BYTES_TO_READ = NUM_SAMPLES * 2   # 16-bit mono

print(f"Baglaniliyor: {PORT} @ {BAUD}")
ser = serial.Serial(PORT, BAUD, timeout=10)

# ESP32 reset olmuş olabilir, biraz bekleyelim
time.sleep(2)

# Buffer'ı temizle
ser.reset_input_buffer()

print("ESP32'ye 'R' gonderiliyor (kayit baslat)...")
ser.write(b'R')
ser.flush()

print(f"{SECONDS} saniyelik veri okunuyor...")
data = bytearray()
start_time = time.time()

while len(data) < BYTES_TO_READ:
    chunk = ser.read(BYTES_TO_READ - len(data))
    if not chunk:
        # zaman aşımı
        break
    data.extend(chunk)

ser.close()

print(f"Alinan byte sayisi: {len(data)}")

if len(data) == 0:
    print("HIC veri gelmedi. Port/baud/kod tekrar kontrol edilmeli.")
else:
    with wave.open("record_pc.wav", "wb") as wf:
        wf.setnchannels(1)       # mono
        wf.setsampwidth(2)       # 16 bit
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(data)

    print("record_pc.wav olusturuldu, ayni klasorde dinleyebilirsin.")
