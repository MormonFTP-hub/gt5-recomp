"""Which channel of a surround capture carries what (no ears needed):

  audiochannels.py <file.f32> [--ch 8] [--order pc|ps3] [--from <s>] [--to <s>]

The file: AUDIO_WAV from a run with PS3_AUDIO_CHANNELS=6 or 8 (the PC's order, --order pc, the default:
FL FR FC LFE BL BR SL SR, or FL FR FC LFE SL SR for 6), or AUDIO_WAV8 (the game's own eight-channel port before
any mixing, the PS3's order: --order ps3, L R C LFE Ls Rs Lb Rb). Raw float32, 48 kHz, interleaved.

Per channel: its level (RMS, dBFS), peak, how much of the time it has sound (100 ms windows above -60 dBFS), the
share of its energy under 150 Hz (an LFE channel should be nearly all low), and how alike it is to the front left
and right (correlation over the windows where both have sound: about 1 means a copy of the front, not surround
of its own). Then a few plain lines: whether anything but the front pair has sound, whether the LFE is low, and,
for the PC order, which pair the game's surround sound landed on. It reports; deciding a pass is the reader's.
Needs numpy. Reads the file in pieces and looks at every 4th window for the spectra: light on the PC.
"""
import os
import sys

import numpy as np

NAMES = {
    ("pc", 8): ["FL", "FR", "FC", "LFE", "BL", "BR", "SL", "SR"],
    ("pc", 6): ["FL", "FR", "FC", "LFE", "SL", "SR"],
    ("pc", 2): ["FL", "FR"],
    ("ps3", 8): ["L", "R", "C", "LFE", "Ls", "Rs", "Lb", "Rb"],
    ("ps3", 2): ["L", "R"],
}


def arg(name, default):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def main():
    path = sys.argv[1]
    ch = int(arg("--ch", "8"))
    order = arg("--order", "pc")
    sr = 48000
    t0, t1 = float(arg("--from", "0")), arg("--to", None)
    names = NAMES.get((order, ch), ["ch%d" % c for c in range(ch)])
    frames = os.path.getsize(path) // (4 * ch)
    a = int(t0 * sr)
    b = frames if t1 is None else min(frames, int(float(t1) * sr))
    if b <= a:
        print("nothing to read: the file has %.1f s at %d channels" % (frames / sr, ch))
        return
    d = np.memmap(path, dtype="<f4", mode="r", shape=(frames, ch))
    win = sr // 10                                        # 100 ms
    sq = np.zeros(ch)
    peak = np.zeros(ch)
    active = np.zeros(ch, dtype=np.int64)
    low = np.zeros(ch)
    allf = np.zeros(ch)
    corr = np.zeros((ch, 2))
    corr_n = np.zeros(ch, dtype=np.int64)
    nwin = 0
    freqs = np.fft.rfftfreq(win, 1.0 / sr)
    lowmask = freqs < 150.0
    for i, s in enumerate(range(a, b - win + 1, win)):
        x = np.asarray(d[s:s + win], dtype=np.float64)
        e = (x * x).sum(axis=0)
        sq += e
        peak = np.maximum(peak, np.abs(x).max(axis=0))
        rms = np.sqrt(e / win)
        on = rms > 1e-3                                   # -60 dBFS
        active += on
        nwin += 1
        if i % 4:
            continue
        spec = np.abs(np.fft.rfft(x * np.hanning(win)[:, None], axis=0)) ** 2
        low += spec[lowmask].sum(axis=0)
        allf += spec.sum(axis=0)
        for c in range(ch):
            if not on[c]:
                continue
            for k in (0, 1):
                if c == k or not on[k] or k >= ch:
                    continue
                xc, xk = x[:, c] - x[:, c].mean(), x[:, k] - x[:, k].mean()
                den = np.sqrt((xc * xc).sum() * (xk * xk).sum())
                if den > 0:
                    corr[c, k] += (xc * xk).sum() / den
            corr_n[c] += 1
    if not nwin:
        print("less than 100 ms in the range")
        return
    n = nwin * win
    print("%s: %.1f s read (%.1f s in the file), %d channels, order %s" % (os.path.basename(path), n / sr,
          frames / sr, ch, " ".join(names)))
    print("%-4s %8s %7s %7s %9s %8s %8s" % ("ch", "rms dB", "peak", "sound", "<150 Hz", "~left", "~right"))
    level = {}
    for c in range(ch):
        r = np.sqrt(sq[c] / n)
        db = 20 * np.log10(r) if r > 0 else -999.0
        level[names[c]] = (db, active[c] / nwin)
        lf = low[c] / allf[c] if allf[c] > 0 else 0.0
        cl = corr[c, 0] / corr_n[c] if corr_n[c] and c != 0 else float("nan")   # nan: itself, or no sound
        cr = corr[c, 1] / corr_n[c] if corr_n[c] and c != 1 else float("nan")
        print("%-4s %8.1f %7.3f %6.0f%% %8.0f%% %8.2f %8.2f" % (names[c], db, peak[c], 100.0 * active[c] / nwin,
              100.0 * lf, cl, cr))

    def has(nm):
        return nm in level and level[nm][1] > 0.05 and level[nm][0] > -60

    rest = [nm for nm in names[2:] if has(nm)]
    print("sound beyond the front pair:", ", ".join(rest) if rest else "none (the game mixed for stereo, or was silent)")
    for nm in ("LFE",):
        if nm in names:
            c = names.index(nm)
            if allf[c] > 0 and has(nm):
                print("LFE: %.0f%% of its energy under 150 Hz (%s)" % (100.0 * low[c] / allf[c],
                      "low, as an LFE should be" if low[c] / allf[c] > 0.8 else "NOT mostly low: a wrong channel there?"))
            else:
                print("LFE: quiet")
    if order == "pc" and ch == 8:
        side, back = has("SL") or has("SR"), has("BL") or has("BR")
        print("7.1: side pair (the game's surround pair) %s, back pair (the game's back pair) %s" % (
            "has sound" if side else "quiet", "has sound" if back else "quiet"))
        if back and not side:
            print("     only the back pair has sound: the surround pair may be in the wrong place (AUDIO_SWAP_SIDE_BACK?)")
    if order == "ps3" and ch == 8:
        print("game's port: surround pair %s, back pair %s" % (
            "has sound" if has("Ls") or has("Rs") else "quiet", "has sound" if has("Lb") or has("Rb") else "quiet"))


if __name__ == "__main__":
    main()
