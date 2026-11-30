#!/usr/bin/env python3
"""Sintesis musik & efek suara ORIGINAL (tanpa sampel pihak ketiga). Jalankan: python3 tools/gen_audio.py
Hasil: assets/audio/music/*.ogg (loop mulus) dan assets/audio/sfx/*.wav. Butuh numpy + ffmpeg (libvorbis)."""
import os, subprocess, wave, random, math
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "audio")
SR = 32000          # musik
SR_FX = 22050       # sfx


def mf(m): return 440.0 * 2 ** ((m - 69) / 12.0)


# ------------------------------------------------------------------ oscillator & envelope
def osc(kind, f, n, sr, duty=0.5, ph0=0.0):
    t = (np.arange(n) / sr) * f + ph0
    p = t % 1.0
    if kind == "sine": return np.sin(2 * np.pi * t)
    if kind == "square": return np.where(p < duty, 1.0, -1.0)
    if kind == "saw": return 2 * p - 1
    if kind == "tri": return 4 * np.abs(p - 0.5) - 1
    raise ValueError(kind)


def adsr(n, sr, a, d, s, r):
    na, nd, nr = int(a * sr), int(d * sr), int(r * sr)
    e = np.ones(n) * s
    na = min(na, n); e[:na] = np.linspace(0, 1, max(na, 1), endpoint=False)
    nd = min(nd, max(n - na, 0)); e[na:na + nd] = np.linspace(1, s, max(nd, 1), endpoint=False)
    nr = min(nr, n); e[n - nr:] *= np.linspace(1, 0, max(nr, 1))
    return e


def lowpass(x, cutoff, sr):
    a = 1 - math.exp(-2 * math.pi * cutoff / sr)
    y = np.empty_like(x); acc = 0.0
    # one-pole IIR; vektorisasi via lfilter-ish loop dalam blok kecil untuk kecepatan
    for i in range(len(x)):
        acc += a * (x[i] - acc); y[i] = acc
    return y


def fast_lp(x, k):
    """low-pass murah: rata-rata bergerak k sampel (cukup untuk pelunakan)."""
    if k <= 1: return x
    c = np.cumsum(np.insert(x, 0, 0.0)); y = (c[k:] - c[:-k]) / k
    return np.concatenate([np.full(k - 1, y[0]), y])


def noise(n, seed=0):
    return np.random.RandomState(seed).uniform(-1, 1, n)


# ------------------------------------------------------------------ instrumen
def pluck(f, dur, sr, bright=0.5):
    n = int(dur * sr); w = osc("square", f, n, sr, 0.35) * 0.6 + osc("saw", f, n, sr) * 0.4
    w = fast_lp(w, max(1, int(sr / (f * (3 + bright * 8))))) ; return w * adsr(n, sr, 0.004, 0.18, 0.15, 0.08) * (np.exp(-np.arange(n) / sr * 3.0))


def pad(f, dur, sr, warm=1.0):
    n = int(dur * sr); w = 0
    for det in (-0.006, 0.0, 0.007):
        w = w + osc("saw", f * (1 + det), n, sr)
    w = fast_lp(w / 3, max(2, int(sr / (f * 2.2 / warm)))); return w * adsr(n, sr, min(0.5, dur * 0.35), 0.1, 0.9, min(0.7, dur * 0.4))


def bass(f, dur, sr):
    n = int(dur * sr); w = osc("tri", f, n, sr) * 0.7 + osc("square", f / 2, n, sr, 0.5) * 0.3
    return fast_lp(w, 3) * adsr(n, sr, 0.005, 0.08, 0.7, 0.06)


def bell(f, dur, sr):
    n = int(dur * sr); t = np.arange(n) / sr
    w = np.sin(2 * np.pi * f * t) + 0.5 * np.sin(2 * np.pi * f * 2.76 * t) * np.exp(-t * 6) + 0.3 * np.sin(2 * np.pi * f * 5.4 * t) * np.exp(-t * 9)
    return w * np.exp(-t * 2.2) * adsr(n, sr, 0.002, 0.1, 1.0, 0.1) * 0.7


