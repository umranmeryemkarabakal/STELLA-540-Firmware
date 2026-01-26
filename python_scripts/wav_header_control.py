import wave
with wave.open("out.wav", "rb") as w:
    print(w.getframerate(), w.getsampwidth()*8, w.getnchannels())