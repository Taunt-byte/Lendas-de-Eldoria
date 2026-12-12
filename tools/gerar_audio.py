#!/usr/bin/env python3
"""
Lendas de Eldoria - sintetizador chiptune.

Gera musicas (assets/music/*.wav) e efeitos (assets/sounds/*.wav).
Requer: pip install numpy
Uso:    python tools/gerar_audio.py
"""
import os
import random
import wave

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MUSIC = os.path.join(ROOT, "assets", "music")
SOUNDS = os.path.join(ROOT, "assets", "sounds")
RATE = 22050


def save(path, signal, volume=0.8):
    signal = np.clip(signal, -1.0, 1.0) * volume
    data = (signal * 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data.tobytes())


def freq(midi):
    return 440.0 * 2 ** ((midi - 69) / 12.0)


def t_axis(duration):
    return np.arange(int(duration * RATE)) / RATE


def square(f, duration, duty=0.5):
    t = t_axis(duration)
    return np.where((t * f) % 1.0 < duty, 1.0, -1.0)


def triangle(f, duration):
    t = t_axis(duration)
    return 2.0 * np.abs(2.0 * ((t * f) % 1.0) - 1.0) - 1.0


def noise(duration, seed=0):
    return np.random.default_rng(seed).uniform(-1, 1, int(duration * RATE))


def envelope(n, attack=0.005, decay=0.15, sustain=0.6, release=0.05):
    env = np.ones(n) * sustain
    a = min(n, int(attack * RATE))
    d = min(n - a, int(decay * RATE))
    r = min(n, int(release * RATE))
    if a:
        env[:a] = np.linspace(0, 1, a)
    if d:
        env[a:a + d] = np.linspace(1, sustain, d)
    if r:
        env[n - r:] *= np.linspace(1, 0, r)
    return env


def mix_into(buf, sig, start):
    start = int(start * RATE)
    end = min(len(buf), start + len(sig))
    if end > start:
        buf[start:end] += sig[:end - start]


SCALES = {
    "major": [0, 2, 4, 5, 7, 9, 11],
    "minor": [0, 2, 3, 5, 7, 8, 10],
    "dorian": [0, 2, 3, 5, 7, 9, 10],
    "harmonic": [0, 2, 3, 5, 7, 8, 11],
}


def scale_note(root, scale, degree):
    sc = SCALES[scale]
    octave, idx = divmod(degree, len(sc))
    return root + 12 * octave + sc[idx]


def compose(root, scale, bpm, progression, seed, bars_per_chord=1, lead_duty=0.25,
            drums=True, lead_octave=12, density=0.7, arp=True):
    rng = random.Random(seed)
    beat = 60.0 / bpm
    bar = beat * 4
    total = bar * bars_per_chord * len(progression)
    buf = np.zeros(int(total * RATE) + RATE)

    # melodia em motivos que se repetem com variacao (soa mais "musical")
    motif = []
    for _ in range(8):
        motif.append(rng.choice([0, 2, 4, 2, 4, 7, 5, 4]) if rng.random() < density else None)

    time = 0.0
    for ci, degree in enumerate(progression):
        chord = [scale_note(root, scale, degree + k) for k in (0, 2, 4)]
        for b in range(bars_per_chord):
            bar_start = time
            # baixo (triangulo)
            for q in range(4):
                n = chord[0] - 12 if q % 2 == 0 else chord[2] - 12
                sig = triangle(freq(n), beat * 0.9) * envelope(int(beat * 0.9 * RATE), 0.005, 0.2, 0.7)
                mix_into(buf, sig * 0.45, bar_start + q * beat)
            # arpejo (pulso fino)
            if arp:
                for s in range(8):
                    n = chord[s % 3] + 12
                    d = beat / 2
                    sig = square(freq(n), d * 0.8, 0.125) * envelope(int(d * 0.8 * RATE), 0.002, 0.08, 0.2)
                    mix_into(buf, sig * 0.10, bar_start + s * d)
            # melodia
            variation = rng.randint(-1, 1) if ci % 2 else 0
            for s, deg in enumerate(motif):
                if deg is None:
                    continue
                n = scale_note(root + lead_octave, scale, degree + deg + variation)
                length = beat / 2 * (2 if s % 4 == 3 else 1)
                sig = square(freq(n), length * 0.9, lead_duty)
                env = envelope(len(sig), 0.004, 0.12, 0.5)
                vib = 1.0 + 0.003 * np.sin(np.arange(len(sig)) / RATE * 2 * np.pi * 5.5)
                mix_into(buf, sig * env * vib * 0.16, bar_start + s * beat / 2)
            # bateria
            if drums:
                for q in range(4):
                    t0 = bar_start + q * beat
                    if q in (0, 2):
                        kd = 0.12
                        tt = t_axis(kd)
                        kick = np.sin(2 * np.pi * (110 - 70 * tt / kd) * tt) * np.exp(-tt * 30)
                        mix_into(buf, kick * 0.5, t0)
                    else:
                        sn = noise(0.1, int(t0 * 1000)) * np.exp(-t_axis(0.1) * 35)
                        mix_into(buf, sn * 0.22, t0)
                    hat = noise(0.03, q) * np.exp(-t_axis(0.03) * 120)
                    mix_into(buf, hat * 0.08, t0 + beat / 2)
            time += bar
    buf = buf[:int(total * RATE)]
    # suaviza as pontas para o loop nao estalar
    fade = int(0.01 * RATE)
    buf[:fade] *= np.linspace(0, 1, fade)
    buf[-fade:] *= np.linspace(1, 0, fade)
    return buf


