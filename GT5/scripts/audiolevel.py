"""Levels of an AUDIO_WAV capture: audiolevel.py <file.f32> [--ch 2|6|8] [--wav out.wav] [--rate 48000]

Prints RMS and peak per 5 seconds, so a muted run can still show whether the game made
sound, and optionally writes a 16-bit WAV to listen to later.
--ch: channels a frame (2 unless the run had PS3_AUDIO_CHANNELS=6 or 8: the log line
"[audio] AUDIO_WAV: 8 channels, FL FR FC LFE BL BR SL SR" says so). With more than 2 it
also prints each channel's RMS; audiochannels.py says more about which channel carries what.
"""
import array
import math
import sys
import wave

path = sys.argv[1]
rate = int(sys.argv[sys.argv.index("--rate") + 1]) if "--rate" in sys.argv else 48000
out = sys.argv[sys.argv.index("--wav") + 1] if "--wav" in sys.argv else None
ch = int(sys.argv[sys.argv.index("--ch") + 1]) if "--ch" in sys.argv else 2
NAMES = {2: "FL FR", 6: "FL FR FC LFE SL SR", 8: "FL FR FC LFE BL BR SL SR"}
wav = None
if out:
    wav = wave.open(out, "wb")
    wav.setnchannels(ch)
    wav.setsampwidth(2)
    wav.setframerate(rate)
if ch != 2:
    print("channels:", NAMES.get(ch, ch))
block = rate * ch * 5
t = 0
with open(path, "rb") as f:
    while True:
        data = f.read(block * 4)
        if len(data) < 4 * ch:
            break
        s = array.array("f")
        s.frombytes(data[: len(data) // (4 * ch) * 4 * ch])
        total = 0.0
        peak = 0.0
        for v in s:
            total += v * v
            if abs(v) > peak:
                peak = abs(v)
        rms = math.sqrt(total / len(s))
        line = f"{t:5d}s  rms {rms:7.4f}  peak {peak:7.4f}"
        if ch != 2:
            per = []
            for c in range(ch):
                x = s[c::ch]
                per.append(math.sqrt(sum(v * v for v in x) / max(1, len(x))))
            line += "  per channel " + " ".join(f"{r:6.4f}" for r in per)
        print(line)
        if wav:
            pcm = array.array("h", (max(-32768, min(32767, int(v * 32767))) for v in s))
            wav.writeframes(pcm.tobytes())
        t += 5
if wav:
    wav.close()
print("seconds captured:", t)
