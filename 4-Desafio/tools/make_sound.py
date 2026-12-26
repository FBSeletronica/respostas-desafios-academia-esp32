#!/usr/bin/env python3
"""Creates data/doorbell.wav, a "ding-dong" in 8 bits, mono, 22050 Hz.

Not needed to build the project: run it only to change the sound.
You can also replace the file with another PCM .wav of 8 or 16 bits.
"""
import math
import wave
from pathlib import Path

RATE = 22050
NOTES = [(659.3, 0.7), (523.3, 1.1)]    # frequency (Hz) and duration (s)

samples = bytearray()
for frequency, duration in NOTES:
    count = int(RATE * duration)
    for i in range(count):
        t = i / RATE
        attack = min(1, t / 0.005)
        volume = attack * math.exp(-4 * t) * min(1, (count - i) / 400)
        tone = math.sin(2 * math.pi * frequency * t) + 0.35 * math.sin(4 * math.pi * frequency * t)
        samples.append(128 + round(90 * volume * tone))

path = Path(__file__).parent.parent / "data" / "doorbell.wav"
with wave.open(str(path), "wb") as file:
    file.setnchannels(1)
    file.setsampwidth(1)
    file.setframerate(RATE)
    file.writeframes(samples)
print(f"{path}: {len(samples)} bytes")
