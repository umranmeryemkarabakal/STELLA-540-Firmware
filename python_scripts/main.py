import serial, struct, time, wave, whisper, os, io, array
from openai import OpenAI
from pydub import AudioSegment


PORT_ESP = "COM14"      
PORT_ARD = "COM15"     

BAUD_ESP = 921600      
BAUD_ARD = 9600         

client = OpenAI(api_key=os.getenv("OPENAI_API_KEY"))

def main():
    print("1️⃣ Bağlantılar kuruluyor...")
    

    try:
        ser_esp = serial.Serial(PORT_ESP, BAUD_ESP, timeout=20)
        ser_esp.reset_input_buffer()
        print(f"✅ ESP32 Bağlandı: {PORT_ESP}")
    except Exception as e:
        print(f"❌ ESP32 Hatası: {e}"); return

    try:
        ser_ard = serial.Serial(PORT_ARD, BAUD_ARD, timeout=2)
        time.sleep(2) 
        print(f"✅ Arduino Bağlandı: {PORT_ARD}")
    except Exception as e:
        print(f"❌ Arduino Hatası (OLED çalışmayacak): {e}")
        ser_ard = None


    print("🧠 Whisper yükleniyor...")
    try:
        model = whisper.load_model("medium", device="cpu")
    except Exception as e:
        print("Model Hatası:", e); return

    while True:
        try:
            print("\n" + "="*30)
            
            # 1. Bekleme Modu (Arduino'ya 'S' gönder - Sus/Idle)
            if ser_ard: ser_ard.write(b'S')
            
            input("🎙️ Kayıt için ENTER (Çıkış: Ctrl+C)...")
            
            # --- KAYIT AL (ESP32) ---
            print("KAYIT BAŞLATILIYOR...")
            ser_esp.reset_input_buffer()
            ser_esp.write(b'R') 

            header = ser_esp.read(4)
            if len(header) != 4: print("❌ Veri gelmedi."); continue
            
            total_bytes = struct.unpack("<I", header)[0]
            print(f"📦 Veri alınıyor: {total_bytes} byte")
            pcm_data = ser_esp.read(total_bytes)
            
            # WAV Kaydet
            with wave.open("input.wav", "wb") as wf:
                wf.setnchannels(1); wf.setsampwidth(2); wf.setframerate(16000); wf.writeframes(pcm_data)

            # --- TRANSKRİPSİYON ---
            print("🧠 Düşünülüyor...")
            res = model.transcribe("input.wav", language="tr", fp16=False)
            text = res["text"].strip()
            print(f"📝 DUYULAN: {text}")

            # Tetikleyici Kelime Kontrolü ("Hey Stella")
            if not text: continue
            triggers = [
                    # İsim çekirdeği
                    "stella", "stela", "stell", "tella",
                    
                    # Türkçe / fonetik varyasyonlar
                    "sitella", "sıtella", "setella", "istella", "ıstella", "estella",
                    "sitela", "sıtela", "setela",
                    
                    # ASR sık hatalar
                    "heystella", "heyistella", "heystela", "haysitella",
                    "stellaa", "stel la",
                    
                    # Selam + isim
                    "hey stella", "hi stella", "hello stella",
                    "hey stela", "hey sitella", "hey estella",
                    "selam stella", "merhaba stella",
                    "selam stela", "merhaba stela"
                ]
            command_found = False
            text_lower = text.lower() # Karşılaştırma için küçült

            for trigger in triggers:
                if trigger in text_lower:
                    # Tetikleyici kelimeyi bul ve sonrasını böl (sadece ilk eşleşmede)
                    parts = text_lower.split(trigger, 1)
                    
                    # Tetikleyiciden sonra gelen kısmı al ve temizle
                    if len(parts) > 1:
                        clean_command = parts[1].strip(" .,-?!") 
                        
                        if clean_command: # Eğer kelimeden sonra bir komut varsa
                            text = clean_command # Ana metni güncelle (artık sadece komut var)
                            command_found = True
                            print(f"✂️ Tetikleyici ({trigger}) kesildi. Komut: {text}")
                            break # Döngüden çık, ilk bulduğunu kabul et
                        else:
                            # İsim söylendi ama devamında bir şey yok
                            print(f"⚠️ Sadece ismimi söyledin ({trigger}), komut yok.")
                            command_found = False 
                            break
            
            # Eğer komut bulunamadıysa (isim yoksa veya sadece isim varsa)
            if not command_found:
                print("🛑 'Hey Stella' veya komut algılanamadı, cevap verilmiyor.")
                continue # Döngünün başına dön, GPT'ye gitme


            print(f"📝 GÖNDERİLEN SORU: {text}")
            # --- GPT CEVABI ---
            print("🤖 Cevap hazırlanıyor...")
            completion = client.chat.completions.create(
                model="gpt-4o-mini",
                messages=[{"role": "system", "content": "Sen Stella adında bir asistansın. Türkçe kısa cevap ver. Tek cümleyi, 5 kelimeyi geçme. Münkün olduğunca kısa ve öz konuş. Uzun cevap verirsen kızarım. Uzun cevap verdiğinde sistem bozuluyo o yüzden dikkat et. ÖNEMLİ!!!!!!!!"}, {"role": "user", "content": text}]
            )
            reply = completion.choices[0].message.content
            print(f"💬 STELLA: {reply}")

            # --- TTS SES ---
            print("🗣️ Ses sentezleniyor...")
            response = client.audio.speech.create(
                model="tts-1",
                voice="nova",
                input=reply[0:48]
            )
            
            # MP3 -> PCM Dönüşüm
            mp3_audio = io.BytesIO(response.content)
            audio = AudioSegment.from_file(mp3_audio, format="mp3")
            audio = audio.set_frame_rate(16000).set_channels(1).set_sample_width(2)
            
            # Byte Swap (Endianness düzeltmesi)
            audio_array = audio.get_array_of_samples()
            swapped_data = array.array('h', audio_array)
            swapped_data.byteswap()
            raw_data = swapped_data.tobytes()

            # --- GÖNDERİM & ANİMASYON ---
            
            # 1. LCD'ye Yazı Gönder (ESP32)
            ser_esp.write(b'T')
            ser_esp.write((reply + "\n").encode("utf-8"))
            # LCD yazarken Arduino konuşmaya başlasın mı? İsteğe bağlı.
            # Şu an LCD yazarken bekliyoruz, sonra konuşuyoruz.

            time.sleep(1.0) # LCD'nin ilk satırı yazması için ufak bir es

            # 2. ARDUINO'YA "KONUŞ" EMRİ VER
            if ser_ard: ser_ard.write(b'K')

            # 3. SESİ ESP32'YE GÖNDER
            data_len = len(raw_data)
            print(f"📤 Ses gönderiliyor ({data_len} byte)...")
            
            ser_esp.write(b'A') 
            ser_esp.write(struct.pack("<I", data_len))
            
            # BURASI DEĞİŞTİ: 2048 yerine 1024 yapıldı (Çalışan main.py yapısı)
            chunk_size = 1024 
            
            for i in range(0, data_len, chunk_size):
                chunk = raw_data[i:i+chunk_size]
                ser_esp.write(chunk)
                # İhtiyaç olursa buffer taşmasını önlemek için çok kısa bir bekleme (opsiyonel)
                # time.sleep(0.001) 
                time.sleep((chunk_size / 32000.0) * 0.70)
            
            print("✅ Ses verisi bitti.")
            
            # Ses verisi bitti ama ESP32 hala çalıyor olabilir (Buffer farkı).
            # Tam senkronizasyon için yaklaşık ses süresi kadar bekleyelim veya
            # Python gönderimi bitirince Arduino'yu susturalım (hafif erken susabilir, sorun değil).
            
            print("✅ Ses verisi bitti.")
            
            # Sesin fiziksel çalma süresi kadar bekle (Opsiyonel ama daha doğal durur)
            audio_duration = len(audio) / 1000.0 # ms to sec
            time.sleep(0.5) # Tamponun boşalması için ek süre

            # 4. ARDUINO'YA "SUS" EMRİ VER
            if ser_ard: ser_ard.write(b'S')

        except KeyboardInterrupt:
            if ser_ard: ser_ard.close()
            ser_esp.close()
            break
        except Exception as e:
            print(f"Genel Hata: {e}")

if __name__ == "__main__":
    main()