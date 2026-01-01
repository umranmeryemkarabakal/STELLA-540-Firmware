import struct
import time
import wave
import unicodedata

import serial
import whisper

# --- AYARLAR ---
PORT = "COM5"          # ESP32'nin COM'u
BAUD = 115200
MODEL_NAME = "medium"  # daha iyi: medium (yavaş), hızlı: small/tiny
WAV_PATH = "esp.wav"
# ---------------

def tr_to_ascii(s: str) -> str:
    s = unicodedata.normalize("NFKD", s)
    s = "".join(ch for ch in s if not unicodedata.combining(ch))
    table = str.maketrans({
        "ç":"c","Ç":"C",
        "ğ":"g","Ğ":"G",
        "ı":"i","İ":"I",
        "ö":"o","Ö":"O",
        "ş":"s","Ş":"S",
        "ü":"u","Ü":"U",
    })
    s = s.translate(table)
    # LCD için güvenli ASCII aralığı
    s = "".join(ch if 32 <= ord(ch) <= 126 else " " for ch in s)
    return " ".join(s.split()).strip()

def main():
    print("Whisper model yukleniyor:", MODEL_NAME)
    model = whisper.load_model(MODEL_NAME)

    # 1) ESP32'ye R gönder, PCM al
    with serial.Serial(PORT, BAUD, timeout=10) as ser:
        time.sleep(2)
        ser.reset_input_buffer()

        print("ESP32'ye R gonderiliyor (5sn kayit)...")
        ser.write(b"R")

        hdr = ser.read(4)
        if len(hdr) != 4:
            raise RuntimeError("ESP32'dan 4 byte uzunluk header'i gelmedi.")

        total_bytes = struct.unpack("<I", hdr)[0]
        print("Gelecek PCM byte:", total_bytes)

        pcm = bytearray()
        while len(pcm) < total_bytes:
            chunk = ser.read(min(4096, total_bytes - len(pcm)))
            if not chunk:
                raise RuntimeError("PCM okuma yarida kesildi.")
            pcm.extend(chunk)

    # 2) WAV yaz
    print("WAV yaziliyor:", WAV_PATH)
    with wave.open(WAV_PATH, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(16000)
        wf.writeframes(pcm)

    # 3) STT
    print("STT yapiliyor...")
    res = model.transcribe(WAV_PATH, language="tr", task="transcribe")
    text = (res.get("text") or "").strip()
    print("HAM METIN:", text)

    # 4) LCD icin ASCII
    text_ascii = tr_to_ascii(text)
    print("LCD METIN:", text_ascii)

    # 5) ESP32'ye metni gönder (LCD yazsın + ses çalsın)
    with serial.Serial(PORT, BAUD, timeout=3) as ser:
        time.sleep(1)
        payload = ("T" + text_ascii + "\n").encode("ascii", errors="ignore")
        ser.write(payload)

    print("Bitti: LCD'ye gonderildi.")

if __name__ == "__main__":
    main()