def organ(f, dur, sr):
    n = int(dur * sr); t = np.arange(n) / sr
    w = sum(a * np.sin(2 * np.pi * f * h * t) for h, a in ((1, 1.0), (2, 0.6), (3, 0.4), (4, 0.3), (6, 0.2)))
    return w / 2.2 * adsr(n, sr, 0.02, 0.05, 0.9, 0.1)


def choir(f, dur, sr):
    n = int(dur * sr); t = np.arange(n) / sr; w = 0
    for det in (-0.004, 0.0, 0.005):
        w = w + osc("saw", f * (1 + det) + 0.0, n, sr, ph0=0.0)
    # formant "aah" kasar: pita sempit di sekitar 700 & 1100 Hz
    spec = np.fft.rfft(w); fr = np.fft.rfftfreq(n, 1 / sr)
    form = np.exp(-((fr - 700) / 220) ** 2) + 0.7 * np.exp(-((fr - 1100) / 280) ** 2) + 0.15 * np.exp(-((fr - 2600) / 500) ** 2)
    w = np.fft.irfft(spec * form, n)
    vib = 1 + 0.03 * np.sin(2 * np.pi * 5.2 * t); w = w * vib
    return w / (np.abs(w).max() + 1e-9) * adsr(n, sr, min(0.6, dur * 0.4), 0.1, 0.9, min(0.8, dur * 0.4)) * 0.8


def kick(sr, n=None):
    n = n or int(0.28 * sr); t = np.arange(n) / sr
    f = 45 + 120 * np.exp(-t * 28); ph = 2 * np.pi * np.cumsum(f) / sr
    return np.sin(ph) * np.exp(-t * 11) * 1.0


def snare(sr):
    n = int(0.2 * sr); t = np.arange(n) / sr
    return (noise(n, 3) * 0.8 * np.exp(-t * 20) + np.sin(2 * np.pi * 190 * t) * 0.5 * np.exp(-t * 28))


def hat(sr, open_=False):
    n = int((0.16 if open_ else 0.05) * sr); t = np.arange(n) / sr
    x = noise(n, 5); x = x - fast_lp(x, 4)
    return x * np.exp(-t * (14 if open_ else 55)) * 0.5


def anvil(sr):
    n = int(0.9 * sr); t = np.arange(n) / sr
    w = sum(a * np.sin(2 * np.pi * f * t) * np.exp(-t * d) for f, a, d in ((1020, 1, 5), (1580, .8, 6), (2350, .6, 8), (3300, .4, 10)))
    return (w + noise(n, 7) * np.exp(-t * 60) * 0.8) * 0.5


# ------------------------------------------------------------------ mixer melingkar (loop mulus)
class Mix:
    def __init__(self, bpm, bars, sr=SR, beats=4):
        self.sr, self.bpm = sr, bpm
        self.spb = 60.0 / bpm * sr
        self.n = int(round(bars * beats * self.spb))
        self.buf = np.zeros(self.n)

    def add(self, sig, beat, gain=1.0):
        s = int(round(beat * self.spb)) % self.n
        k = min(len(sig), self.n)
        sig = sig[:k] * gain
        e = s + k
        if e <= self.n: self.buf[s:e] += sig
        else: self.buf[s:] += sig[:self.n - s]; self.buf[:e - self.n] += sig[self.n - s:]

    def note(self, inst, midi, beat, dur_beats, gain=0.3, **kw):
        self.add(inst(mf(midi), dur_beats * 60.0 / self.bpm, self.sr, **kw), beat, gain)

    def reverb(self, wet=0.25, rt=1.8, seed=1):
        n = self.n; t = np.arange(int(rt * self.sr)) / self.sr
        ir = noise(len(t), seed) * np.exp(-t * (6.9 / rt)); ir = fast_lp(ir, 6) ; ir[0] = 0
        ir = np.pad(ir, (0, max(0, n - len(ir))))[:n]
        y = np.fft.irfft(np.fft.rfft(self.buf) * np.fft.rfft(ir), n)   # konvolusi melingkar => ekor reverb ikut ter-loop
        self.buf = self.buf * (1 - wet * 0.5) + y / (np.abs(y).max() + 1e-9) * np.abs(self.buf).max() * wet * 1.6