def build_music():
    tracks = {
        "titulo":   dict(root=57, scale="dorian", bpm=84, progression=[0, 5, 3, 4, 0, 5, 3, 4], seed=11,
                         drums=False, lead_duty=0.5),
        "vila":     dict(root=60, scale="major", bpm=112, progression=[0, 3, 4, 0, 5, 3, 4, 4], seed=3),
        "floresta": dict(root=62, scale="dorian", bpm=100, progression=[0, 6, 3, 4, 0, 6, 2, 4], seed=5),
        "caverna":  dict(root=57, scale="minor", bpm=78, progression=[0, 5, 0, 4, 0, 5, 6, 4], seed=7,
                         density=0.45, lead_duty=0.5),
        "castelo":  dict(root=55, scale="harmonic", bpm=96, progression=[0, 5, 3, 4, 0, 5, 1, 4], seed=9),
        "chefe":    dict(root=52, scale="harmonic", bpm=150, progression=[0, 0, 5, 4, 0, 0, 1, 4], seed=13,
                         density=0.9),
    }
    for name, cfg in tracks.items():
        save(os.path.join(MUSIC, name + ".wav"), compose(**cfg), 0.7)
        print("   musica:", name)

    # jingle de vitoria (toca uma vez)
    buf = np.zeros(int(6 * RATE))
    melody = [(72, 0.2), (76, 0.2), (79, 0.2), (84, 0.6), (83, 0.2), (79, 0.2), (81, 0.2), (84, 1.6)]
    t = 0.3
    for n, d in melody:
        mix_into(buf, square(freq(n), d, 0.25) * envelope(int(d * RATE), 0.005, 0.1, 0.6) * 0.25, t)
        mix_into(buf, triangle(freq(n - 24), d) * envelope(int(d * RATE)) * 0.35, t)
        t += d
    save(os.path.join(MUSIC, "vitoria.wav"), buf, 0.8)
    print("   musica: vitoria")


def sweep(f0, f1, duration, wave_fn="square", duty=0.5):
    t = t_axis(duration)
    f = np.linspace(f0, f1, len(t))
    phase = np.cumsum(f) / RATE
    if wave_fn == "square":
        return np.where(phase % 1.0 < duty, 1.0, -1.0)
    if wave_fn == "tri":
        return 2.0 * np.abs(2.0 * (phase % 1.0) - 1.0) - 1.0
    return np.sin(2 * np.pi * phase)


def decay(sig, rate):
    return sig * np.exp(-t_axis(len(sig) / RATE) * rate)


def notes(seq, duty=0.25, step=0.07):
    out = np.zeros(int((len(seq) * step + 0.2) * RATE))
    for i, n in enumerate(seq):
        s = square(freq(n), step * 1.4, duty) * envelope(int(step * 1.4 * RATE), 0.002, 0.05, 0.5)
        mix_into(out, s, i * step)
    return out


def build_sounds():
    sfx = {
        "swing": decay(noise(0.15, 1) * 0.6 + sweep(900, 300, 0.15, "sine") * 0.3, 18),
        "hit": decay(noise(0.12, 2) * 0.7 + sweep(300, 80, 0.12) * 0.4, 25),
        "hurt": decay(sweep(500, 120, 0.25), 9),
        "enemy_die": decay(sweep(700, 60, 0.4) * 0.6 + noise(0.4, 3) * 0.3, 7),
        "pickup": notes([76, 83], 0.25, 0.05),
        "coin": notes([84, 91], 0.5, 0.05),
        "levelup": notes([67, 71, 74, 79, 83, 86], 0.25, 0.07),
        "menu_move": decay(square(880, 0.04, 0.5), 40),
        "menu_select": notes([79, 86], 0.5, 0.04),
        "menu_back": notes([74, 67], 0.5, 0.04),
        "door": decay(noise(0.3, 4) * 0.5 + sweep(160, 90, 0.3, "tri") * 0.6, 10),
        "talk": decay(square(660, 0.03, 0.25), 60),
        "potion": notes([72, 76, 79, 84], 0.125, 0.05),
        "quest": notes([72, 76, 79, 84, 79, 84, 88], 0.25, 0.08),
        "fireball": decay(noise(0.35, 5) * 0.5 + sweep(220, 600, 0.35, "square", 0.25) * 0.3, 6),
        "chest": notes([67, 72, 76, 79, 84], 0.5, 0.06),
        "boss_roar": decay(sweep(140, 50, 1.0, "square", 0.3) * 0.6 + noise(1.0, 6) * 0.4, 3),
        "error": notes([55, 52], 0.5, 0.08),
        "magic_hit": decay(sweep(1200, 200, 0.2, "square", 0.25) * 0.5 + noise(0.2, 7) * 0.3, 14),
    }
    for name, sig in sfx.items():
        save(os.path.join(SOUNDS, name + ".wav"), sig, 0.7)
    print("   efeitos:", len(sfx))


def main():
    os.makedirs(MUSIC, exist_ok=True)
    os.makedirs(SOUNDS, exist_ok=True)
    print("Gerando audio:")
    build_music()
    build_sounds()


if __name__ == "__main__":
    main()