def tri(root, kind):
    return {"m": [0, 3, 7], "M": [0, 4, 7], "m7": [0, 3, 7, 10], "M7": [0, 4, 7, 11], "5": [0, 7, 12], "sus": [0, 5, 7], "d": [0, 3, 6], "7": [0, 4, 7, 10]}[kind] and [root + i for i in {"m": [0, 3, 7], "M": [0, 4, 7], "m7": [0, 3, 7, 10], "M7": [0, 4, 7, 11], "5": [0, 7, 12], "sus": [0, 5, 7], "d": [0, 3, 6], "7": [0, 4, 7, 10]}[kind]]


def note_name(s):
    names = {"C": 0, "C#": 1, "Db": 1, "D": 2, "D#": 3, "Eb": 3, "E": 4, "F": 5, "F#": 6, "Gb": 6, "G": 7, "G#": 8, "Ab": 8, "A": 9, "A#": 10, "Bb": 10, "B": 11}
    return names[s]


def prog(chords, octave=3):
    out = []
    for c in chords:
        r = note_name(c[0] if len(c) < 2 or c[1] not in "#b" else c[:2]); rest = c[1:] if len(c) < 2 or c[1] not in "#b" else c[2:]
        out.append(tri(12 * (octave + 1) + r, rest or "M"))
    return out


def layer_pad(m, P, dur_bars=1, inst=pad, gain=0.12, octave_shift=0, **kw):
    for b, ch in enumerate(P):
        for i, mid in enumerate(ch[:3]):
            m.note(inst, mid + octave_shift, b * 4, 4 * dur_bars, gain, **kw)


def layer_arp(m, P, pattern, inst=pluck, gain=0.12, oct_up=1, step=0.5, **kw):
    for b, ch in enumerate(P):
        for k, idx in enumerate(pattern):
            if idx is None: continue
            mid = ch[idx % len(ch)] + 12 * (oct_up + idx // len(ch))
            m.note(inst, mid, b * 4 + k * step, step * 1.6, gain, **kw)


def layer_bass(m, P, pattern, gain=0.3, octave_down=1):
    for b, ch in enumerate(P):
        for k, (beat, dur) in enumerate(pattern):
            m.note(bass, ch[0] - 12 * octave_down, b * 4 + beat, dur, gain)


def layer_drums(m, bars, kick_beats, snare_beats, hat_step=None, g=(0.55, 0.35, 0.18), open_every=None):
    for b in range(bars):
        for kb in kick_beats: m.add(kick(m.sr), b * 4 + kb, g[0])
        for sb in snare_beats: m.add(snare(m.sr), b * 4 + sb, g[1])
        if hat_step:
            k = 0
            while k < 4:
                m.add(hat(m.sr, open_ is not None and open_every and int(k / hat_step) % open_every == open_every - 1), b * 4 + k, g[2]); k += hat_step


open_ = None


def melody(m, notes, inst=bell, gain=0.18, **kw):
    for (beat, midi, dur) in notes:
        m.note(inst, midi, beat, dur, gain, **kw)


def wind(m, gain=0.05, seed=2):
    x = noise(m.n, seed); x = fast_lp(x, 40) * 6
    t = np.arange(m.n) / m.sr; lfo = 0.5 + 0.5 * np.sin(2 * np.pi * (t / (m.n / m.sr)) * 2 + 1)
    m.buf += x * lfo * gain


def finalize(m, peak=0.55):
    y = m.buf - m.buf.mean()
    y = np.tanh(y * 1.1)
    y = y / (np.abs(y).max() + 1e-9) * peak
    k = 2400   # crossfade ekor->kepala: titik loop tidak menimbulkan klik
    w = np.linspace(0, 1, k)
    head = y[:k] * w + y[-k:] * (1 - w)
    y = np.concatenate([head, y[k:-k]])
    return y.astype(np.float32)


# ------------------------------------------------------------------ KOMPOSISI
def t_title():
    m = Mix(66, 8); P = prog(["Am", "F", "C", "G", "Am", "F", "Dm", "E"], 3)
    layer_pad(m, P, gain=0.10, warm=0.8); layer_arp(m, P, [0, 1, 2, 1, 2, 1, 0, 1], bell, 0.10, oct_up=2, step=0.5)
    layer_bass(m, P, [(0, 4)], 0.22, 2)
    melody(m, [(0, 81, 3), (4, 79, 3), (8, 76, 3), (12, 74, 3), (16, 81, 2), (18, 84, 2), (20, 79, 3), (24, 77, 2), (26, 76, 2), (28, 80, 4)], bell, 0.2)
    m.reverb(0.35, 2.4); return finalize(m)


def t_village():
    m = Mix(78, 8); P = prog(["Dm", "Bb", "F", "C", "Dm", "Gm", "Bb", "A"], 3)
    layer_pad(m, P, gain=0.07, warm=1.1); layer_arp(m, P, [0, 2, 1, 2, 0, 2, 1, 2], pluck, 0.13, oct_up=1, step=0.5, bright=0.3)
    layer_bass(m, P, [(0, 1.5), (2, 1.5)], 0.2, 1)
    melody(m, [(2, 74, 1), (3, 77, 1), (4, 81, 2), (6, 79, 1), (7, 77, 1), (8, 76, 3), (12, 77, 1), (13, 79, 1), (14, 81, 2),
               (16, 82, 2), (18, 81, 1), (19, 79, 1), (20, 77, 2), (24, 74, 2), (26, 76, 1), (27, 77, 1), (28, 73, 4)], lambda f, d, sr: pluck(f, d, sr, 0.8), 0.17)
    m.reverb(0.28, 1.8); return finalize(m)


def t_forest():
    m = Mix(60, 8); P = prog(["Em", "C", "Am", "B7", "Em", "C", "Bm", "B7"], 2)
    layer_pad(m, [[c + 12 for c in ch] for ch in P], gain=0.09, warm=0.7)
    for b, ch in enumerate(P): m.note(pad, ch[0] - 12 + 12, b * 4, 4, 0.12, warm=0.5)
    wind(m, 0.06)
    r = random.Random(4)
    for b in range(8):
        for _ in range(2):
            m.note(bell, r.choice([76, 79, 83, 71, 74, 88]), b * 4 + r.choice([0.5, 1, 1.5, 2.5, 3]), 3, 0.12)
    m.reverb(0.45, 3.0); return finalize(m)


def t_shop():
    m = Mix(104, 8); P = prog(["G", "Em", "C", "D", "G", "Em", "Am", "D"], 3)
    layer_arp(m, P, [0, 1, 2, 1, 0, 1, 2, 1], pluck, 0.12, oct_up=1, step=0.5, bright=0.6)
    layer_bass(m, P, [(0, 1), (1.5, 0.5), (2, 1), (3.5, 0.5)], 0.2, 1)
    layer_pad(m, P, gain=0.05)
    layer_drums(m, 8, [], [], hat_step=1.0, g=(0, 0, 0.07))
    melody(m, [(0, 79, 1), (1, 83, 1), (2, 86, 2), (4, 84, 1), (5, 83, 1), (6, 79, 2), (8, 76, 1), (9, 79, 1), (10, 84, 2), (12, 83, 1), (13, 81, 1), (14, 83, 2)],
           lambda f, d, sr: pluck(f, d, sr, 0.9), 0.16)
    m.reverb(0.2, 1.2); return finalize(m)


def t_smith():
    m = Mix(92, 8); P = prog(["Am", "Am", "F", "G", "Am", "Am", "Dm", "E"], 2)
    layer_bass(m, P, [(0, 0.75), (1, 0.75), (2, 0.75), (3, 0.75)], 0.26, 0)
    layer_pad(m, [[c + 12 for c in ch] for ch in P], gain=0.07, warm=0.6)
    for b in range(8):
        m.add(anvil(m.sr), b * 4 + 1, 0.30); m.add(anvil(m.sr), b * 4 + 3, 0.22)
        m.add(kick(m.sr), b * 4, 0.35)
    wind(m, 0.045, 9)
    melody(m, [(0, 69, 1), (1, 72, 1), (2, 76, 2), (4, 74, 1), (5, 72, 1), (6, 69, 2), (8, 65, 1), (9, 69, 1), (10, 72, 2), (12, 71, 1), (13, 68, 1), (14, 71, 2)],
           lambda f, d, sr: pluck(f, d, sr, 0.5), 0.15)
    m.reverb(0.3, 1.6); return finalize(m)


def t_battle():
    m = Mix(150, 8); P = prog(["Em", "C", "D", "B", "Em", "C", "G", "B"], 3)
    layer_drums(m, 8, [0, 1.5, 2.5], [1, 3], hat_step=0.5, g=(0.5, 0.32, 0.12))
    layer_bass(m, P, [(0, 0.5), (0.5, 0.5), (1, 0.5), (1.5, 0.5), (2, 0.5), (2.5, 0.5), (3, 0.5), (3.5, 0.5)], 0.2, 1)
    layer_arp(m, P, [0, 2, 1, 2, 0, 2, 1, 2, 0, 2, 1, 2, 0, 2, 1, 2][:8], lambda f, d, sr: pluck(f, d, sr, 1.0), 0.1, oct_up=2, step=0.5)
    layer_pad(m, P, gain=0.06, inst=lambda f, d, sr, warm=1: pad(f, d, sr, 1.6))
    melody(m, [(0, 76, 1), (1, 79, 1), (2, 83, 1.5), (4, 81, 1), (5, 79, 1), (6, 78, 2), (8, 74, 1), (9, 78, 1), (10, 81, 1.5), (12, 79, 1), (13, 78, 1), (14, 71, 2),
               (16, 76, 1), (17, 79, 1), (18, 84, 1.5), (20, 83, 1), (21, 79, 1), (22, 74, 2), (24, 71, 2), (26, 74, 1), (27, 78, 1), (28, 83, 4)],
           lambda f, d, sr: pad(f, d, sr, 2.0), 0.13)
    m.reverb(0.15, 1.0); return finalize(m, 0.6)


def t_boss():
    m = Mix(156, 8); P = prog(["Dm", "Bb", "Gm", "A", "Dm", "Bb", "C", "A"], 2)
    layer_drums(m, 8, [0, 0.75, 1.5, 2, 2.75, 3.5], [1, 3], hat_step=0.5, g=(0.6, 0.38, 0.14))
    layer_bass(m, P, [(i * 0.5, 0.5) for i in range(8)], 0.24, 0)
    for b, ch in enumerate(P):   # power chord saw
        for k in range(4): m.note(lambda f, d, sr: bass(f, d, sr) * 0.0 + pad(f, d, sr, 2.2), ch[0] + 12, b * 4 + k, 0.9, 0.07); m.note(pad, ch[2] + 12, b * 4 + k, 0.9, 0.06, warm=2.0)
    layer_pad(m, [[c + 12 for c in ch] for ch in P], inst=choir, gain=0.06)
    melody(m, [(0, 74, 0.5), (0.5, 77, 0.5), (1, 81, 1), (2, 80, 1), (3, 77, 1), (4, 74, 1), (5, 72, 0.5), (5.5, 74, 0.5), (6, 70, 2), (8, 67, 0.5), (8.5, 70, 0.5), (9, 74, 1), (10, 73, 1), (11, 70, 1),
               (12, 69, 2), (14, 73, 2), (16, 74, 0.5), (16.5, 77, 0.5), (17, 82, 1), (18, 81, 1), (19, 77, 1), (20, 74, 1), (21, 70, 1), (22, 72, 2), (24, 69, 1), (25, 73, 1), (26, 76, 1), (27, 81, 1), (28, 81, 4)],
           lambda f, d, sr: pluck(f, d, sr, 1.0) * 1.3, 0.14)
    m.reverb(0.18, 1.2); return finalize(m, 0.62)


def t_final():
    m = Mix(118, 16); P = prog(["F#m", "D", "A", "E", "F#m", "D", "C#", "C#", "F#m", "D", "A", "E", "Bm", "D", "C#", "C#"], 2)
    for b, ch in enumerate(P):   # organ + choir tebal sepanjang lagu
        for mid in ch[:3]: m.note(organ, mid + 12, b * 4, 4, 0.06)
        m.note(organ, ch[0], b * 4, 4, 0.12)
    layer_pad(m, [[c + 12 for c in ch] for ch in P], inst=choir, gain=0.08)
    layer_bass(m, P, [(0, 1), (1.5, 0.5), (2, 1), (3.5, 0.5)], 0.22, 0)
    for b in range(16):
        if b >= 4:
            for kb in (0, 2): m.add(kick(m.sr), b * 4 + kb, 0.6)
            m.add(snare(m.sr), b * 4 + 1, 0.30); m.add(snare(m.sr), b * 4 + 3, 0.34)
        if b >= 8:
            for k in range(8): m.add(hat(m.sr), b * 4 + k * 0.5, 0.12)
            for k in range(16): m.note(lambda f, d, sr: pluck(f, d, sr, 0.9), P[b][(k % 3)] + 24, b * 4 + k * 0.25, 0.4, 0.07)
        if b in (7, 15): m.add(anvil(m.sr), b * 4 + 3, 0.3)
    mel = [(32, 78, 2), (34, 81, 2), (36, 85, 2), (38, 83, 2), (40, 81, 2), (42, 78, 2), (44, 80, 3), (47, 76, 1),
           (48, 78, 2), (50, 81, 2), (52, 86, 2), (54, 85, 2), (56, 83, 2), (58, 81, 2), (60, 80, 4)]
    melody(m, [(b - 0, mid, d) for (b, mid, d) in mel], bell, 0.22)
    melody(m, [(b + 0.0, mid - 12, d) for (b, mid, d) in mel], lambda f, d, sr: organ(f, d, sr) * 0.9, 0.08)
    m.reverb(0.3, 2.2); return finalize(m, 0.62)


def t_victory():
    m = Mix(92, 8); P = prog(["D", "A", "Bm", "G", "D", "A", "G", "A"], 3)
    layer_pad(m, P, gain=0.09); layer_arp(m, P, [0, 1, 2, 1, 2, 1, 0, 1], bell, 0.12, oct_up=2, step=0.5)
    layer_bass(m, P, [(0, 2), (2, 2)], 0.2, 1)
    melody(m, [(0, 78, 1), (1, 81, 1), (2, 85, 2), (4, 83, 1), (5, 81, 1), (6, 78, 2), (8, 79, 1), (9, 83, 1), (10, 86, 2), (12, 85, 1), (13, 83, 1), (14, 81, 2),
               (16, 78, 1), (17, 81, 1), (18, 85, 2), (20, 86, 1), (21, 85, 1), (22, 83, 2), (24, 81, 2), (26, 83, 1), (27, 85, 1), (28, 86, 4)], bell, 0.2)
    m.reverb(0.32, 2.2); return finalize(m)


def t_defeat():
    m = Mix(56, 4); P = prog(["Dm", "Bb", "Gm", "A"], 2)
    layer_pad(m, [[c + 12 for c in ch] for ch in P], gain=0.12, warm=0.6)
    for b, ch in enumerate(P): m.note(bass, ch[0], b * 4, 3.5, 0.28)
    melody(m, [(0, 74, 3), (4, 70, 3), (8, 67, 3), (12, 73, 3.5), (2, 81, 1), (10, 79, 1)], bell, 0.16)
    m.reverb(0.45, 3.2); return finalize(m)


MUSIC = {"title": t_title, "village": t_village, "forest": t_forest, "shop": t_shop, "smith": t_smith,
         "battle": t_battle, "boss": t_boss, "final": t_final, "victory": t_victory, "defeat": t_defeat}


# ------------------------------------------------------------------ SFX
def sfx_env(n, a=0.003, r=0.05, sr=SR_FX): return adsr(n, sr, a, 0.0, 1.0, r)


def tone(kind, f0, f1, dur, sr=SR_FX, duty=0.5):
    n = int(dur * sr); f = np.linspace(f0, f1, n); ph = 2 * np.pi * np.cumsum(f) / sr
    if kind == "sine": w = np.sin(ph)
    elif kind == "square": w = np.where((ph / (2 * np.pi)) % 1.0 < duty, 1.0, -1.0)
    elif kind == "saw": w = 2 * ((ph / (2 * np.pi)) % 1.0) - 1
    else: w = 4 * np.abs(((ph / (2 * np.pi)) % 1.0) - 0.5) - 1
    return w


def nz(dur, seed=1, sr=SR_FX, lp=1): x = noise(int(dur * sr), seed); return fast_lp(x, lp) if lp > 1 else x


def swoosh(dur, f0, f1, seed=1, sr=SR_FX):
    n = int(dur * sr); x = noise(n, seed); t = np.linspace(0, 1, n)
    k = np.clip((sr / (np.linspace(f0, f1, n))).astype(int), 1, 200)
    y = np.array([x[max(0, i - k[i]):i + 1].mean() if k[i] > 1 else x[i] for i in range(0, n)]) if False else fast_lp(x, int(sr / ((f0 + f1) / 2)) + 1)
    return y / (np.abs(y).max() + 1e-9) * np.sin(np.pi * t) ** 1.2


def mixsig(*parts, n=None):
    n = n or max(len(p) for p in parts); y = np.zeros(n)
    for p in parts: y[:len(p)] += p[:n]
    return y


def seq(notes, sr=SR_FX, kind="square", dur=0.09, a=0.002, r=0.04, duty=0.5, gain=1.0):
    out = np.zeros(int((len(notes) * dur + 0.25) * sr))
    for i, f in enumerate(notes):
        s = int(i * dur * sr); w = tone(kind, f, f, dur * 1.4, sr, duty) * adsr(int(dur * 1.4 * sr), sr, a, 0.02, 0.6, r)
        out[s:s + len(w)] += w[:len(out) - s]
    return out * gain


def SFX():
    sr = SR_FX; E = {}
    E["ui_move"] = tone("square", 880, 880, 0.04, duty=0.25) * sfx_env(int(.04 * sr), 0.001, 0.02) * 0.5
    E["ui_ok"] = seq([660, 990], dur=0.07, gain=0.5)
    E["ui_back"] = seq([660, 440], dur=0.07, gain=0.5)
    E["text"] = tone("square", 1250, 1250, 0.018, duty=0.125) * sfx_env(int(.018 * sr), 0.0005, 0.01) * 0.28
    E["slash"] = mixsig(swoosh(0.22, 2500, 700, 2) * 0.8, tone("saw", 900, 200, 0.12) * sfx_env(int(.12 * sr), 0.001, 0.08) * 0.25)
    E["hit"] = mixsig(nz(0.14, 3) * np.exp(-np.arange(int(.14 * sr)) / sr * 30) * 0.9, tone("sine", 180, 50, 0.18) * np.exp(-np.arange(int(.18 * sr)) / sr * 14))
    E["hurt"] = mixsig(tone("saw", 320, 110, 0.22) * np.exp(-np.arange(int(.22 * sr)) / sr * 9) * 0.6, nz(0.1, 4) * np.exp(-np.arange(int(.1 * sr)) / sr * 35) * 0.7)
    E["claw"] = mixsig(swoosh(0.14, 3200, 1500, 5) * 0.7, swoosh(0.14, 3000, 1300, 6) * 0.6)
    E["fire"] = fast_lp(nz(0.7, 8), 6) * 3 * np.sin(np.linspace(0, np.pi, int(.7 * sr))) ** 0.8 * 0.8
    E["heal"] = seq([523, 659, 784, 1047, 1319], dur=0.07, kind="tri", gain=0.7)
    E["potion"] = mixsig(*[tone("sine", 300 + 90 * i, 520 + 90 * i, 0.07) * adsr(int(.07 * sr), sr, 0.002, 0.01, 0.4, 0.04) * 0.4 for i in range(1)] +
                         [np.pad(tone("sine", 280 + 70 * i, 560 + 70 * i, 0.06) * adsr(int(.06 * sr), sr, 0.002, 0.01, 0.4, 0.03) * 0.4, (int(i * 0.07 * sr), 0)) for i in range(1, 5)])
    E["coin"] = seq([1318, 1760], dur=0.06, gain=0.55)
    E["craft"] = anvil(sr) * 0.9
    E["flee"] = swoosh(0.45, 1200, 400, 11) * 0.7
    E["assess"] = seq([1568, 2093, 2637, 3136], dur=0.05, kind="sine", gain=0.45)
    E["talk"] = seq([440, 523, 440], dur=0.08, kind="tri", gain=0.5)
    E["enemy_death"] = mixsig(tone("saw", 400, 60, 0.6) * np.exp(-np.arange(int(.6 * sr)) / sr * 4) * 0.5, nz(0.5, 12) * np.exp(-np.arange(int(.5 * sr)) / sr * 7) * 0.4)
    E["player_death"] = seq([392, 349, 311, 261, 196, 147], dur=0.18, kind="tri", gain=0.7, r=0.12)
    n = int(1.8 * sr); t = np.arange(n) / sr
    E["boss_death"] = mixsig(nz(1.8, 13) * np.exp(-t * 1.8) * 0.8, tone("sine", 90, 20, 1.8) * np.exp(-t * 1.3), tone("saw", 300, 40, 1.8) * np.exp(-t * 2.4) * 0.3)
    E["boss_intro"] = mixsig(tone("saw", 55, 55, 1.6) * np.exp(-np.arange(int(1.6 * sr)) / sr * 0.8) * 0.5, tone("saw", 82, 82, 1.6) * np.exp(-np.arange(int(1.6 * sr)) / sr * 1.2) * 0.35,
                             swoosh(1.6, 300, 60, 14) * 0.5, seq([196, 185, 175], dur=0.4, kind="saw", gain=0.2, r=0.2))
    E["boss_roar"] = mixsig(tone("saw", 130, 70, 0.9) * np.sin(np.linspace(0, np.pi, int(.9 * sr))) * 0.6, fast_lp(nz(0.9, 15), 3) * 1.6 * np.sin(np.linspace(0, np.pi, int(.9 * sr))))
    E["victory"] = seq([523, 659, 784, 1047, 784, 1047, 1319], dur=0.12, kind="square", duty=0.25, gain=0.5, r=0.1)
    E["gameover"] = seq([294, 277, 262, 247, 196], dur=0.3, kind="tri", gain=0.7, r=0.2)
    n = int(1.4 * sr); t = np.arange(n) / sr
    E["blackhole_charge"] = mixsig(tone("saw", 60, 520, 1.4) * (t / 1.4) ** 2 * 0.4, swoosh(1.4, 200, 3000, 16) * (t / 1.4) * 0.8, tone("sine", 40, 40, 1.4) * 0.5 * (t / 1.4))
    n = int(1.2 * sr); t = np.arange(n) / sr
    E["blackhole_hit"] = mixsig(tone("sine", 140, 28, 1.2) * np.exp(-t * 2.8) * 1.2, nz(1.2, 17) * np.exp(-t * 5) * 0.8, tone("saw", 700, 80, 0.5) * np.exp(-np.arange(int(.5 * sr)) / sr * 7) * 0.4, n=n)
    n = int(1.3 * sr); t = np.arange(n) / sr
    E["phase"] = mixsig(seq([185, 175, 147, 131], dur=0.3, kind="saw", gain=0.35, r=0.25), nz(1.3, 18) * np.exp(-t * 3) * 0.3, tone("sine", 70, 40, 1.3) * 0.8 * np.exp(-t * 1.5), n=n)
    E["step"] = nz(0.05, 19) * np.exp(-np.arange(int(.05 * sr)) / sr * 60) * 0.4
    return E


# ------------------------------------------------------------------ keluaran
def write_wav(path, x, sr):
    x = np.asarray(x, np.float64); x = x - x.mean() * 0; peak = np.abs(x).max() + 1e-9
    x = x / peak * 0.8   # normalisasi: puncak -2 dB
    with wave.open(path, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr); w.writeframes((x * 32767).astype("<i2").tobytes())


def main():
    os.makedirs(os.path.join(OUT, "music"), exist_ok=True); os.makedirs(os.path.join(OUT, "sfx"), exist_ok=True)
    for name, fn in SFX().items():
        write_wav(os.path.join(OUT, "sfx", f"{name}.wav"), fn, SR_FX)
    for name, fn in MUSIC.items():
        y = fn(); tmp = f"/tmp/kp_{name}.wav"
        with wave.open(tmp, "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((y * 32767).astype("<i2").tobytes())
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", tmp, "-c:a", "libvorbis", "-q:a", "3", os.path.join(OUT, "music", f"{name}.ogg")], check=True)
        print(f"{name:8s} {len(y) / SR:5.1f}s  peak={np.abs(y).max():.2f}  rms={np.sqrt((y ** 2).mean()):.3f}")
    print("OK ->", OUT)


if __name__ == "__main__":
    main()
